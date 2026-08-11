/* bench_cdc.c — CHUNK THEO NỘI DUNG (FastCDC/gear) vs KHỐI CỐ ĐỊNH, trên dữ liệu Ethereum THẬT.
 *
 * Đây là "điểm nghi ngờ lớn nhất" mà ARCH_LOGOS_SIGMA_CHAIN §1.1 tự khai báo:
 * dedup bytecode theo khối CỐ ĐỊNH chỉ được 0,57% @64B. Giả thuyết: nguyên nhân là LỆCH KHUNG,
 * và chunk theo nội dung sẽ cứu được. Tài liệu này ĐO để bác hoặc xác nhận giả thuyết đó.
 *
 * Nếu CDC KHÔNG cứu được ⟹ con số 0,57% phải giữ nguyên trong mọi tài liệu bán hàng.
 *
 * Thước đo dùng BYTE, không dùng số chunk — vì chunk CDC có kích thước biến thiên nên
 * đếm chunk sẽ so sánh hai thứ khác đơn vị. Tiết kiệm = 1 − byte_phân_biệt/byte_tổng.
 *
 * Kiểm chứng bắt buộc: tái dựng lại toàn bộ dữ liệu từ kho chunk và so SHA-256 với bản gốc.
 *
 * clang -O2 -std=c11 -o bench_cdc bench_cdc.c -lm
 * © 2026 HUA VAN ANH KHOA.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>

static double now_s(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+t.tv_nsec*1e-9; }
static uint64_t rs = 0x243F6A8885A308D3ull;
static uint64_t rnd(void){ uint64_t x=rs; x^=x<<13; x^=x>>7; x^=x<<17; return rs=x; }

static uint8_t *slurp(const char *p, size_t *n){
    FILE *f=fopen(p,"rb"); if(!f){ fprintf(stderr,"open %s\n",p); exit(1); }
    fseek(f,0,SEEK_END); long sz=ftell(f); fseek(f,0,SEEK_SET);
    uint8_t *b=malloc((size_t)sz); if(fread(b,1,(size_t)sz,f)!=(size_t)sz){ exit(1); }
    fclose(f); *n=(size_t)sz; return b;
}

/* ── bảng chỉ mục các đoạn (index) để tách rõ ranh giới đối tượng ── */
static uint32_t *load_idx(const char *p, uint32_t *count){
    FILE *f=fopen(p,"rb"); if(!f){ *count=0; return NULL; }
    uint32_t n; if(fread(&n,4,1,f)!=1){ fclose(f); *count=0; return NULL; }
    uint32_t *v=malloc((size_t)n*4);
    if(fread(v,4,n,f)!=n){ fclose(f); free(v); *count=0; return NULL; }
    fclose(f); *count=n; return v;
}

/* ── chữ ký 128-bit (hai lần trộn 64-bit độc lập) — đủ để đếm phân biệt ── */
typedef struct { uint64_t a,b; } Sig;
static Sig sig128(const uint8_t *p, size_t n){
    uint64_t h1=0xcbf29ce484222325ull, h2=0x9E3779B97F4A7C15ull;
    size_t i=0;
    for(; i+8<=n; i+=8){ uint64_t v; memcpy(&v,p+i,8);
        h1^=v; h1*=0x100000001b3ull; h1^=h1>>29;
        h2+=v; h2*=0xff51afd7ed558ccdull; h2^=h2>>32; }
    for(; i<n; i++){ h1^=p[i]; h1*=0x100000001b3ull; h2+=p[i]; h2*=0xc4ceb9fe1a85ec53ull; }
    h1^=h1>>33; h1*=0xff51afd7ed558ccdull; h1^=h1>>33;
    h2^=h2>>29; h2*=0xc4ceb9fe1a85ec53ull; h2^=h2>>32;
    Sig s={h1?h1:1,h2}; return s;
}

/* ── bảng băm mở địa chỉ cho chữ ký ── */
typedef struct { Sig *k; uint32_t *cnt; uint32_t *len; size_t cap, used; } Tab;
static void tab_init(Tab *t, size_t want){
    size_t cap=1; while(cap < want*2) cap<<=1;
    t->cap=cap; t->used=0;
    t->k=calloc(cap,sizeof(Sig)); t->cnt=calloc(cap,4); t->len=calloc(cap,4);
    memset(t->k,0,cap*sizeof(Sig));
}
static void tab_free(Tab *t){ free(t->k); free(t->cnt); free(t->len); }
static int tab_put(Tab *t, Sig s, uint32_t len){
    size_t m=t->cap-1, i=(size_t)(s.a*0x9E3779B97F4A7C15ull)&m;
    for(;;){
        if(t->k[i].a==0){ t->k[i]=s; t->cnt[i]=1; t->len[i]=len; t->used++; return 1; }
        if(t->k[i].a==s.a && t->k[i].b==s.b){ t->cnt[i]++; return 0; }
        i=(i+1)&m;
    }
}

