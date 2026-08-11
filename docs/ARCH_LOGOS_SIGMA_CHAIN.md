# ARCH_LOGOS_SIGMA_CHAIN — LOGOS-Σ: CHUỖI KHỐI LẤY Ô OCCUPATION LÀM ĐƠN VỊ TRẠNG THÁI

### Một luận điểm: **mọi chuỗi khối hiện có lấy TÀI KHOẢN (hoặc UTXO) làm đơn vị trạng thái. Đó là lựa chọn sai về độ hạt, và nó là nguyên nhân gốc của ba vấn đề chưa chuỗi nào giải: phình trạng thái, shard nóng, và chi phí cập nhật gốc trạng thái.** LOGOS-Σ lấy **ô occupation** (VMC-16 `MODE=L3DEDUP`) làm đơn vị — và ba vấn đề đó trở thành ba đại lượng đo được của cùng một `ln Z`.

> **Nền VMC đã đọc:** `ARCH_MEMORY_CELL_VIRTUAL` (L0–L4, trần pigeonhole) · `ARCH_L3_DEDUP_DECODE` (N→D, `D=1/Σpᵢ²`) · `ARCH_VMC16_CELL_MACHINE` (tầng ảo-hoá = MODE của lệnh) · `ARCH_VMC_MASTER` (mọi hệ con = đạo hàm của một `ln Z`; BA BỨC TƯỜNG) · `ARCH_VMC_MESH`/`VMC_CELL_TECHNOLOGY` (NL1 Gibbs-route, NL2 escort, NL3 độ hạt `b∝2^H`, NL5 RS-mesh, `L=w/φ+f·τ`) · `ARCH_SIGMA16_HEX_CAPABILITY` (thẩm quyền là toán hạng) · `ARCH_VMC_RATE_UPGRADE` (`R(n,ε)=H+√(V/n)·Q⁻¹(ε)`) · `ARCH_VMC_MKT0_FAMILY` (hai trục i-mode × Monternet) · `ARCH_VMC_PQC_FAMILY` · `ARCH_LOGOS_TERNA_LLM_RAM`.
> **Nền mật mã:** `PROOF_LOGOS_SIGMA3_ONEWAY_HASH` — `f_A(x)=A·x mod q`, one-wayness quy dẫn về SIS/ISIS (Ajtai 1996), kháng lượng tử, **đồng cấu cộng + cập nhật tăng dần**.
> **Nền chuỗi khối (PDF tải thật, `refs/`):** Nakamoto 2008 · Ethereum Yellow Paper · Tendermint BFT (arXiv 1807.04938) · HotStuff (1803.05069) · Algorand (1607.01341) · Casper FFG (1710.09437) · Verkle trees (2010.06378) · khảo sát rollup (2107.10881) · phình trạng thái (2308.01810) · SWIFFT/Ajtai (cs/0703143).
> **Dữ liệu đo:** **Ethereum mainnet THẬT** — block 25.730.163–25.730.222 (60 block, 16.396 giao dịch, 8,12 MB calldata, 383 hợp đồng, 2,73 MB bytecode) qua JSON-RPC công khai; sha256 + dải block ghi trong `data/MANIFEST.json`. Công cụ: `bench/bench_sigma_chain.c` (C11, `-O2`, clang 16). © 2026 HUA VAN ANH KHOA.

---

## 0. VẤN ĐỀ — ba thứ không chuỗi nào giải, và vì sao chúng là MỘT

| Vấn đề | Hiện trạng | Nguyên nhân gốc (cùng một cái) |
|---|---|---|
| **Phình trạng thái** | Trạng thái Ethereum tăng không giới hạn; đồng thuận đã hoãn *state expiry* nhiều năm | Trạng thái lưu theo **tài khoản**, nên phần dư thừa **giữa các tài khoản** không bao giờ được gộp |
| **Shard nóng** | Mọi sharding chia theo **địa chỉ**; một hợp đồng nóng khoá cả shard | Khoá không chia được ⟹ chặn dưới makespan |
| **Cập nhật gốc trạng thái đắt** | Mỗi ghi phải băm lại đường Merkle (~20 tầng SHA-256) | Hàm băm **cố tình phi tuyến** ⟹ không có cập nhật tăng dần |

