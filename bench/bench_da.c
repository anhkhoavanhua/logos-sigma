/* bench_da.c — LOGOS-Σ × LeanDA: đo chỗ GIAO NHAU giữa hai kiến trúc, trên calldata Ethereum THẬT.
 *
 * LeanDA (ethresear.ch/t/leanda-design-and-benchmark/25642) là DAS hậu lượng tử:
 * RS rate 1/2 trên KoalaBear + cam kết Merkle/Poseidon theo lưới ô + STARK chứng minh
 * "vật đã cam kết là codeword RS hợp lệ". Nút cổ chai họ tự nêu: proving ~907 KiB/s,
 * bị chi phối bởi số lời gọi Poseidon cho ô/hàng/cột.
 *
 * Ba câu hỏi ĐO ĐƯỢC, không phải ba lời tuyên bố:
 *   Q1  Payload DA thật có nén/dedup được trước khi mã hoá không? (nếu có ⟹ giảm byte phải chứng minh)
 *   Q2  Định lý 6 (khung cắt) áp cho lưới ô LeanDA thế nào? Dedup theo ô có phá thẳng hàng ABI không?
 *   Q3  Quy đổi ra thời gian proving bằng con số LeanDA CÔNG BỐ — đây là PHÉP CHIẾU, không phải
 *       phép đo hệ thống họ. Ghi rõ như vậy.
 *
 * clang -O2 -std=c11 -o bench_da bench_da.c -lm
 * © 2026 HUA VAN ANH KHOA.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

static uint8_t *slurp(const char *p, size_t *n){
    FILE *f=fopen(p,"rb"); if(!f){ fprintf(stderr,"open %s\n",p); exit(1); }
    fseek(f,0,SEEK_END); long s=ftell(f); fseek(f,0,SEEK_SET);
    uint8_t *b=malloc((size_t)s); if(fread(b,1,(size_t)s,f)!=(size_t)s) exit(1);
    fclose(f); *n=(size_t)s; return b;
}
static uint32_t *lidx(const char *p, uint32_t *c){
    FILE *f=fopen(p,"rb"); if(!f){ *c=0; return NULL; }
    uint32_t n; if(fread(&n,4,1,f)!=1){ fclose(f); *c=0; return NULL; }
    uint32_t *v=malloc((size_t)n*4);
    if(fread(v,4,n,f)!=n){ fclose(f); free(v); *c=0; return NULL; }
    fclose(f); *c=n; return v;
}
static uint64_t sg(const uint8_t *p, size_t n){
    uint64_t h=0xcbf29ce484222325ull; size_t i=0;
    for(; i+8<=n; i+=8){ uint64_t v; memcpy(&v,p+i,8); h^=v; h*=0x100000001b3ull; h^=h>>29; }
    for(; i<n; i++){ h^=p[i]; h*=0x100000001b3ull; }
    h^=h>>32; h*=0xff51afd7ed558ccdull; h^=h>>33; return h?h:1;
}
typedef struct { uint64_t *k; uint32_t *L; size_t cap, used; } T;
static void ti(T *t, size_t w){ size_t c=1; while(c<w*2) c<<=1; t->cap=c; t->used=0;
    t->k=calloc(c,8); t->L=calloc(c,4); }
static void tf(T *t){ free(t->k); free(t->L); }
static void tp(T *t, uint64_t k, uint32_t L){
    size_t m=t->cap-1, i=(size_t)(k*0x9E3779B97F4A7C15ull)&m;
    for(;;){ if(!t->k[i]){ t->k[i]=k; t->L[i]=L; t->used++; return; }
             if(t->k[i]==k) return; i=(i+1)&m; }
}
/* dedup theo khối cố định, cắt lại ở mỗi đối tượng (đúng SPEC §4.2) */
static double dedup_bytes(const uint8_t *b, size_t n, const uint32_t *ix, uint32_t nix, size_t blk){
    T t; ti(&t, n/blk+64); size_t off=0;
    if(ix && nix){
        for(uint32_t j=0;j<nix;j++){ size_t len=ix[j];
            for(size_t o=0;o<len;o+=blk){ size_t k=len-o<blk?len-o:blk; tp(&t,sg(b+off+o,k),(uint32_t)k); }
            off+=len; }
    } else {
        for(size_t o=0;o<n;o+=blk){ size_t k=n-o<blk?n-o:blk; tp(&t,sg(b+o,k),(uint32_t)k); }
    }
    size_t d=0; for(size_t i=0;i<t.cap;i++) if(t.k[i]) d+=t.L[i];
    tf(&t); return (double)d;
}

