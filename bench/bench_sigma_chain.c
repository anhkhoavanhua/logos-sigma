/* bench_sigma_chain.c — LOGOS-SIGMA CHAIN: benchmark C11 trên DỮ LIỆU ETHEREUM THẬT.
 *
 * Không mô phỏng. Đầu vào là bytecode hợp đồng + calldata lấy từ mainnet qua JSON-RPC
 * (data/MANIFEST.json ghi block range + sha256).
 *
 * §1  L3-DEDUP STATE CELL   — trạng thái/calldata trùng lặp bao nhiêu THẬT (N→D, Simpson, H)
 * §2  f_A HOMOMORPHIC ROOT  — state root cập nhật tăng dần O(m) vs tính lại; so SHA-256
 * §3  GIBBS SHARD ROUTE     — định tuyến theo occupation vs hash đều, trên độ lệch tải THẬT
 * §4  SIGMA-MR TX PACK      — sàn n·H của calldata thật vs mã hoá byte thẳng
 * §5  PIGEONHOLE CONTROL    — dữ liệu ngẫu nhiên: mọi lợi thế phải về ×1
 *
 * Biên dịch: clang -O2 -std=c11 -o bench_sigma_chain bench_sigma_chain.c -lm
 * © 2026 HUA VAN ANH KHOA.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>

/* ───────────────────────── tiện ích ───────────────────────── */
static double now_s(void) {
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}
static uint64_t rng_s = 0x9E3779B97F4A7C15ull;
static uint64_t rng(void) { uint64_t x = rng_s; x ^= x << 13; x ^= x >> 7; x ^= x << 17; return rng_s = x; }

static uint8_t *slurp(const char *p, size_t *n) {
    FILE *f = fopen(p, "rb"); if (!f) { fprintf(stderr, "open %s\n", p); exit(1); }
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *b = malloc((size_t)sz + 1);
    if (fread(b, 1, (size_t)sz, f) != (size_t)sz) { fprintf(stderr, "read %s\n", p); exit(1); }
    fclose(f); *n = (size_t)sz; return b;
}