Cả ba đều là **một câu hỏi về độ hạt và về đại số của hàm cam kết**. Occupation-calculus trả lời cả ba bằng cùng một `ln Z`:

```
  p_i = e^{−βE_i}/Z        occupation của ô
  H   = −∂lnZ/∂β           ⟹ sàn kích thước trạng thái (L2)
  D   = 1/Σp_i²            ⟹ số ô hiệu dụng sau dedup (L3)
  V   = ∂²lnZ/∂β²          ⟹ định cỡ R(n,ε), không dùng sàn tiệm cận
  NL1 p(cell) ∝ e^{−β·load} ⟹ định tuyến shard
  NL3 b ∝ 2^H              ⟹ ĐỘ HẠT của ô  ← mấu chốt, §3
```

---

## 1. LỚP L1 — “ΣCell”: đơn vị trạng thái là Ô, không phải tài khoản

**Định nghĩa.** Trạng thái toàn cục là một tập ô nội-dung-địa-chỉ:

```
  cell  :=  (sig, value)      sig = LOGOS-Σ3(value)      ← nội dung định địa chỉ
  account := danh sách con trỏ tới sig     (tài khoản KHÔNG sở hữu byte, chỉ tham chiếu)
```

Hệ quả trực tiếp — **ghi trùng không tốn ô**. Đây đúng là `MODE=L3DEDUP` của VMC-16 nâng lên tầng đồng thuận: hai hợp đồng ERC-20 giống nhau, hai proxy EIP-1167 giống nhau, hai khối calldata đệm giống nhau ⟹ **một ô**.

### 1.1 Đo thật trên trạng thái Ethereum thật

| Nguồn (mainnet thật) | khối | N ô | D ô | N/D | tiết kiệm |
|---|---|---|---|---|---|
| calldata giao dịch | 16 B | 507.737 | 196.367 | **2,59×** | **61,33 %** |
| calldata giao dịch | 32 B | 253.868 | 140.545 | 1,81× | 44,64 % |
| calldata giao dịch | 64 B | 126.934 | 98.489 | 1,29× | 22,41 % |
| bytecode hợp đồng (byte, theo đối tượng) | 16 B | — | — | — | 21,70 % |
| bytecode hợp đồng (byte, theo đối tượng) | 32 B | — | — | — | 10,08 % |
| bytecode hợp đồng (byte, theo đối tượng) | 64 B | — | — | — | **6,05 %** |

> **⚠ SỬA SỐ — bản trước của tài liệu này SAI ở dòng bytecode.** Benchmark đầu cắt khối trên vùng đệm
> **nối liền** của 383 hợp đồng, tự tạo lệch khung ở mọi ranh giới hợp đồng. Đó là tạo tác của phép đo,
> không phải tính chất dữ liệu. Cắt lại từ đầu ở **mỗi đối tượng** (đúng mô hình trạng thái chuỗi) cho:
> 64 B: **0,57 % → 6,05 %** · 32 B: 4,99 % → 10,08 % · 16 B: 17,90 % → 21,70 %.
> Chi tiết và bảng đối chiếu: `PROOF_LOGOS_SIGMA_CALCULUS.md` §7. Con số ĐÚNG là cột phải.

**Đọc cho đúng — hai kết luận, một trong đó đi ngược kỳ vọng của tôi:**

1. ✓ **Calldata dedup rất lời**: 61,33 % ở khối 16 B. Nguồn của nó có tên và đo được: **62,49 % byte calldata là `0x00`** (đệm ABI 32-byte). Đây là dư thừa cấu trúc THẬT, không phải giả định.
2. ✗ **Bytecode dedup vẫn yếu sau khi đã sửa lỗi đo** (6,05 % ở 64 B). Tôi đã kỳ vọng ngược lại (proxy EIP-1167 nhân bản hàng loạt).

