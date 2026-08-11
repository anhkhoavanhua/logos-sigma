/* sigma-node.mjs — LOGOS-Σ: node validator (OG-BFT).
 *
 * Đồng thuận: 3 pha kiểu Tendermint/HotStuff (PROPOSE → PREVOTE → PRECOMMIT), quorum 2f+1,
 * an toàn dưới f < n/3 — phần AN TOÀN không phát minh lại (refs/tendermint_bft.pdf, hotstuff.pdf).
 * Cái LOGOS-Σ đổi, đúng hai chỗ:
 *   (a) chọn leader theo Gibbs:  p(v) ∝ e^{−β·load_v}   (NL1) thay vì đều
 *   (b) gốc trạng thái = f_A đồng cấu, cập nhật tăng dần O(m)  thay vì Merkle-SHA
 *
 * Chạy:  node sigma-node.mjs --id 0 --port 7000 --peers 7000,7001,7002,7003
 * © 2026 HUA VAN ANH KHOA.
 */
import http from 'node:http';
import crypto from 'node:crypto';
import {
  buildA, CellStore, SigmaVM, GibbsRouter, makeBlock, blockHash,
  rootHex, verifyTx,
} from './sigma-core.mjs';

const arg = (k, d) => {
  const i = process.argv.indexOf('--' + k);
  return i >= 0 ? process.argv[i + 1] : d;
};
const ID = +arg('id', 0);
const PORT = +arg('port', 7000 + ID);
const PEERS = arg('peers', '7000').split(',').map(Number);
const N = PEERS.length;
const F = Math.floor((N - 1) / 3);
const QUORUM = N - F;                 // 2f+1
const BLOCK_MS = +arg('blockms', 700);

/* ── danh tính validator: khoá tất định theo id để devnet tái lập được ── */
const privFromSeed = (s) => crypto.createPrivateKey({
  key: Buffer.concat([Buffer.from('302e020100300506032b657004220420', 'hex'), s]),
  format: 'der', type: 'pkcs8',
});
const kp = privFromSeed(crypto.createHash('sha256').update(`LOGOS-SIGMA-VALIDATOR-${ID}`).digest());
const pubDer = crypto.createPublicKey(kp).export({ type: 'spki', format: 'der' });
const VADDR = 'Σ' + crypto.createHash('sha256').update(pubDer).digest('hex').slice(0, 40);

const A = buildA();
const store = new CellStore(A);
const vm = new SigmaVM(store);
const router = new GibbsRouter(16);

const state = {
  height: 1,
  prevHash: '0'.repeat(64),
  chain: [],
  mempool: new Map(),
  votes: new Map(),
  precommitted: new Set(),
  committed: new Set(),
  blocks: new Map(),               // hash → block (đã thấy qua /propose)
  vload: new Float64Array(N),      // tải quan sát của từng validator = nguồn của Gibbs
  treasury: 0n,
  pending: null,
};

/* Genesis: 8 ví tất định có số dư, để devnet gửi giao dịch THẬT. */
const GENESIS = [];
for (let i = 0; i < 8; i++) {
  const priv = privFromSeed(crypto.createHash('sha256').update(`LOGOS-SIGMA-FAUCET-${i}`).digest());
  const pub = crypto.createPublicKey(priv).export({ type: 'spki', format: 'der' });
  const addr = 'Σ' + crypto.createHash('sha256').update(pub).digest('hex').slice(0, 40);
  store.account(addr).balance = 1_000_000n;
  GENESIS.push(addr);
}

/* ── chọn leader: Gibbs trên tải quan sát, TẤT ĐỊNH theo chiều cao ── */
function leaderFor(height) {
  const mean = state.vload.reduce((a, b) => a + b, 0) / N;
  const beta = 4 / (mean + 1);
  const p = [];
  let Z = 0;
  for (let v = 0; v < N; v++) { const w = Math.exp(-beta * state.vload[v]); p.push(w); Z += w; }
  const h = crypto.createHash('sha256').update(`leader:${height}`).digest();
  const u = (h.readUInt32BE(0) / 4294967296) * Z;
  let acc = 0;
  for (let v = 0; v < N; v++) { acc += p[v]; if (u <= acc) return v; }
  return N - 1;
}

/* ── mạng ── */
async function send(port, path, body) {
  if (port === PORT) return handle(path, body);
  try {
    const r = await fetch(`http://127.0.0.1:${port}${path}`, {
      method: 'POST', headers: { 'content-type': 'application/json' },
      body: JSON.stringify(body), signal: AbortSignal.timeout(3000),
    });
    return await r.json().catch(() => ({}));
  } catch { return { err: 'peer không tới được' }; }
}
const broadcast = (path, body) => Promise.all(PEERS.map(p => send(p, path, body)));
const sign = (obj) => crypto.sign(null, Buffer.from(JSON.stringify(obj)), kp).toString('base64');

function recordVote(h, phase, hash, from) {
  const k = `${h}:${phase}:${hash}`;
  let s = state.votes.get(k);
  if (!s) { s = new Set(); state.votes.set(k, s); }
  s.add(from);
  return s.size;
}

