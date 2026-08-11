/* sigma-core.mjs — LOGOS-Σ: lõi giao thức.
 *
 * Bốn thứ, đúng như ARCH_LOGOS_SIGMA_CHAIN mô tả:
 *   1. LOGOS-Σ3  f_A(x)=A·x mod q   — cam kết đồng cấu, cập nhật tăng dần O(m)
 *   2. ΣCellStore                    — trạng thái là Ô nội-dung-địa-chỉ (L3-dedup)
 *   3. GibbsRouter                   — gán ô → shard theo p(v) ∝ e^{−β·load}
 *   4. ΣVM                           — thực thi giao dịch trên ô, phí tính THEO Ô
 *
 * Chữ ký dùng Ed25519 của Node (đã kiểm định). ML-DSA (FIPS 204) là đích cho mainnet
 * nhưng Node chưa có sẵn — ghi rõ ở §10 tài liệu kiến trúc, không giả vờ đã có.
 *
 * © 2026 HUA VAN ANH KHOA.
 */
import crypto from 'node:crypto';

/* ═══════════════════ 1. LOGOS-Σ3 — cam kết đồng cấu ═══════════════════ */

export const FQ = 6561;   // q = 3^8
export const FM = 100;    // m = 100  → 128-bit classical (PROOF_LOGOS_SIGMA3 §4)
export const FN = 1024;   // n = 1024 trit

/** Ma trận công khai A, sinh TẤT ĐỊNH từ seed — mọi node phải dựng ra y hệt. */
export function buildA(seed = 'LOGOS-SIGMA-GENESIS-A') {
  const A = new Uint16Array(FM * FN);
  let buf = Buffer.alloc(0), off = 0;
  let counter = 0;
  const next = () => {
    if (off + 2 > buf.length) {
      buf = crypto.createHash('shake256', { outputLength: 65536 })
        .update(`${seed}#${counter++}`).digest();
      off = 0;
    }
    const v = buf.readUInt16LE(off); off += 2; return v;
  };
  for (let i = 0; i < A.length; i++) {
    let v; do { v = next(); } while (v >= 65536 - (65536 % FQ)); // loại bỏ lệch modulo
    A[i] = v % FQ;
  }
  return A;
}

/** Cam kết đồng cấu: y = A·x mod q. x là vector trit {0,1,2} dài FN. */
export function fA(A, x) {
  const y = new Uint16Array(FM);
  for (let i = 0; i < FM; i++) {
    let acc = 0; const base = i * FN;
    for (let j = 0; j < FN; j++) acc += A[base + j] * x[j];
    y[i] = acc % FQ;
  }
  return y;
}

/** Cập nhật tăng dần: đổi trit j một lượng delta ⟹ y += delta·A[:,j].  O(m), không O(n). */
export function fAUpdate(A, y, j, delta) {
  for (let i = 0; i < FM; i++) {
    let v = (y[i] + A[i * FN + j] * delta) % FQ;
    if (v < 0) v += FQ;
    y[i] = v;
  }
  return y;
}

/** Gộp hai cam kết = PHÉP CỘNG. Đây là thứ Merkle-SHA không thể có (PROOF §8.3). */
export function fAAdd(y1, y2) {
  const out = new Uint16Array(FM);
  for (let i = 0; i < FM; i++) out[i] = (y1[i] + y2[i]) % FQ;
  return out;
}

export const rootHex = (y) => Buffer.from(y.buffer, y.byteOffset, y.byteLength).toString('hex');

/** Ánh xạ một ô (sig, value) vào vector trit — vị trí và lượng thay đổi đều tất định. */
export function cellToTrits(sig) {
  const h = crypto.createHash('sha256').update(sig).digest();
  // 32 vị trí độc lập trong không gian FN, mỗi vị trí mang một trit
  const slots = [];
  for (let k = 0; k < 32; k++) {
    const j = ((h[k] << 8 | h[(k + 1) & 31]) % FN);
    const t = h[(k + 7) & 31] % 3;
    slots.push([j, t]);
  }
  return slots;
}

/* ═══════════════════ 2. ΣCellStore — trạng thái là Ô ═══════════════════ */