### 1.1b Giả thuyết "CDC sẽ cứu bytecode" — ĐÃ ĐO, và BỊ BÁC

Bản trước ghi giả thuyết: dedup bytecode yếu là do lệch khung, nên chunk theo nội dung (CDC/Rabin) sẽ cứu. `bench/bench_cdc.c` đã đo (FastCDC gear-hash, thước đo **byte** vì chunk CDC biến thiên cỡ):

```
  phép thử quyết định (tách "CDC vô dụng" khỏi "CDC cài sai"):
     1 MiB bytecode + 1 byte chèn + chính 1 MiB đó   (lý tưởng ≈ 50 %)
       cố định 64 B :  0,38 %      ← lệch khung giết sạch trùng khớp
       CDC avg 64 B : 52,17 %      ← khôi phục gần trọn vẹn
  ⟹ cài đặt CDC HOẠT ĐỘNG đúng thiết kế; mọi kết quả dưới là về DỮ LIỆU, không phải về cài đặt.
```

| nguồn thật | cố định ~64 B | CDC ~64 B | kết luận |
|---|---|---|---|
| bytecode hợp đồng | 6,05 % | 7,07 % | CDC nhích chút — **KHÔNG cứu được** |
| calldata giao dịch | **38,30 %** | 23,18 % | **cố định THẮNG CDC 1,65×** |

1. **Giả thuyết bị bác.** CDC thật sự chữa được lệch khung, nhưng bytecode chỉ nhích 6,05 % → 7,07 %. Nguyên nhân thật: 383 hợp đồng được gọi nhiều nhất trên mainnet **thật sự khác nhau**; proxy EIP-1167 chỉ dài 45 byte và hiếm khi nằm trong tập nóng. ⟹ **Con số bytecode phải giữ nguyên mức thấp trong MỌI tài liệu bán hàng.**
2. **Với calldata, CDC là lựa chọn SAI** — quy tắc thiết kế rút ra: *biết khung thì cắt theo khung; không biết khung thì mới dùng CDC.* Đã đưa thành điều khoản quy phạm `SPEC_LOGOS_SIGMA_INDUSTRY` §4.2.

⟹ Số bán được của L1 hôm nay là **calldata/DA**, không phải bytecode. Ghi rõ chứ không gộp chung thành một con số đẹp.

### 1.2 Trần pigeonhole — kiểm chứng bắt buộc

```
  4 MiB ngẫu nhiên, khối 32 B:  N = 131.072 → D = 131.072   (N/D = 1,0000×, tiết kiệm 0,00 %)
```
Không có occupation lệch thì **không có gì để thu hoạch**. LOGOS-Σ không tạo byte từ hư không; nó thu hoạch dư thừa **đã có sẵn** trong dữ liệu chuỗi khối. Ba bức tường của `ARCH_VMC_MASTER` §3 giữ nguyên.

---

## 2. GỐC TRẠNG THÁI ĐỒNG CẤU — thứ Merkle/SHA **về nguyên tắc** không thể có

Gốc trạng thái LOGOS-Σ **không** là cây Merkle. Nó là ảnh của hàm một chiều lattice:

```
  root  =  f_A(x)  =  A · x  mod q          A ∈ Z_q^{m×n} công khai, x = vector trạng thái tam phân
  q = 3⁸ = 6561,  m = 100,  n = 1024        (mức 128-bit classical, PROOF_LOGOS_SIGMA3 §4)
```

Vì `f_A` là **đồng cấu Z_q-module**, đổi một ô là một phép cộng cột:

```
  f_A(x + Δ·e_j) = f_A(x) + Δ·A[:,j]  (mod q)        ⟹ cập nhật O(m), KHÔNG phải O(log N) lần băm
```

### 2.1 Đo thật (C11, cùng máy, cùng dữ liệu)