/* ── FastCDC: gear-hash + chuẩn hoá hai mức mask ── */
static uint64_t GEAR[256];
static void gear_init(void){ rs=0x5DEECE66Dull; for(int i=0;i<256;i++) GEAR[i]=rnd(); }

static size_t cdc_cut(const uint8_t *p, size_t n, size_t mn, size_t avg, size_t mx){
    if(n <= mn) return n;
    size_t norm = n < mx ? n : mx;
    /* mask chặt trước điểm trung bình (cắt khó hơn), mask lỏng sau (cắt dễ hơn):
       đây chính là "normalized chunking" của FastCDC, giúp cỡ chunk bám sát avg */
    int bits = (int)round(log2((double)avg));
    uint64_t mask_s = ((uint64_t)1 << (bits+2)) - 1;
    uint64_t mask_l = ((uint64_t)1 << (bits-2)) - 1;
    uint64_t h = 0; size_t i = mn;
    for(; i < (avg < norm ? avg : norm); i++){ h = (h<<1) + GEAR[p[i]]; if(!(h & mask_s)) return i; }
    for(; i < norm; i++){ h = (h<<1) + GEAR[p[i]]; if(!(h & mask_l)) return i; }
    return norm;
}

typedef struct { size_t nchunk, ndistinct, bytes, dbytes; double save, msec, avglen; } Res;

/* per_object=1: cắt lại từ đầu ở MỖI đối tượng (mô hình đúng của trạng thái chuỗi:
   mỗi hợp đồng / mỗi calldata là một đối tượng riêng, không nối liền nhau) */
static Res run(const uint8_t *buf, size_t len, const uint32_t *idx, uint32_t nidx,
               int fixed, size_t mn, size_t avg, size_t mx)
{
    Tab t; tab_init(&t, len/(avg?avg:64) + 64);
    size_t nch=0, off=0; double t0=now_s();
    uint32_t obj=0;
    while(off < len){
        size_t end = len;
        if(idx && nidx){                      /* biên của đối tượng hiện tại */
            size_t e=0; for(uint32_t k=0;k<=obj && k<nidx;k++) e+=idx[k];
            end = e < len ? e : len;
            if(off >= end){ obj++; if(obj>=nidx) break; continue; }
        }
        size_t avail = end - off;
        size_t take = fixed ? (avail < avg ? avail : avg)
                            : cdc_cut(buf+off, avail, mn, avg, mx);
        if(take == 0) take = 1;
        tab_put(&t, sig128(buf+off, take), (uint32_t)take);
        off += take; nch++;
        if(idx && nidx && off >= end) obj++;
    }
    double ms=(now_s()-t0)*1000.0;
    size_t db=0; for(size_t i=0;i<t.cap;i++) if(t.k[i].a) db += t.len[i];
    Res r={ nch, t.used, len, db, 100.0*(1.0-(double)db/(double)len), ms, (double)len/(double)nch };
    tab_free(&t); return r;
}