/** Chữ ký ô = LOGOS-Σ3 rút gọn (SHA-256 làm bộ nén nhanh; f_A giữ vai trò CAM KẾT). */
export const cellSig = (buf) => crypto.createHash('sha256').update(buf).digest('hex').slice(0, 32);

export class CellStore {
  constructor(A) {
    this.A = A;
    this.cells = new Map();      // sig → { value: Buffer, rc: số tham chiếu }
    this.accounts = new Map();   // address → { balance, nonce, cells: Set<sig> }
    this.root = new Uint16Array(FM);
    this.stats = { writes: 0, dedupHits: 0, bytesRaw: 0, bytesStored: 0 };
  }

  /** Ghi một ô. Nếu nội dung đã tồn tại ⟹ KHÔNG tốn ô mới (L3-dedup) và gốc KHÔNG đổi. */
  put(value) {
    const sig = cellSig(value);
    this.stats.writes++;
    this.stats.bytesRaw += value.length;
    const hit = this.cells.get(sig);
    if (hit) { hit.rc++; this.stats.dedupHits++; return { sig, fresh: false }; }
    this.cells.set(sig, { value, rc: 1 });
    this.stats.bytesStored += value.length;
    for (const [j, t] of cellToTrits(sig)) fAUpdate(this.A, this.root, j, t);
    return { sig, fresh: true };
  }

  get(sig) { return this.cells.get(sig)?.value ?? null; }

  account(addr) {
    let a = this.accounts.get(addr);
    if (!a) { a = { balance: 0n, nonce: 0, cells: new Set() }; this.accounts.set(addr, a); }
    return a;
  }

  /** Tính lại gốc từ đầu — dùng để KIỂM CHỨNG gốc tăng dần là đúng. */
  recomputeRoot() {
    const x = new Uint8Array(FN);
    const acc = new Uint16Array(FM);
    for (const sig of this.cells.keys())
      for (const [j, t] of cellToTrits(sig)) fAUpdate(this.A, acc, j, t);
    void x;
    return acc;
  }

  dedupRatio() {
    return this.stats.writes ? this.stats.writes / this.cells.size : 1;
  }
}

/* ═══════════════════ 3. GibbsRouter — NL1 ═══════════════════ */

export class GibbsRouter {
  constructor(nShards = 16, beta = null) {
    this.n = nShards;
    this.load = new Float64Array(nShards);
    this.beta = beta;                 // null ⟹ tự chỉnh theo tải trung bình
    this.total = 0;
  }
  route(key, weight = 1) {
    const beta = this.beta ?? (8 / (this.total / this.n + 1));
    const p = new Float64Array(this.n);
    let Z = 0;
    for (let v = 0; v < this.n; v++) { p[v] = Math.exp(-beta * this.load[v]); Z += p[v]; }
    // tất định theo key (mọi node phải ra cùng kết quả) — dùng key làm nguồn u
    const h = crypto.createHash('sha256').update(String(key)).digest();
    const u = (h.readUInt32BE(0) / 4294967296) * Z;
    let acc = 0, pick = this.n - 1;
    for (let v = 0; v < this.n; v++) { acc += p[v]; if (u <= acc) { pick = v; break; } }
    this.load[pick] += weight; this.total += weight;
    return pick;
  }
  imbalance() {
    const mean = this.total / this.n;
    return mean ? Math.max(...this.load) / mean : 1;
  }
}

/** Đối chứng: định tuyến bằng hash đều — cách mọi chuỗi hiện nay làm. */
export class HashRouter {
  constructor(n = 16) { this.n = n; this.load = new Float64Array(n); this.total = 0; }
  route(key, weight = 1) {
    const h = crypto.createHash('sha256').update(String(key)).digest();
    const v = h.readUInt32BE(0) % this.n;
    this.load[v] += weight; this.total += weight; return v;
  }
  imbalance() { const m = this.total / this.n; return m ? Math.max(...this.load) / m : 1; }
}

/* ═══════════════════ 4. Ví + giao dịch ═══════════════════ */

export function newWallet() {
  const { publicKey, privateKey } = crypto.generateKeyPairSync('ed25519');
  const pub = publicKey.export({ type: 'spki', format: 'der' });
  const address = 'Σ' + crypto.createHash('sha256').update(pub).digest('hex').slice(0, 40);
  return { address, publicKey, privateKey };
}