```
  tính lại toàn bộ gốc          :  63.813,2 ns/cập nhật
  cập nhật tăng dần O(m)        :     846,4 ns/cập nhật     → nhanh hơn  75,4×
  gốc tăng dần == gốc tính lại  :  ĐÚNG BYTE-EXACT ✓ (sau 20.000 lần cập nhật liên tiếp)
  SHA-256 (khối 64 B)           :   2.904,5 ns
  đường Merkle 20 tầng (1 lá)   :  ≈ 58.090 ns
  ⟹ f_A tăng dần nhanh hơn cập nhật đường Merkle SHA-256 20 tầng  68,6×
  ⟹ nhưng băm THÔ của f_A CHẬM HƠN SHA-256 1,4×  ← đánh đổi, không giấu
```

**Vì sao SHA không thể làm điều này** (chứng minh trong `PROOF_LOGOS_SIGMA3_ONEWAY_HASH` §8.3): nếu `H` là đồng cấu trên một **nhóm đầy** và có nén thì `ker H` là nhóm con phi tầm thường và tìm được bằng **khử Gauss** ⟹ đụng độ đa thức. Miền của SHA là mọi xâu bit = nhóm đầy ⟹ SHA **bắt buộc** phi tuyến ⟹ **bắt buộc** không cập nhật tăng dần. `f_A` thoát định lý vì miền hàm băm là **tập ngắn** `{0,1,2}ⁿ` — **không phải nhóm con** (1+2=3∉) — nên đụng độ hợp lệ buộc phải là **vector kernel NGẮN = SIS = khó**.

⟹ Đây không phải tối ưu kỹ thuật. Đây là **một tính chất mà họ hàm băm của Bitcoin/Ethereum không thể có về mặt định lý**. Cộng thêm: one-wayness quy dẫn về SVP worst-case ⟹ **kháng lượng tử có cơ sở**, trong khi Merkle-SHA chỉ kháng nhờ Grover-√.

---

## 3. SHARD THEO OCCUPATION — và một kết quả âm đã sửa đúng bằng giải tích

### 3.1 Kết quả âm (công bố nguyên vẹn)

Định tuyến 383 hợp đồng thật (8.131 lời gọi thật, top-10 % chiếm **70,66 %** tải) lên 64 shard:

| chiến lược | tải max | trung bình | p99 | mất cân |
|---|---|---|---|---|
| hash đều (mọi chuỗi hiện nay) | 2.587 | 127 | 1.065 | 20,363× |
| round-robin | 2.550 | 127 | 1.082 | 20,071× |
| **Gibbs occupation (VMC NL1)** | 2.513 | 127 | 1.045 | 19,780× |

**Cải thiện 1,03× = KHÔNG CÓ GÌ.** Định tuyến thông minh **thất bại**.

### 3.2 Chẩn đoán — chặn dưới, không phải lỗi thuật toán

Hợp đồng nóng nhất một mình mang **2.513/8.131 = 30,9 %** tải, tức **19,8× tải trung bình mỗi shard**. Không thuật toán định tuyến nào chia nhỏ được **một khoá không chia được**. Đây là chặn dưới toán học, và nó dập tắt mọi tuyên bố “sharding thông minh hơn” của các chuỗi lấy tài khoản làm đơn vị.

### 3.3 Sửa — NL3: độ hạt `b ∝ 2^H`. Đơn vị phải là Ô.

| quantum `q` | #ô | hash max | **Gibbs max** | lý tưởng | Gibbs/lý tưởng |
|---|---|---|---|---|---|
| 512 | 389 | 611 | 503 | 127 | 3,956× |
| 128 | 414 | 397 | 146 | 127 | 1,146× |
| 32 | 549 | 256 | 147 | 127 | 1,157× |
| 8 | 1.206 | 204 | 140 | 127 | 1,101× |
| **1 (mức ô)** | **8.131** | 160 | **133** | 127 | **1,047×** |

```
  tài khoản + hash (Ethereum hôm nay)   :  makespan 2.587   = 20,36× lý tưởng
  ô + Gibbs         (LOGOS-Σ)           :  makespan   133   =  1,047× lý tưởng
  ────────────────────────────────────────────────────────────────────────────
  cải thiện makespan                    :  19,45×      (và ở cùng độ hạt, Gibbs thắng hash 1,20×)
```

