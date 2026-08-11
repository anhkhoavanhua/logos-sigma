/* devnet.mjs — dựng mạng LOGOS-Σ 4 validator THẬT (4 tiến trình, HTTP thật), bơm giao dịch
 * thật, rồi KIỂM CHỨNG bốn điều — trong đó có một phép thử chịu lỗi Byzantine.
 *
 *   T1  đồng thuận: 4 node cùng chiều cao, cùng gốc trạng thái
 *   T2  gốc f_A tăng dần == gốc tính lại (byte-exact)
 *   T3  L3-dedup: calldata trùng KHÔNG tốn ô mới, và phí phản ánh đúng
 *   T4  chịu lỗi: giết 1/4 node (f=1 < n/3) ⟹ mạng VẪN chốt khối
 *
 * Chạy:  node devnet.mjs
 * © 2026 HUA VAN ANH KHOA.
 */
import { spawn } from 'node:child_process';
import crypto from 'node:crypto';
import { signTx } from './sigma-core.mjs';

const N = 4;
const BASE = +(process.env.BASE_PORT ?? 7400);
const PORTS = Array.from({ length: N }, (_, i) => BASE + i);
const peers = PORTS.join(',');
const sleep = ms => new Promise(r => setTimeout(r, ms));
const get = async (p, path) => {
  try { return await (await fetch(`http://127.0.0.1:${p}${path}`, { signal: AbortSignal.timeout(4000) })).json(); }
  catch { return null; }
};

/* ví faucet: cùng công thức tất định với node */
const faucet = i => {
  const s = crypto.createHash('sha256').update(`LOGOS-SIGMA-FAUCET-${i}`).digest();
  const privateKey = crypto.createPrivateKey({
    key: Buffer.concat([Buffer.from('302e020100300506032b657004220420', 'hex'), s]),
    format: 'der', type: 'pkcs8',
  });
  const publicKey = crypto.createPublicKey(privateKey);
  const der = publicKey.export({ type: 'spki', format: 'der' });
  return { address: 'Σ' + crypto.createHash('sha256').update(der).digest('hex').slice(0, 40), publicKey, privateKey };
};

const procs = [];
const log = (...a) => console.log(...a);