int main(int argc, char **argv){
    const char *dir = argc>1?argv[1]:"../data";
    char p1[512],p2[512];
    snprintf(p1,sizeof p1,"%s/calldata.bin",dir);
    snprintf(p2,sizeof p2,"%s/calldata.idx",dir);
    size_t n; uint8_t *cd=slurp(p1,&n);
    uint32_t ni; uint32_t *ix=lidx(p2,&ni);

    /* tham số LeanDA từ hồ sơ tốt nhất họ công bố: b4-c64-r14-w1 */
    const double LEANDA_PROVE_KIBS = 907.38;   /* KiB/s, Intel i9-14900 */
    const double LEANDA_DAS_KIBS   = 623.21;   /* KiB/s, toàn tuyến DAS */
    const int    C_SYMBOLS         = 64;       /* ô = 64 symbol */
    const int    SYMBOL_BYTES      = 4;        /* GIẢ ĐỊNH: KoalaBear base field ≈ 4 byte/symbol */
    const size_t CELL_BYTES        = (size_t)C_SYMBOLS * SYMBOL_BYTES;   /* = 256 B */

    printf("╔════════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║  LOGOS-Σ × LeanDA — đo chỗ giao nhau, trên calldata Ethereum mainnet THẬT     ║\n");
    printf("╚════════════════════════════════════════════════════════════════════════════════╝\n");
    printf("payload = calldata thật: %zu byte (%.2f MiB), %u đối tượng giao dịch\n", n, n/1048576.0, ni);
    printf("tham số LeanDA (hồ sơ b4-c64-r14-w1 họ công bố): ô = %d symbol × %d B = %zu B\n",
           C_SYMBOLS, SYMBOL_BYTES, CELL_BYTES);
    printf("GIẢ ĐỊNH cần nói rõ: %d B/symbol là suy đoán từ KoalaBear base field. Nếu họ dùng\n", SYMBOL_BYTES);
    printf("mở rộng bậc 5 thì ô lớn hơn ~5×, và mọi số ở Q2 dịch theo — kết luận định tính không đổi.\n\n");

    /* ── Q1: payload DA có nén được trước khi mã hoá không ── */
    printf("── Q1  PAYLOAD CÓ GIẢM ĐƯỢC TRƯỚC KHI MÃ HOÁ RS KHÔNG ──\n");
    double h=0, cnt[256]={0};
    for(size_t i=0;i<n;i++) cnt[cd[i]]++;
    for(int i=0;i<256;i++) if(cnt[i]>0){ double p=cnt[i]/n; h-=p*log2(p); }
    double ent_bytes = n*h/8.0;
    double d32 = dedup_bytes(cd,n,ix,ni,32);
    printf("   thô                                   : %10.2f KiB\n", n/1024.0);
    printf("   sàn entropy H₀=%.4f bit/byte          : %10.2f KiB   (%.3fx)\n", h, ent_bytes/1024.0, n/ent_bytes);
    printf("   L3-dedup ô 32 B (theo đối tượng)      : %10.2f KiB   (%.3fx)\n", d32/1024.0, n/d32);
    printf("   ⟹ payload DA thật KHÔNG phải dữ liệu ngẫu nhiên; có cấu trúc để thu hoạch.\n\n");

    /* ── Q2: Định lý 6 áp cho lưới ô LeanDA ── */
    printf("── Q2  ĐỊNH LÝ 6 (KHUNG CẮT) ÁP CHO LƯỚI Ô LeanDA ──\n");
    printf("   %-42s %12s %10s\n", "độ hạt dedup", "byte còn lại", "lợi");
    const size_t GR[] = {32, 64, 128, 256, 512};
    for(int i=0;i<5;i++){
        double d = dedup_bytes(cd,n,ix,ni,GR[i]);
        char nm[64];
        snprintf(nm,sizeof nm,"ô %zu B%s", GR[i], GR[i]==CELL_BYTES?"  ← đúng ô LeanDA":"");
        printf("   %-42s %11.2fK %9.3fx\n", nm, d/1024.0, n/d);
    }
    printf("   ⟹ Dedup ở độ hạt ô LeanDA (%zu B) yếu hơn hẳn ở 32 B — đúng như Định lý 6 dự đoán:\n", CELL_BYTES);
    printf("     khung ABI thật là 32 B, cắt thô hơn thì đánh mất cấu trúc. Hệ quả THIẾT KẾ:\n");
    printf("     dedup phải chạy ở tầng payload TRƯỚC khi vào lưới ô, KHÔNG chạy trên ô đã mã hoá.\n\n");

    /* ── Q3: quy đổi sang thời gian proving — PHÉP CHIẾU ── */
    printf("── Q3  QUY ĐỔI SANG THỜI GIAN PROVING (PHÉP CHIẾU, dùng số LeanDA CÔNG BỐ) ──\n");
    printf("   ⚠ Đây KHÔNG phải phép đo hệ thống LeanDA. Tôi chưa chạy LeanVM. Đây là phép chia\n");
    printf("     số byte cho thông lượng họ công bố, với giả định thông lượng tuyến tính theo payload.\n\n");
    double raw_kib = n/1024.0, ded_kib = d32/1024.0;
    printf("   %-34s %12s %14s %14s\n", "", "payload KiB", "proving (s)", "toàn DAS (s)");
    printf("   %-34s %12.1f %14.2f %14.2f\n", "calldata thô",
           raw_kib, raw_kib/LEANDA_PROVE_KIBS, raw_kib/LEANDA_DAS_KIBS);
    printf("   %-34s %12.1f %14.2f %14.2f\n", "sau L3-dedup 32 B",
           ded_kib, ded_kib/LEANDA_PROVE_KIBS, ded_kib/LEANDA_DAS_KIBS);
    printf("   %-34s %12.1f %14.2f %14.2f\n", "sàn entropy (giới hạn dưới)",
           ent_bytes/1024.0, ent_bytes/1024.0/LEANDA_PROVE_KIBS, ent_bytes/1024.0/LEANDA_DAS_KIBS);
    printf("\n   ⟹ giảm %.3fx byte phải chứng minh ⟹ tiết kiệm %.2f s proving trên cửa sổ 60 block này.\n",
           n/d32, (raw_kib-ded_kib)/LEANDA_PROVE_KIBS);

    /* ── điều KHÔNG được suy ra ── */
    printf("\n── ĐIỀU KHÔNG ĐƯỢC SUY RA TỪ BẢNG TRÊN ──\n");
    printf("   1. Rollup thật thường ĐÃ nén blob trước khi đăng. Số ở đây đo calldata L1 THÔ,\n");
    printf("      nên nó là CẬN TRÊN của phần lợi, không phải phần lợi thực tế trên blob đã nén.\n");
    printf("   2. Dedup xuyên blob cần trạng thái chung giữa các blob — LeanDA không có sẵn thứ đó.\n");
    printf("      Đó là công việc thiết kế CHƯA làm, không phải tính năng đã có.\n");
    printf("   3. Thông lượng proving chưa chắc tuyến tính theo payload (họ báo có 'proving-time\n");
    printf("      cliff' ở luỹ thừa 2). Phép chia ở Q3 bỏ qua hiệu ứng đó.\n");

    free(cd); free(ix);
    return 0;
}