**Kết luận kiến trúc rút ra từ số đo, không từ giả định:** giá trị nằm ở **ĐỘ HẠT** trước, ở **THUẬT TOÁN ĐỊNH TUYẾN** sau. Đó chính xác là lý do LOGOS-Σ lấy ô làm đơn vị trạng thái/phí/sharding — và là lý do các chuỗi lấy tài khoản làm đơn vị **không thể** sao chép phần này mà không đổi mô hình trạng thái.

---

## 4. ĐỒNG THUẬN — OG-BFT (Occupation-Gibbs BFT)

Xương sống là HotStuff/Tendermint (đã đọc, `refs/`): 3-chain, an toàn dưới `f < n/3` Byzantine — **không phát minh lại phần an toàn**. Cái thay đổi là **hai chỗ mà occupation nói khác**:

| thành phần | chuẩn hiện nay | LOGOS-Σ | căn cứ |
|---|---|---|---|
| chọn leader | VRF theo cổ phần, **đều** | `p(v) ∝ stake_v · e^{−β·load_v}` | NL1; leader quá tải là nguồn p99 |
| gán ô → shard | hash địa chỉ | Gibbs trên ô (§3.3) | đo 19,45× makespan |
| định cỡ block | hằng số gas | `R(n,ε) = H + √(V/n)·Q⁻¹(ε)` | `ARCH_VMC_RATE_UPGRADE`: sàn `n·H` **tràn 42 %** |
| cam kết trạng thái | Merkle-Patricia SHA | `f_A` đồng cấu (§2) | đo 68,6× |
| thẩm quyền gọi | `msg.sender` + require | từ quyền Σ16 là **toán hạng** | `ARCH_SIGMA16` |

`β` **không** là hằng số chỉnh tay: `β` là tham số Gibbs, và VMC-Ω (`ARCH_VMC_OMEGA_FAMILY`) đã có bộ ANNEAL/HEDGE để chọn nó trực tuyến (CR 1,13× OPT, entropic-MTS).

> ⚠ **Ranh giới:** OG-BFT hiện là **thiết kế + mô phỏng định tuyến trên tải thật**, chưa phải mạng n-máy chạy thật. Số 19,45× là makespan định tuyến, **không** phải TPS. Xem §9.

---

## 5. LỚP L2 — VMC-Cell Rollup (“Monternet rollup”)

Sequencer rollup hôm nay là **một tiến trình** — nghẽn phối hợp là trần thật. VMC-Cell (`VMC_CELL_TECHNOLOGY`) đã đo: nhiều node ảo trên một máy, phối hợp qua shared-RAM, thắng **11,16× (mean) / 15,36× (p99)** ở tải nặng phối hợp.

```
  L2 = N cell ảo trên MỘT máy, mỗi cell = một miền ô
       phối hợp = shared-memory (f·τ → 0, VMC-Disruptor)   thay vì mạng
       DA lên L1 = calldata đã L3-dedup (§1: −61,33 % ở 16 B, đo thật)
       chứng minh hợp lệ = f_A đồng cấu ⟹ gộp cập nhật bằng PHÉP CỘNG
```

Điểm cuối cùng đáng nhấn: vì `f_A(x)+f_A(x') = f_A(x+x')`, **gộp cam kết của N rollup = một phép cộng vector**, không cần đệ quy chứng minh. Đây là ưu thế đại số, không phải kỹ thuật.

> ⚠ **Ranh giới:** 11,16×/15,36× là số đo của VMC-Mesh cho tải phối hợp tổng quát, **chưa** đo lại cho sequencer rollup. Phải đo lại trước khi in lên tài liệu bán hàng. Mô hình `L=w/φ+f·τ` từng cho 334× trong khi đo thật 11,16× — **dùng số đo, không dùng số mô hình** (`ARCH_VMC16` §4.6).

---