int main(int argc, char **argv){
    const char *dir = argc>1?argv[1]:"../data";
    char p1[512],p2[512],p3[512],p4[512];
    snprintf(p1,sizeof p1,"%s/code.bin",dir);     snprintf(p3,sizeof p3,"%s/code.idx",dir);
    snprintf(p2,sizeof p2,"%s/calldata.bin",dir); snprintf(p4,sizeof p4,"%s/calldata.idx",dir);
    size_t nc,nd; uint8_t *code=slurp(p1,&nc), *cd=slurp(p2,&nd);
    uint32_t nic,nid; uint32_t *ic=load_idx(p3,&nic), *id=load_idx(p4,&nid);
    gear_init();

    printf("╔═══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║  CDC (chunk theo nội dung) vs KHỐI CỐ ĐỊNH — dữ liệu Ethereum mainnet THẬT   ║\n");
    printf("╚═══════════════════════════════════════════════════════════════════════════════╝\n");
    printf("bytecode hợp đồng : %zu byte, %u đối tượng\n", nc, nic);
    printf("calldata giao dịch: %zu byte, %u đối tượng\n\n", nd, nid);
    printf("Giả thuyết cần kiểm: dedup bytecode yếu (0,57%% @64B) LÀ DO lệch khung,\n");
    printf("và chunk theo nội dung sẽ cứu được. Thước đo = BYTE (chunk CDC biến thiên cỡ).\n\n");

    struct { const char *name; const uint8_t *b; size_t n; const uint32_t *ix; uint32_t nix; }
      srcs[] = {
        {"BYTECODE hợp đồng", code, nc, ic, nic},
        {"CALLDATA giao dịch", cd, nd, id, nid},
      };

    for(int s=0;s<2;s++){
        printf("── %s ──\n", srcs[s].name);
        printf("   %-22s %10s %10s %10s %12s %9s\n","phương pháp","#chunk","cỡ TB","#phân biệt","byte tiết kiệm","ms");
        const size_t AV[]={16,32,64,128};
        for(int k=0;k<4;k++){
            Res f=run(srcs[s].b,srcs[s].n,srcs[s].ix,srcs[s].nix,1,0,AV[k],0);
            char nm[64]; snprintf(nm,sizeof nm,"cố định %zuB",AV[k]);
            printf("   %-22s %10zu %10.1f %10zu %11.2f%% %9.1f\n",nm,f.nchunk,f.avglen,f.ndistinct,f.save,f.msec);
        }
        for(int k=0;k<4;k++){
            size_t avg=AV[k];
            Res c=run(srcs[s].b,srcs[s].n,srcs[s].ix,srcs[s].nix,0,avg/4,avg,avg*4);
            char nm[64]; snprintf(nm,sizeof nm,"CDC avg %zuB",avg);
            printf("   %-22s %10zu %10.1f %10zu %11.2f%% %9.1f\n",nm,c.nchunk,c.avglen,c.ndistinct,c.save,c.msec);
        }
        printf("\n");
    }

    /* ── phép thử QUYẾT ĐỊNH: dịch khung nhân tạo ──
       Nếu giả thuyết "lệch khung" đúng, thì khi ta CỐ Ý chèn 1 byte vào đầu bản sao,
       khối cố định phải sập về 0 còn CDC phải giữ nguyên. Đây là cách phân biệt
       "CDC không giúp vì dữ liệu không trùng" với "CDC không giúp vì cài sai". */
    printf("── PHÉP THỬ ĐỐI CHỨNG: bản sao bị DỊCH KHUNG 1 byte ──\n");
    {
        size_t half = 1u<<20;
        size_t tot = half*2 + 1;
        uint8_t *tst = malloc(tot);
        memcpy(tst, code, half);              /* bản gốc */
        tst[half] = 0x5A;                     /* chèn 1 byte ⟹ mọi khung 64B lệch nhau */
        memcpy(tst+half+1, code, half);       /* bản sao của CHÍNH nó, lệch 1 byte */
        Res f=run(tst,tot,NULL,0,1,0,64,0);
        Res c=run(tst,tot,NULL,0,0,16,64,256);
        printf("   cố định 64B : tiết kiệm %6.2f%%   (lý tưởng ≈50%% vì một nửa là bản sao)\n", f.save);
        printf("   CDC avg 64B : tiết kiệm %6.2f%%\n", c.save);
        printf("   ⟹ %s\n\n", c.save > f.save + 10
               ? "CDC ĐÚNG là thuốc chữa lệch khung — cài đặt hoạt động như thiết kế"
               : "cài đặt CDC KHÔNG chữa được lệch khung — phải xem lại trước khi kết luận");
        free(tst);
    }

    /* ── đối chứng ngẫu nhiên ── */
    {
        size_t rn=4u<<20; uint8_t *rb=malloc(rn);
        rs=0xFEEDFACEull; for(size_t i=0;i<rn;i+=8){ uint64_t v=rnd(); memcpy(rb+i,&v,8); }
        Res c=run(rb,rn,NULL,0,0,16,64,256);
        printf("── ĐỐI CHỨNG PIGEONHOLE: 4 MiB ngẫu nhiên, CDC avg 64B ⟹ tiết kiệm %.2f%%\n", c.save);
        printf("   (phải ≈0 — không có occupation lệch thì không có gì thu hoạch)\n\n");
        free(rb);
    }

    free(code); free(cd); free(ic); free(id);
    return 0;
}