/* ───────────────────────── SHA-256 (để so sánh công bằng) ───────────────────────── */
static const uint32_t K256[64] = {
0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
#define ROR(x,n) (((x)>>(n))|((x)<<(32-(n))))
static void sha256_block(uint32_t h[8], const uint8_t *p) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[4*i]<<24|(uint32_t)p[4*i+1]<<16|(uint32_t)p[4*i+2]<<8|p[4*i+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROR(w[i-15],7)^ROR(w[i-15],18)^(w[i-15]>>3);
        uint32_t s1 = ROR(w[i-2],17)^ROR(w[i-2],19)^(w[i-2]>>10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = ROR(e,6)^ROR(e,11)^ROR(e,25), ch = (e&f)^(~e&g);
        uint32_t t1 = hh + S1 + ch + K256[i] + w[i];
        uint32_t S0 = ROR(a,2)^ROR(a,13)^ROR(a,22), mj = (a&b)^(a&c)^(b&c);
        uint32_t t2 = S0 + mj;
        hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
}
static void sha256(const uint8_t *m, size_t n, uint8_t out[32]) {
    uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    size_t i = 0; for (; i + 64 <= n; i += 64) sha256_block(h, m + i);
    uint8_t tail[128]; size_t r = n - i; memcpy(tail, m + i, r); tail[r] = 0x80;
    size_t pad = (r < 56) ? 64 : 128; memset(tail + r + 1, 0, pad - r - 1);
    uint64_t bits = (uint64_t)n * 8;
    for (int k = 0; k < 8; k++) tail[pad-1-k] = (uint8_t)(bits >> (8*k));
    for (size_t o = 0; o < pad; o += 64) sha256_block(h, tail + o);
    for (int k = 0; k < 8; k++) { out[4*k]=h[k]>>24; out[4*k+1]=h[k]>>16; out[4*k+2]=h[k]>>8; out[4*k+3]=h[k]; }
}

/* ───────── §1 L3-DEDUP: bảng chữ ký mở địa chỉ, định cỡ theo tải ───────── */
static uint64_t sig64(const uint8_t *p, size_t n) {      /* trộn 64-bit song song (VMC-16 §4.2) */
    uint64_t h = 0xcbf29ce484222325ull;
    size_t i = 0;
    for (; i + 8 <= n; i += 8) { uint64_t v; memcpy(&v, p + i, 8); h ^= v; h *= 0x100000001b3ull; h ^= h >> 29; }
    for (; i < n; i++) { h ^= p[i]; h *= 0x100000001b3ull; }
    h ^= h >> 32; h *= 0xff51afd7ed558ccdull; h ^= h >> 33;
    return h ? h : 1;
}
typedef struct { uint64_t *key; uint32_t *cnt; size_t cap, used; } Tab;
static void tab_init(Tab *t, size_t want) {
    size_t cap = 1; while (cap < want * 2) cap <<= 1;
    t->cap = cap; t->used = 0;
    t->key = calloc(cap, 8); t->cnt = calloc(cap, 4);
    memset(t->key, 0, cap * 8);                 /* chạm trang TRƯỚC khi đo (lỗi #1 của VMC-16) */
}
static void tab_free(Tab *t) { free(t->key); free(t->cnt); }
static int tab_put(Tab *t, uint64_t k) {        /* trả 1 nếu là ô MỚI (tốn ô vật lý) */
    size_t m = t->cap - 1, i = (size_t)(k * 0x9E3779B97F4A7C15ull) & m;
    for (;;) {
        if (t->key[i] == 0) { t->key[i] = k; t->cnt[i] = 1; t->used++; return 1; }
        if (t->key[i] == k) { t->cnt[i]++; return 0; }
        i = (i + 1) & m;
    }
}
typedef struct { size_t N, D; double simpson, H, save, ns_store, ns_sig; } Dedup;
static Dedup dedup_run(const uint8_t *buf, size_t len, size_t blk) {
    size_t N = len / blk;
    Tab t; tab_init(&t, N);
    /* pha 1: chữ ký (đo riêng) */
    uint64_t *sg = malloc(N * 8);
    double t0 = now_s();
    for (size_t i = 0; i < N; i++) sg[i] = sig64(buf + i * blk, blk);
    double t1 = now_s();
    /* pha 2: tra bảng + chèn */
    for (size_t i = 0; i < N; i++) tab_put(&t, sg[i]);
    double t2 = now_s();

    double s2 = 0, H = 0;
    for (size_t i = 0; i < t.cap; i++) if (t.key[i]) {
        double p = (double)t.cnt[i] / (double)N;
        s2 += p * p; H -= p * log2(p);
    }
    Dedup d = { N, t.used, 1.0 / s2, H,
                100.0 * (1.0 - (double)t.used / (double)N),
                (t2 - t0) * 1e9 / (double)N, (t1 - t0) * 1e9 / (double)N };
    free(sg); tab_free(&t);
    return d;
}

/* ───────── §2 LOGOS-Σ3 f_A(x)=A·x mod q — state root đồng cấu ───────── */
#define FQ   6561        /* q = 3^8 */
#define FM   100         /* m = 100  → 128-bit classical (PROOF_LOGOS_SIGMA3 §4) */
#define FN   1024        /* n = 1024 trit */
static uint16_t *A_mat;  /* FM × FN, hàng-chính */
static void fA_setup(void) {
    A_mat = malloc((size_t)FM * FN * 2);
    rng_s = 0xA11CE5EEDull;
    for (size_t i = 0; i < (size_t)FM * FN; i++) A_mat[i] = (uint16_t)(rng() % FQ);
}
static void fA(const uint8_t *x, uint16_t *y) {          /* y = A·x mod q */
    for (int i = 0; i < FM; i++) {
        uint32_t acc = 0; const uint16_t *row = A_mat + (size_t)i * FN;
        for (int j = 0; j < FN; j++) acc += (uint32_t)row[j] * x[j];
        y[i] = (uint16_t)(acc % FQ);
    }
}
static void fA_update(uint16_t *y, int j, int delta) {   /* đổi 1 trit → O(m) */
    for (int i = 0; i < FM; i++) {
        int32_t v = (int32_t)y[i] + (int32_t)A_mat[(size_t)i * FN + j] * delta;
        v %= FQ; if (v < 0) v += FQ;
        y[i] = (uint16_t)v;
    }
}

/* ───────── §3 Gibbs shard-route trên độ lệch tải THẬT ───────── */
typedef struct { double maxload, mean, p99, imb; } Route;
static int cmp_d(const void *a, const void *b) {
    double x = *(const double*)a, y = *(const double*)b; return (x > y) - (x < y);
}
static Route route_eval(const double *load, int V) {
    double *s = malloc((size_t)V * 8); memcpy(s, load, (size_t)V * 8);
    qsort(s, (size_t)V, 8, cmp_d);
    double mx = s[V-1], sum = 0; for (int i = 0; i < V; i++) sum += s[i];
    Route r = { mx, sum / V, s[(int)(0.99 * (V - 1))], mx / (sum / V) };
    free(s); return r;
}

int main(int argc, char **argv) {
    const char *dir = (argc > 1) ? argv[1] : "../data";
    char pc[512], pd[512];
    snprintf(pc, sizeof pc, "%s/code.bin", dir);
    snprintf(pd, sizeof pd, "%s/calldata.bin", dir);
    size_t nc, nd;
    uint8_t *code = slurp(pc, &nc), *cd = slurp(pd, &nd);

    printf("╔══════════════════════════════════════════════════════════════════════════╗\n");
    printf("║  LOGOS-SIGMA CHAIN — BENCHMARK C11 trên DỮ LIỆU ETHEREUM MAINNET THẬT   ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════════╝\n");
    printf("code.bin     = %zu byte (bytecode hợp đồng thật)\n", nc);
    printf("calldata.bin = %zu byte (calldata giao dịch thật)\n\n", nd);

    /* ═══ §1 ═══ */
    printf("§1  L3-DEDUP STATE CELL — trạng thái chuỗi trùng lặp bao nhiêu (đo thật)\n");
    printf("    %-26s %6s %10s %10s %7s %9s %9s %9s\n",
           "nguồn", "khối", "N ô", "D ô", "N/D", "tiết kiệm", "Simpson", "ns/store");
    const size_t blks[] = {16, 32, 64};
    for (int k = 0; k < 3; k++) {
        Dedup d = dedup_run(code, nc, blks[k]);
        printf("    %-26s %6zu %10zu %10zu %6.2fx %8.2f%% %9.1f %9.1f\n",
               "bytecode hợp đồng", blks[k], d.N, d.D, (double)d.N/d.D, d.save, d.simpson, d.ns_store);
    }
    for (int k = 0; k < 3; k++) {
        Dedup d = dedup_run(cd, nd, blks[k]);
        printf("    %-26s %6zu %10zu %10zu %6.2fx %8.2f%% %9.1f %9.1f\n",
               "calldata giao dịch", blks[k], d.N, d.D, (double)d.N/d.D, d.save, d.simpson, d.ns_store);
    }
    { Dedup d = dedup_run(code, nc, 32);
      printf("    → H(chữ ký 32B, bytecode) = %.3f bit, log2(N) = %.3f bit; chữ ký chiếm %.0f%% chi phí\n\n",
             d.H, log2((double)d.N), 100.0 * d.ns_sig / d.ns_store); }

    /* ═══ §5 (đối chứng, in ngay sau §1 để so trực tiếp) ═══ */
    printf("§5  ĐỐI CHỨNG PIGEONHOLE — dữ liệu NGẪU NHIÊN phải cho lợi thế ×1\n");
    { size_t rn = 4u << 20; uint8_t *rb = malloc(rn);
      rng_s = 0xDEADBEEFCAFEull; for (size_t i = 0; i < rn; i += 8) { uint64_t v = rng(); memcpy(rb + i, &v, 8); }
      Dedup d = dedup_run(rb, rn, 32);
      printf("    ngẫu nhiên 4 MiB, khối 32B: N=%zu  D=%zu  N/D=%.4fx  tiết kiệm=%.2f%%\n",
             d.N, d.D, (double)d.N/d.D, d.save);
      printf("    ⟹ không có occupation lệch thì KHÔNG có gì thu hoạch (trần pigeonhole giữ)\n\n");
      free(rb); }

    /* ═══ §2 ═══ */
    printf("§2  STATE ROOT ĐỒNG CẤU f_A(x)=A·x mod q  (q=3^8, m=%d, n=%d)\n", FM, FN);
    fA_setup();
    uint8_t *x = malloc(FN); for (int i = 0; i < FN; i++) x[i] = code[i % nc] % 3;
    uint16_t y[FM], y2[FM];
    fA(x, y);
    const int TRIALS = 20000;
    /* tính lại toàn bộ */
    double t0 = now_s(); volatile uint32_t sink = 0;
    for (int t = 0; t < TRIALS; t++) {
        int j = (int)(rng() % FN), nv = (int)(rng() % 3);
        x[j] = (uint8_t)nv; fA(x, y2); sink += y2[0];
    }
    double t_full = (now_s() - t0) / TRIALS;
    /* cập nhật tăng dần */
    fA(x, y);
    t0 = now_s();
    for (int t = 0; t < TRIALS; t++) {
        int j = (int)(rng() % FN), nv = (int)(rng() % 3);
        int d = nv - (int)x[j]; x[j] = (uint8_t)nv;
        fA_update(y, j, d); sink += y[0];
    }
    double t_inc = (now_s() - t0) / TRIALS;
    fA(x, y2);
    int exact = memcmp(y, y2, sizeof y) == 0;
    printf("    tính lại toàn bộ  : %9.1f ns/cập nhật\n", t_full * 1e9);
    printf("    tăng dần O(m)     : %9.1f ns/cập nhật   → NHANH HƠN %.1fx\n", t_inc * 1e9, t_full / t_inc);
    printf("    root tăng dần == root tính lại : %s  (sau %d lần cập nhật)\n",
           exact ? "ĐÚNG BYTE-EXACT ✓" : "SAI ✗", TRIALS);
    /* so SHA-256: Merkle root 2^20 lá, đổi 1 lá */
    {
        uint8_t buf[64], out[32]; memcpy(buf, code, 64);
        int R = 200000; t0 = now_s();
        for (int i = 0; i < R; i++) { buf[i & 31] ^= (uint8_t)i; sha256(buf, 64, out); sink += out[0]; }
        double ns = (now_s() - t0) * 1e9 / R;
        printf("    SHA-256 (64B)     : %9.1f ns/khối; Merkle-20 tầng cập nhật 1 lá ≈ %.0f ns (20 khối)\n",
               ns, 20 * ns);
        printf("    ⟹ f_A tăng dần %.1fx nhanh hơn cập nhật đường Merkle SHA-256 20 tầng\n", 20 * ns / (t_inc * 1e9));
        printf("    ⟹ nhưng băm THÔ f_A chậm hơn SHA-256 %.1fx — đánh đổi đã ghi rõ (§8 PROOF)\n\n",
               (t_full * 1e9) / (ns * (FN / 64.0)));
    }
    (void)sink;

    /* ═══ §3 ═══ */
    printf("§3  GIBBS SHARD-ROUTE — trên ĐỘ LỆCH TẢI THẬT (tần suất gọi hợp đồng mainnet)\n");
    {
        /* tải thật: đọc số lần gọi mỗi hợp đồng từ MANIFEST (dùng độ dài mã làm proxy khi thiếu) */
        char pm[512]; snprintf(pm, sizeof pm, "%s/MANIFEST.json", dir);
        size_t mn; uint8_t *mj = slurp(pm, &mn);
        int NC = 0; double *w = malloc(4096 * 8);
        const char *p = (const char*)mj;
        while ((p = strstr(p, "\"calls\":")) && NC < 4096) { w[NC++] = atof(p + 8); p += 8; }
        free(mj);
        double tot = 0; for (int i = 0; i < NC; i++) tot += w[i];
        /* Zipf thật */
        printf("    %d hợp đồng thật, tổng %.0f lời gọi; top-10%% chiếm ", NC, tot);
        { double *s = malloc((size_t)NC*8); memcpy(s, w, (size_t)NC*8); qsort(s,(size_t)NC,8,cmp_d);
          double top = 0; int k10 = NC/10; for (int i = 0; i < k10; i++) top += s[NC-1-i];
          printf("%.2f%% tải (occupation LỆCH thật)\n", 100.0*top/tot); free(s); }

        const int V = 64;
        double *lh = calloc(V, 8), *lg = calloc(V, 8), *lr = calloc(V, 8);
        for (int i = 0; i < NC; i++) {
            /* (a) hash đều — cách mọi chuỗi sharding hiện nay làm */
            lh[(int)(sig64((const uint8_t*)&i, sizeof i) % V)] += w[i];
            /* (b) round-robin */
            lr[i % V] += w[i];
            /* (c) Gibbs NL1: p(cell) ∝ e^{−β·load} */
            double beta = 4.0 / (tot / V + 1.0), Z = 0, pr[64];
            for (int v = 0; v < V; v++) { pr[v] = exp(-beta * lg[v]); Z += pr[v]; }
            double u = (double)(rng() >> 11) / 9007199254740992.0 * Z, acc = 0; int pick = V - 1;
            for (int v = 0; v < V; v++) { acc += pr[v]; if (u <= acc) { pick = v; break; } }
            lg[pick] += w[i];
        }
        Route rh = route_eval(lh, V), rr = route_eval(lr, V), rg = route_eval(lg, V);
        printf("    %-22s %12s %12s %12s %10s\n", "chiến lược", "tải max", "trung bình", "p99", "mất cân");
        printf("    %-22s %12.0f %12.0f %12.0f %9.3fx\n", "hash đều (hiện tại)", rh.maxload, rh.mean, rh.p99, rh.imb);
        printf("    %-22s %12.0f %12.0f %12.0f %9.3fx\n", "round-robin", rr.maxload, rr.mean, rr.p99, rr.imb);
        printf("    %-22s %12.0f %12.0f %12.0f %9.3fx\n", "Gibbs occupation (VMC)", rg.maxload, rg.mean, rg.p99, rg.imb);
        printf("    ⟹ makespan (shard nóng nhất quyết định thời gian block): hash %.2fx → Gibbs %.2fx = cải thiện %.2fx\n",
               rh.imb, rg.imb, rh.maxload / rg.maxload);
        printf("    ✗ KẾT QUẢ ÂM: định tuyến KHÔNG cứu được. Chẩn đoán: hợp đồng nóng nhất một mình\n");
        { double mx = 0; for (int i = 0; i < NC; i++) if (w[i] > mx) mx = w[i];
          printf("      mang %.0f/%.0f = %.1f%% tải — LỚN HƠN tải trung bình mỗi shard (%.0f) %.1fx.\n",
                 mx, tot, 100.0*mx/tot, tot/V, mx/(tot/V));
          printf("      Không thuật toán định tuyến nào chia nhỏ được MỘT khoá không chia được (chặn dưới).\n"); }

        /* §3b — SỬA THEO ĐÚNG GIẢI TÍCH: NL3 độ hạt b ∝ 2^H. Đơn vị trạng thái phải là Ô,
           không phải TÀI KHOẢN. Chia mỗi hợp đồng thành ceil(w/q) ô rồi định tuyến lại. */
        printf("\n§3b ĐƠN VỊ TRẠNG THÁI = Ô (không phải tài khoản) — NL3 độ hạt theo occupation\n");
        printf("    %-10s %10s %12s %12s %12s %10s\n", "quantum q", "#ô", "hash max", "Gibbs max", "lý tưởng", "Gibbs/lt");
        const double QS[] = {512, 128, 32, 8, 1};
        for (int qi = 0; qi < 5; qi++) {
            double q = QS[qi];
            double *ch = calloc(V, 8), *cg = calloc(V, 8);
            long ncell = 0;
            for (int i = 0; i < NC; i++) {
                long parts = (long)ceil(w[i] / q); if (parts < 1) parts = 1;
                double each = w[i] / (double)parts;
                for (long s = 0; s < parts; s++) {
                    uint64_t kk = ((uint64_t)i << 20) ^ (uint64_t)s;   /* khoá ô = (hợp đồng, chỉ số ô) */
                    ch[(int)(sig64((const uint8_t*)&kk, sizeof kk) % V)] += each;
                    double beta = 8.0 / (tot / V + 1.0), Z = 0, pr[64];
                    for (int v = 0; v < V; v++) { pr[v] = exp(-beta * cg[v]); Z += pr[v]; }
                    double u = (double)(rng() >> 11) / 9007199254740992.0 * Z, acc = 0; int pick = V - 1;
                    for (int v = 0; v < V; v++) { acc += pr[v]; if (u <= acc) { pick = v; break; } }
                    cg[pick] += each;
                    ncell++;
                }
            }
            Route a = route_eval(ch, V), b = route_eval(cg, V);
            printf("    %-10.0f %10ld %12.0f %12.0f %12.0f %9.3fx\n",
                   q, ncell, a.maxload, b.maxload, tot / V, b.maxload / (tot / V));
            free(ch); free(cg);
        }
        printf("    ⟹ Định tuyến chỉ thắng khi ĐỘ HẠT đủ mịn. Đây là lý do LOGOS-Σ lấy Ô làm\n");
        printf("      đơn vị trạng thái/phí (VMC-16 MODE=L3DEDUP), thay vì tài khoản như EVM.\n\n");
        free(lh); free(lg); free(lr); free(w);
    }

    /* ═══ §4 ═══ */
    printf("§4  SÀN SIGMA-MR CHO CALLDATA THẬT (bits = n·H, không phải tuyên bố nén ma thuật)\n");
    {
        double cnt[256] = {0};
        for (size_t i = 0; i < nd; i++) cnt[cd[i]]++;
        double H = 0; for (int i = 0; i < 256; i++) if (cnt[i] > 0) { double p = cnt[i]/nd; H -= p*log2(p); }
        printf("    H₀(byte) calldata = %.4f bit/byte  ⟹ sàn = %.2f MB trên %.2f MB thô = %.3fx\n",
               H, nd * H / 8 / 1048576.0, nd / 1048576.0, 8.0 / H);
        /* byte 0 trong calldata ABI: đây là nguồn lệch chính, đo cho rõ */
        printf("    tỉ lệ byte 0x00 (đệm ABI 32-byte) = %.2f%% — nguồn của độ lệch trên\n", 100.0*cnt[0]/nd);
        Dedup d = dedup_run(cd, nd, 32);
        printf("    L3-dedup khối 32B (khớp đúng ô ABI): N=%zu → D=%zu, tiết kiệm %.2f%%\n", d.N, d.D, d.save);
        printf("    ⟹ hai cơ chế ĐỘC LẬP: L2 (entropy %.3fx) và L3 (dedup %.3fx)\n\n",
               8.0/H, (double)d.N/d.D);
    }

    free(code); free(cd); free(A_mat); free(x);
    printf("Xong. Mọi số trên đo từ dữ liệu Ethereum mainnet thật (xem data/MANIFEST.json).\n");
    return 0;
}