const txBody = (tx) => Buffer.from(JSON.stringify({
  from: tx.from, to: tx.to, amount: String(tx.amount), nonce: tx.nonce,
  data: tx.data ?? '', kind: tx.kind ?? 'transfer',
}));

export function signTx(wallet, tx) {
  const body = txBody(tx);
  const sig = crypto.sign(null, body, wallet.privateKey).toString('base64');
  const pub = wallet.publicKey.export({ type: 'spki', format: 'der' }).toString('base64');
  return { ...tx, sig, pub, hash: crypto.createHash('sha256').update(body).digest('hex') };
}

export function verifyTx(tx) {
  try {
    const pub = crypto.createPublicKey({
      key: Buffer.from(tx.pub, 'base64'), format: 'der', type: 'spki',
    });
    const addr = 'Σ' + crypto.createHash('sha256')
      .update(pub.export({ type: 'spki', format: 'der' })).digest('hex').slice(0, 40);
    if (addr !== tx.from) return false;
    return crypto.verify(null, txBody(tx), pub, Buffer.from(tx.sig, 'base64'));
  } catch { return false; }
}

/* ═══════════════════ 5. ΣVM — phí tính THEO Ô ═══════════════════ */

export const FEE = {
  base: 1n,          // mỗi giao dịch
  freshCell: 10n,    // ô MỚI (thật sự chiếm chỗ trạng thái)
  dupCell: 1n,       // ô TRÙNG (dedup — chỉ tăng bộ đếm tham chiếu)
  menuTaxBps: 900n,  // VMC-IMODE: 9,00 % doanh thu qua ΣMenu
  spShareBps: 8500n, // VMC-MONTERNET: 85 % về nhà phát triển
};

export class SigmaVM {
  constructor(store) { this.store = store; this.menu = new Map(); }

  /** Trả { ok, fee, effects } — KHÔNG tự ghi; caller quyết định áp dụng. */
  execute(tx) {
    if (!verifyTx(tx)) return { ok: false, err: 'chữ ký sai' };
    const from = this.store.account(tx.from);
    if (from.nonce !== tx.nonce) return { ok: false, err: `nonce ${tx.nonce} ≠ ${from.nonce}` };

    let fee = FEE.base, fresh = 0, dup = 0;
    const cells = [];
    if (tx.data) {
      const raw = Buffer.from(tx.data, 'hex');
      // đơn vị trạng thái là Ô 32 byte — cùng độ hạt đã đo trong bench §1
      for (let o = 0; o < raw.length; o += 32) {
        const chunk = raw.subarray(o, Math.min(o + 32, raw.length));
        const sig = cellSig(chunk);
        const known = this.store.cells.has(sig);
        if (known) { dup++; fee += FEE.dupCell; } else { fresh++; fee += FEE.freshCell; }
        cells.push(chunk);
      }
    }
    const amount = BigInt(tx.amount ?? 0);
    if (from.balance < amount + fee) return { ok: false, err: 'không đủ số dư' };

    let tax = 0n;
    if (tx.kind === 'menu' && this.menu.has(tx.to)) tax = (amount * FEE.menuTaxBps) / 10000n;

    return { ok: true, fee, tax, fresh, dup, cells, amount };
  }

  apply(tx, r) {
    const from = this.store.account(tx.from), to = this.store.account(tx.to);
    from.balance -= r.amount + r.fee;
    to.balance += r.amount - r.tax;
    from.nonce++;
    for (const c of r.cells) {
      const { sig } = this.store.put(c);
      from.cells.add(sig);
    }
    return r.fee + r.tax;   // về kho bạc giao thức
  }
}

/* ═══════════════════ 6. Khối ═══════════════════ */

export function makeBlock(height, prevHash, txs, root, proposer) {
  const header = {
    height, prevHash, proposer,
    txRoot: crypto.createHash('sha256')
      .update(txs.map(t => t.hash).join('')).digest('hex'),
    stateRoot: rootHex(root),
    time: 0,   // đặt bởi node; giữ tất định trong lõi
  };
  return { header, txs };
}

export const blockHash = (b) =>
  crypto.createHash('sha256').update(JSON.stringify(b.header)).digest('hex');