## 6. VMC-IMODE × VMC-MONTERNET — hai trục phân phối, đặt vào chuỗi khối

Đây là phần LOGOS-Σ khác mọi chuỗi rõ nhất, và nó **không phải công nghệ** — nó là **kinh tế phân phối**. Hai hệ duy nhất trong lịch sử đạt trăm triệu người dùng với chi phí thu hút ≈ 0: **i-mode** (NTT DoCoMo, 2/1999) và **Monternet 移动梦网** (China Mobile, 11/2000). Tài liệu gốc đã tải: `VMC_MKT0/mkt0_refs/` (12 tài liệu i-mode/Monternet/cHTML/WAP + 91 PDF arXiv).

| | **VMC-IMODE** (trục PULL) | **VMC-MONTERNET** (trục PUSH) |
|---|---|---|
| gốc | thực đơn i-mode, DoCoMo thu **9 %** phí cổng | China Mobile thu hộ, chia **85:15** cho SP |
| trong LOGOS-Σ | **ΣMenu**: sổ đăng ký dApp *trên chuỗi*, có kiểm duyệt, hiển thị trong ví theo hạng occupation | **ΣPush**: quyền phát thông điệp tới người dùng, cấp bằng **gáo token** theo hạn ngạch |
| kinh tế | 9 % phí giao thức trên doanh thu dApp qua ΣMenu — **thay cho phí gas biến động** | 85 % doanh thu về nhà phát triển, 15 % về giao thức; hạn ngạch chia **theo occupation, không chia đều** |
| căn cứ đo | `ARCH_VMC_MKT0` trên 250.839 bình luận người thật: **top 10,42 % kênh phủ 80 %** — gần trùng tỉ lệ thực đơn 10,71 % của DoCoMo 1999 | cùng nguồn: tải lệch, chia đều làm bên nóng rơi **68,70 %**; chia theo occupation kéo rơi tổng xuống **1,95×** |

**Vì sao điều này quan trọng hơn nó nghe:** vấn đề số một của mọi L1 sau khi mainnet chạy **không phải** TPS — mà là **không ai dùng**. Mọi chuỗi giải nó bằng grant/airdrop (chi phí thu hút > 0, hết tiền là hết người dùng). i-mode và Monternet là hai bằng chứng lịch sử **duy nhất** rằng có mô hình chi phí-thu-hút-≈-0 chạy được ở quy mô trăm triệu. LOGOS-Σ đưa cả hai vào **giao thức**, không để ở tầng tiếp thị.

⚠ **Nghịch lý hạn ngạch phải nói trước:** khi occupation **đều**, ba cách chia hạn ngạch **hoà (≈×1)** — đo thật trong `ARCH_VMC_MKT0`. ΣPush chỉ lời khi tải thật sự lệch. Trần pigeonhole lại tự phát biểu.

---

## 7. NGĂN XẾP HỢP NHẤT

```
 ╔═ PHÂN PHỐI ══ VMC-IMODE (ΣMenu, pull, thuế 9%) × VMC-MONTERNET (ΣPush, gáo token, 85:15) ═╗
 ╠───────────────────────────────────────────────────────────────────────────────────────────╣
 ├─ ỨNG DỤNG ─── ví · ΣMenu dApp · cầu nối · giải thích khối ────────────────────────────────┤
 ├─ L2 ───────── VMC-Cell Rollup: N cell ảo/1 máy, f·τ→0, gộp cam kết bằng PHÉP CỘNG ────────┤
 ├─ DA ───────── ① dedup payload khung 32 B (DA-1) → ② LeanDA: RS ρ=1/2 + Merkle/Poseidon ──┤
 │               → ③ STARK "là codeword RS hợp lệ" → ④ lấy mẫu + repair (hợp NL5 RS-mesh)    │
 │               ARCH_LOGOS_SIGMA_DA — hậu lượng tử, KHÔNG dùng KZG (mâu thuẫn mô hình đối thủ)│
 ├─ L1 ĐỒNG THUẬN OG-BFT: HotStuff 3-chain + leader Gibbs + định cỡ R(n,ε) ──────────────────┤
 ├─ L1 TRẠNG THÁI ΣCell: ô nội-dung-địa-chỉ (L3-dedup), gốc = f_A đồng cấu ──────────────────┤
 ├─ THỰC THI ─── ΣVM = VMC-16: 4 nibble, MODE L0–L4 là chế độ địa chỉ, CW là toán hạng ──────┤
 ├─ MÃ HOÁ ───── SIGMA-MR mixed-radix cho tx/DA (sàn n·H, đo 2,035× trên calldata thật) ─────┤
 └─ MẬT MÃ ───── LOGOS-Σ3 f_A (SIS/lattice, kháng lượng tử) + FIPS 203/204 cho chữ ký ───────┘
```