async function handle(path, msg) {
  switch (path) {
    case '/tx': {
      if (!verifyTx(msg)) return { ok: false, err: 'chữ ký sai' };
      if (state.mempool.has(msg.hash)) return { ok: true, dup: true };
      state.mempool.set(msg.hash, msg);
      return { ok: true, hash: msg.hash };
    }

    case '/propose': {
      const { block, from } = msg;
      if (block.header.height !== state.height) return { ok: false, err: 'sai chiều cao' };
      if (from !== leaderFor(block.header.height)) return { ok: false, err: 'không phải leader' };
      const bh = blockHash(block);
      if (state.blocks.has(bh)) return { ok: true, dup: true };
      state.blocks.set(bh, block);
      state.pending = block;
      state.vload[from] += block.txs.length;
      recordVote(block.header.height, 'prevote', bh, ID);
      await broadcast('/vote', { height: block.header.height, phase: 'prevote', hash: bh, from: ID, sig: sign({ bh }) });
      return { ok: true };
    }

    case '/vote': {
      const { height, phase, hash, from } = msg;
      const n = recordVote(height, phase, hash, from);
      if (phase === 'prevote' && n >= QUORUM && !state.precommitted.has(hash)) {
        state.precommitted.add(hash);
        recordVote(height, 'precommit', hash, ID);
        await broadcast('/vote', { height, phase: 'precommit', hash, from: ID, sig: sign({ hash }) });
      }
      if (phase === 'precommit' && n >= QUORUM && !state.committed.has(hash)) commit(hash);
      return { ok: true, n };
    }

    default: return { err: 'không rõ đường dẫn' };
  }
}

function commit(hash) {
  const block = state.blocks.get(hash);
  if (!block || block.header.height !== state.height) return;
  state.committed.add(hash);

  let applied = 0;
  for (const tx of block.txs) {
    const r = vm.execute(tx);
    if (!r.ok) { state.mempool.delete(tx.hash); continue; }
    state.treasury += vm.apply(tx, r);
    router.route(tx.to, 1);
    applied++;
    state.mempool.delete(tx.hash);
  }
  state.chain.push({ hash, header: block.header, n: block.txs.length, applied });
  state.prevHash = hash;
  state.height++;
  state.pending = null;
  console.log(
    `[v${ID}] khối #${block.header.height} chốt  tx=${applied}/${block.txs.length}  ` +
    `ô=${store.cells.size}  dedup=${store.dedupRatio().toFixed(2)}x  ` +
    `root=${rootHex(store.root).slice(0, 16)}…`);
}

setInterval(async () => {
  const h = state.height;
  if (leaderFor(h) !== ID || state.pending) return;
  const txs = [...state.mempool.values()].slice(0, 500);
  if (!txs.length) return;
  const block = makeBlock(h, state.prevHash, txs, store.root, ID);
  block.header.time = Math.floor(Date.now() / 1000);
  await broadcast('/propose', { block, from: ID, sig: sign(block.header) });
}, BLOCK_MS);

http.createServer((req, res) => {
  const j = (o, code = 200) => {
    res.writeHead(code, { 'content-type': 'application/json', 'access-control-allow-origin': '*' });
    res.end(JSON.stringify(o));
  };
  if (req.method === 'GET') {
    if (req.url === '/status') return j({
      id: ID, address: VADDR, height: state.height, peers: N, quorum: QUORUM,
      cells: store.cells.size, writes: store.stats.writes,
      dedup: +store.dedupRatio().toFixed(4), dedupHits: store.stats.dedupHits,
      bytesRaw: store.stats.bytesRaw, bytesStored: store.stats.bytesStored,
      stateRoot: rootHex(store.root),
      mempool: state.mempool.size, treasury: String(state.treasury),
      shardImbalance: +router.imbalance().toFixed(4),
      leaderNext: leaderFor(state.height), genesis: GENESIS,
    });
    if (req.url === '/chain') return j(state.chain.slice(-30));
    if (req.url?.startsWith('/account/')) {
      const a = store.accounts.get(decodeURIComponent(req.url.slice(9)));
      return j(a ? { balance: String(a.balance), nonce: a.nonce, cells: a.cells.size } : { err: 'không có' }, a ? 200 : 404);
    }
    if (req.url === '/verify-root') {           // kiểm chứng gốc tăng dần == tính lại
      const rec = store.recomputeRoot();
      return j({ incremental: rootHex(store.root), recomputed: rootHex(rec), equal: rootHex(rec) === rootHex(store.root) });
    }
    return j({ err: 'không rõ' }, 404);
  }
  let body = '';
  req.on('data', c => body += c);
  req.on('end', async () => {
    try { j(await handle(req.url, JSON.parse(body || '{}'))); }
    catch (e) { j({ err: String(e) }, 400); }
  });
}).listen(PORT, () => console.log(`[v${ID}] LOGOS-Σ node :${PORT}  n=${N} f=${F} quorum=${QUORUM}  ${VADDR}`));