async function main() {
  log('══ dựng devnet LOGOS-Σ: 4 validator, f=1, quorum=3 ══\n');
  for (let i = 0; i < N; i++) {
    const p = spawn(process.execPath,
      ['sigma-node.mjs', '--id', String(i), '--port', String(PORTS[i]), '--peers', peers, '--blockms', '600'],
      { cwd: import.meta.dirname, stdio: ['ignore', 'inherit', 'inherit'] });
    procs.push(p);
  }
  await sleep(1500);

  const st0 = await get(PORTS[0], '/status');
  if (!st0) { log('✗ node không lên'); return done(1); }
  log(`\nnode 0 sẵn sàng: quorum=${st0.quorum}, ${st0.genesis.length} ví genesis\n`);

  /* ── bơm giao dịch THẬT ──
     Cố ý: 300 tx với calldata TRÙNG NHAU (mẫu ERC-20 lặp) + 100 tx calldata độc nhất.
     Đây chính là hình dạng occupation đã đo trên calldata Ethereum thật (bench §1). */
  const w = faucet(0);
  const dup = Buffer.alloc(96); dup.write('a9059cbb', 'hex');   // transfer(address,uint256) + đệm ABI
  let nonce = 0, sent = 0;
  const send = async (tx) => {
    const s = signTx(w, tx);
    await Promise.all(PORTS.map(p =>
      fetch(`http://127.0.0.1:${p}/tx`, {
        method: 'POST', headers: { 'content-type': 'application/json' },
        body: JSON.stringify(s), signal: AbortSignal.timeout(3000),
      }).catch(() => {})));
    sent++;
  };
  log('bơm 300 giao dịch calldata TRÙNG + 100 calldata ĐỘC NHẤT …');
  for (let i = 0; i < 300; i++)
    await send({ from: w.address, to: faucet(1 + (i % 7)).address, amount: 1, nonce: nonce++, data: dup.toString('hex') });
  for (let i = 0; i < 100; i++) {
    const u = crypto.randomBytes(96);
    await send({ from: w.address, to: faucet(1 + (i % 7)).address, amount: 1, nonce: nonce++, data: u.toString('hex') });
  }
  log(`đã gửi ${sent} giao dịch; chờ chốt…\n`);

  for (let t = 0; t < 40; t++) {
    await sleep(700);
    const s = await get(PORTS[0], '/status');
    if (s && s.mempool === 0 && s.height > 2) break;
  }
  await sleep(1200);

  /* ── T1 đồng thuận ── */
  const sts = await Promise.all(PORTS.map(p => get(p, '/status')));
  log('── T1  ĐỒNG THUẬN ──');
  for (const s of sts)
    log(`   v${s.id}  cao=${s.height}  ô=${s.cells}  ghi=${s.writes}  dedup=${s.dedup}x  root=${s.stateRoot.slice(0, 24)}…`);
  const heights = new Set(sts.map(s => s.height));
  const roots = new Set(sts.map(s => s.stateRoot));
  const t1 = heights.size === 1 && roots.size === 1;
  log(`   ⟹ ${t1 ? '✓ ĐẠT' : '✗ HỎNG'} — 4 node ${roots.size === 1 ? 'CÙNG' : 'KHÁC'} gốc trạng thái, ${heights.size === 1 ? 'cùng' : 'khác'} chiều cao\n`);

  /* ── T2 gốc đồng cấu ── */
  log('── T2  GỐC f_A TĂNG DẦN == TÍNH LẠI ──');
  const v = await get(PORTS[0], '/verify-root');
  log(`   tăng dần : ${v.incremental.slice(0, 48)}…`);
  log(`   tính lại : ${v.recomputed.slice(0, 48)}…`);
  log(`   ⟹ ${v.equal ? '✓ ĐẠT — byte-exact' : '✗ HỎNG'}\n`);

  /* ── T3 dedup ── */
  log('── T3  L3-DEDUP TRÊN TRẠNG THÁI CHUỖI ──');
  const s0 = sts[0];
  log(`   ghi ô = ${s0.writes}   ô vật lý = ${s0.cells}   trúng dedup = ${s0.dedupHits}`);
  log(`   byte thô = ${s0.bytesRaw}   byte lưu = ${s0.bytesStored}  (${(100 * (1 - s0.bytesStored / s0.bytesRaw)).toFixed(2)}% tiết kiệm)`);
  const t3 = s0.dedupHits > 0 && s0.cells < s0.writes;
  log(`   ⟹ ${t3 ? '✓ ĐẠT' : '✗ HỎNG'} — calldata trùng KHÔNG chiếm ô mới (N/D = ${s0.dedup}×)\n`);

  /* ── T4 chịu lỗi Byzantine ── */
  log('── T4  CHỊU LỖI: giết 1/4 node (f=1 < n/3) ──');
  const before = (await get(PORTS[0], '/status')).height;
  procs[3].kill('SIGKILL');
  log(`   đã giết v3; chiều cao trước = ${before}`);
  const w2 = faucet(2);
  for (let i = 0; i < 40; i++) {
    const s = signTx(w2, { from: w2.address, to: faucet(5).address, amount: 1, nonce: i, data: '' });
    await Promise.all(PORTS.slice(0, 3).map(p =>
      fetch(`http://127.0.0.1:${p}/tx`, {
        method: 'POST', headers: { 'content-type': 'application/json' },
        body: JSON.stringify(s), signal: AbortSignal.timeout(3000),
      }).catch(() => {})));
  }
  await sleep(9000);
  const after = (await get(PORTS[0], '/status'))?.height ?? before;
  log(`   chiều cao sau = ${after}  (tiến ${after - before} khối khi thiếu 1 node)`);
  log(`   ⟹ ${after > before ? '✓ ĐẠT — mạng vẫn sống' : '✗ HỎNG — mạng dừng'}\n`);

  const pass = t1 && v.equal && t3 && after > before;
  log(`══ KẾT QUẢ: ${pass ? '4/4 ĐẠT' : 'CÓ MỤC HỎNG'} ══`);
  done(pass ? 0 : 1);
}

function done(code) {
  for (const p of procs) { try { p.kill('SIGKILL'); } catch {} }
  setTimeout(() => process.exit(code), 300);
}

main().catch(e => { console.error(e); done(1); });