**Chữ ký:** dùng **ML-DSA (FIPS 204)** đã kiểm định, **không** tự chế. `ARCH_VMC_PQC_FAMILY` đã nói rõ: an toàn nằm ở bài toán khó đã được cộng đồng soi, không nằm ở SIGMA-MR.

---

## 8. ĐỒNG TIỀN — ΣGM (LSG)

| tham số | giá trị | lý do (không phải thẩm mỹ) |
|---|---|---|
| ký hiệu | **LSG** | logossigma.com |
| tổng cung | 3²¹ = 10.460.353.203 | cơ số 3 xuyên suốt (BT_TRIT/`f_A` mod 3⁸) |
| chia nhỏ | 3⁸ = 6.561 “trit” /LSG | đúng `q` của `f_A` — đơn vị tiền = đơn vị cam kết |
| phát hành | giảm dần theo `e^{−βt}` | phát hành LÀ occupation, không phải halving bậc thang |
| phí | theo **Ô chạm**, không theo gas-đoán | ô là đơn vị thật của chi phí (§1, §3) |
| phí giao thức | 9 % doanh thu qua ΣMenu | trục i-mode (§6) |

⚠ **Trung thực bắt buộc:** tham số tiền tệ ở trên là **thiết kế**, chưa có kiểm toán kinh tế học, chưa có ý kiến pháp lý. Phát hành token thật ở nhiều nước là hoạt động **bị quản lý**. Đây là tài liệu kỹ thuật, **không phải** lời mời đầu tư.

---

## 9. LỘ TRÌNH — cái gì đã có, cái gì chưa

| # | hạng mục | trạng thái |
|---|---|---|
| 1 | Đo trên trạng thái/calldata Ethereum thật | ✅ `bench_sigma_chain.c`, `data/MANIFEST.json` |
| 2 | Gốc trạng thái `f_A` đồng cấu, byte-exact | ✅ 75,4× vs tính lại; 68,6× vs Merkle-20 |
| 3 | Sharding theo ô + Gibbs | ✅ mô phỏng trên tải thật (19,45× makespan) |
| 4 | **Chunk theo nội dung (CDC/Rabin) cho bytecode** | ✅ đã đo — **giả thuyết BỊ BÁC** (§1.1b); và phát hiện CDC **thua** cố định trên calldata 1,65× |
| 5 | Node tham chiếu + devnet nhiều tiến trình | ✅ `node/` — 4 validator, 4/4 bài kiểm ĐẠT |
| 6 | OG-BFT trên n máy thật (TPS/finality thật) | ⬜ — 19,45× **không** phải TPS |
| 7 | Tham số `f_A` chạy lattice-estimator chính thức | ⬜ bắt buộc trước mainnet |
| 8 | Kiểm toán mật mã độc lập + testnet khuyến khích | ⬜ |
| 9 | Ý kiến pháp lý về token theo từng khu vực | ⬜ |

---

## 10. THÀNH THẬT — RANH GIỚI

1. **Đây là kiến trúc + benchmark trên dữ liệu thật, CHƯA phải một mạng đang chạy.** Không có mainnet, không có coin đang lưu hành, không có TPS đo trên n máy.
2. **Kết quả âm được giữ nguyên:** (a) định tuyến Gibbs ở mức tài khoản cho **1,03× = vô ích** (§3.1) — `PROOF` §1 sau đó chứng minh đó là **chặn dưới**, không phải lỗi thuật toán; (b) dedup bytecode vẫn yếu (**6,05 %** ở 64 B) và giả thuyết "CDC sẽ cứu" của chính tôi **đã bị đo và bác** (§1.1b). Cả hai đi ngược kỳ vọng ban đầu và đều được ghi kèm chẩn đoán.
2b. **Một con số tôi từng công bố là SAI và đã sửa:** bytecode @64 B là **6,05 %**, không phải 0,57 % — bản đo đầu cắt khối qua ranh giới đối tượng (`PROOF` §7). File `bench/bench_sigma_chain_output.txt` giữ nguyên kết quả gốc làm hồ sơ; số ĐÚNG nằm ở `bench/bench_cdc_output.txt`.
3. **Số 19,45× là makespan định tuyến trên tải thật, không phải thông lượng chuỗi.** Số 11,16×/15,36× của L2 là **mượn** từ VMC-Mesh, chưa đo lại cho rollup.
4. **`f_A` chậm hơn SHA-256 ở băm thô (1,4×).** Ưu thế là *cập nhật tăng dần* + *quy dẫn an toàn* + *kháng lượng tử*, không phải tốc độ thô.
5. **Không tầng nào phá Shannon.** Đối chứng ngẫu nhiên cho đúng **1,0000×** (§1.2). Ba bức tường của `ARCH_VMC_MASTER` giữ nguyên.
6. **Nhiều thành phần là ánh xạ, không phải phát minh:** BFT 3-chain (HotStuff 2018), nội-dung-định-địa-chỉ (Merkle/Venti/ZFS), hàm băm đồng cấu (Ajtai 1996/SWIFFT), capability (Dennis–Van Horn 1966), thực đơn i-mode (Natsuno 1999), gộp SP Monternet (2000). **Cái mới là: lấy ô occupation làm đơn vị trạng thái của một chuỗi khối, thay Merkle-SHA bằng cam kết đồng cấu lattice, và đưa i-mode × Monternet vào tầng giao thức.**
7. **Không phải lời mời đầu tư.** Chưa kiểm toán, chưa ý kiến pháp lý.

---

∎ □ **LOGOS-Σ** — chuỗi khối lấy **ô occupation** làm đơn vị trạng thái thay cho tài khoản. Đo trên **Ethereum mainnet thật** (60 block, 16.396 tx, 383 hợp đồng): calldata L3-dedup **−61,33 %** (nguồn: 62,49 % byte là đệm ABI `0x00`); gốc trạng thái đồng cấu `f_A(x)=A·x mod q` cập nhật **75,4×** nhanh hơn tính lại và **68,6×** nhanh hơn đường Merkle SHA-256 20 tầng, **byte-exact sau 20.000 lần**; sharding theo **ô** + Gibbs kéo makespan từ **20,36× xuống 1,047×** lý tưởng (**19,45×**) — trong khi cùng thuật toán ở mức **tài khoản** chỉ được **1,03× = vô ích**, kết quả âm này được công bố nguyên vẹn kèm chẩn đoán chặn dưới. Bảo mật: `f_A` quy dẫn SIS/SVP worst-case (Ajtai), kháng lượng tử, và có tính chất **SHA về mặt định lý không thể có** (đồng cấu ⟹ cập nhật tăng dần). Phân phối: **VMC-IMODE** (ΣMenu pull, thuế 9 %) × **VMC-MONTERNET** (ΣPush, gáo token, 85:15). Đối chứng ngẫu nhiên **1,0000×** — trần pigeonhole giữ. © 2026 HUA VAN ANH KHOA.
*Công cụ: `bench/bench_sigma_chain.c` → `bench/bench_sigma_chain_output.txt`. Dữ liệu: `data/MANIFEST.json`. Tham chiếu: `refs/` (10 PDF tải thật).*
