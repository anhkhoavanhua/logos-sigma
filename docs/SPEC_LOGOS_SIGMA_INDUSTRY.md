# SPEC_LOGOS_SIGMA_INDUSTRY — LOGOS-Σ PROTOCOL SPECIFICATION v0.1 (DRAFT)

### Đặc tả chuẩn công nghiệp cho chuỗi khối LOGOS-Σ. Tài liệu này là **quy phạm** (normative): nó nói cái gì một cài đặt **PHẢI** làm để được gọi là tương thích, và kèm bộ kiểm tra tuân thủ chạy được.

> **Trạng thái tài liệu:** DRAFT v0.1. **Chưa** ổn định, **chưa** kiểm toán, **chưa** dùng cho production.
> Mọi tham số mật mã ở §6 là **tạm thời** cho tới khi qua lattice-estimator chính thức và kiểm toán độc lập.
>
> **Từ khoá quy phạm** theo RFC 2119: **PHẢI** (MUST), **KHÔNG ĐƯỢC** (MUST NOT), **NÊN** (SHOULD),
> **CÓ THỂ** (MAY).
>
> **Chứng minh nền:** `PROOF_LOGOS_SIGMA_CALCULUS.md` (6 định lý) · `PROOF_LOGOS_SIGMA3_ONEWAY_HASH.md`.
> **Kiến trúc:** `ARCH_LOGOS_SIGMA_CHAIN.md`. **Số đo:** `bench/*_output.txt`, `data/MANIFEST.json`.
> © 2026 HUA VAN ANH KHOA.

---

## 1. PHẠM VI VÀ MÔ HÌNH

### 1.1 Phạm vi
Đặc tả này định nghĩa: mô hình trạng thái theo **ô**, cam kết trạng thái đồng cấu, định dạng giao dịch
và khối, quy tắc phí, thuật toán gán ô–shard, và giao thức đồng thuận OG-BFT.

Đặc tả này **không** định nghĩa: cơ chế đồng thuận của L2, cầu nối liên chuỗi, hay chính sách tiền tệ
(xem `ARCH_LOGOS_SIGMA_CHAIN` §8 — thiết kế, chưa quy phạm).

### 1.2 Mô hình đối thủ
Đồng thuận PHẢI an toàn với tối đa `f` validator Byzantine trong `n` validator, `n ≥ 3f+1`.
Mạng giả định **partially synchronous** (Dwork–Lynch–Stockmeyer): sau thời điểm GST không xác định,
thông điệp tới trong `Δ` biết trước. An toàn PHẢI giữ ngay cả trước GST; tính sống chỉ đảm bảo sau GST.

### 1.3 Định nghĩa

| Thuật ngữ | Định nghĩa quy phạm |
|---|---|
| **ô** (cell) | cặp `(sig, value)` với `sig = CellSig(value)`; đơn vị nhỏ nhất của trạng thái, phí và sharding |
| **CellSig** | hàm chữ ký nội dung, §4.1 |
| **gốc trạng thái** | `root = f_A(x) ∈ Z_q^m`, §5 |
| **occupation** của một shard | tổng tải các ô được gán cho shard đó trong cửa sổ hiện tại |
| **quantum** `q_cell` | giới hạn trên của tải một ô, tham số §7.2 |

---

## 2. HẰNG SỐ GIAO THỨC

| Ký hiệu | Giá trị | Ghi chú |
|---|---|---|
| `CELL_SIZE` | 32 byte | PHẢI là bội của khung ABI; xem §4.2 và Đ6 của PROOF |
| `Q` | 6561 (= 3⁸) | modulus của cam kết |
| `M` | 100 | số hàng của `A`; mức 128-bit tạm tính, §6.3 |
| `N_TRIT` | 1024 | số cột của `A` |
| `SHARDS` | 64 | mặc định; CÓ THỂ cấu hình theo mạng |
| `BETA_ROUTE` | `8/(W/V + 1)` | tham số Gibbs, §7.3 |
| `MAX_BLOCK_CELLS` | theo `R(n,ε)`, §8.4 | KHÔNG ĐƯỢC dùng hằng số cứng |

---

## 3. MÔ HÌNH TRẠNG THÁI

### 3.1 Quy tắc cơ bản
1. Trạng thái toàn cục **PHẢI** là một ánh xạ `sig → (value, refcount)`.
2. Tài khoản **KHÔNG ĐƯỢC** sở hữu byte trực tiếp. Tài khoản **PHẢI** chỉ giữ: số dư, nonce, và một
   tập con trỏ `sig`.
3. Ghi một giá trị đã tồn tại **PHẢI** tăng `refcount` và **KHÔNG ĐƯỢC** cấp phát ô mới.
4. Gốc trạng thái **KHÔNG ĐƯỢC** thay đổi khi ghi trùng. (Hệ quả: ghi trùng là *idempotent* với cam kết.)

> **Cơ sở:** Định lý 5 của PROOF (`D = 1/Σp²`). Đo trên calldata mainnet thật: 61,33 % ô tiết kiệm ở
> khối 16 B, **44,64 %** ở khối 32 B — là kích thước mà đặc tả này chọn, vì nó thẳng hàng với khung ABI.

### 3.2 Thu hồi ô
Ô có `refcount = 0` **NÊN** được thu hồi. Cài đặt **PHẢI** trừ đóng góp của ô đó khỏi gốc trạng thái
bằng `fAUpdate` với `delta` âm (§5.3), **KHÔNG ĐƯỢC** tính lại toàn bộ gốc.

---

## 4. CHỮ KÝ Ô VÀ CẮT KHUNG

### 4.1 CellSig
`CellSig(v) = SHA-256(v)[0..15]` (128 bit đầu).
Cài đặt **CÓ THỂ** thay bằng `f_A` rút gọn khi cần đồng nhất mật mã; khi đó **PHẢI** ghi rõ trong
genesis, vì nó đổi mọi `sig` và do đó đổi cả trạng thái.

### 4.2 Quy tắc cắt khung — quy phạm, và có cơ sở đo

1. Dữ liệu giao dịch **PHẢI** được cắt thành ô **cố định `CELL_SIZE = 32` byte**, cắt **lại từ đầu ở
   mỗi đối tượng** (mỗi trường calldata, mỗi mã hợp đồng).
2. Cài đặt **KHÔNG ĐƯỢC** cắt liền mạch qua ranh giới đối tượng.
3. Cài đặt **KHÔNG ĐƯỢC** dùng chunk theo nội dung (CDC/Rabin) cho calldata.

> **Cơ sở — Định lý 6 và §7 của PROOF.** Ba quy tắc trên đều đến từ số đo, không từ sở thích:
> - Quy tắc 2: cắt liền mạch tự tạo lệch khung. Đo: bytecode @64 B cho **0,57 %** khi cắt liền mạch,
>   **6,05 %** khi cắt theo đối tượng. Chính benchmark đầu của dự án này mắc lỗi đó.
> - Quy tắc 3: calldata có khung ABI 32 byte **thật**. Cắt cố định thẳng hàng khung đạt **38,30 %**,
>   trong khi CDC cùng cỡ chỉ **23,18 %** — CDC **thua 1,65×** vì nó cố ý phá sự thẳng hàng có sẵn.
> - CDC **CÓ THỂ** dùng cho dữ liệu **không có khung biết trước** (ví dụ blob DA tuỳ ý). Phép thử
>   dịch-khung xác nhận CDC hoạt động đúng ở đó: `0,38 % → 52,17 %`.

---

## 5. CAM KẾT TRẠNG THÁI

### 5.1 Ma trận công khai
`A ∈ Z_Q^{M×N_TRIT}` **PHẢI** sinh tất định từ hằng số genesis bằng SHAKE-256, dùng phép loại bỏ lệch
modulo (rejection sampling). Mọi node **PHẢI** dựng ra `A` byte-identical. `A` **KHÔNG ĐƯỢC** có
"cửa sau": không tham số nào được chọn thủ công.

### 5.2 Ánh xạ ô → toạ độ trit
Mỗi `sig` **PHẢI** ánh xạ tất định tới 32 cặp `(vị trí ∈ [0,N_TRIT), trit ∈ {0,1,2})` dẫn xuất từ
`SHA-256(sig)`. Ánh xạ **PHẢI** giống hệt nhau ở mọi cài đặt.

### 5.3 Cập nhật
```
  thêm ô:   root ← root + Σ_k trit_k · A[:, pos_k]   (mod Q)
  bỏ ô:     root ← root − Σ_k trit_k · A[:, pos_k]   (mod Q)
```
Cài đặt **PHẢI** dùng cập nhật tăng dần. Cài đặt **PHẢI** cung cấp một lệnh gọi kiểm chứng
(tính lại toàn bộ và so sánh) cho mục đích kiểm toán, và kết quả **PHẢI** byte-identical.

> **Cơ sở — Định lý 4.** `Θ(M)` độc lập với `N_TRIT`. Đo: 846,4 ns so với 63.813,2 ns khi tính lại
> (**75,4×**), và so với đường Merkle SHA-256 20 tầng (**68,6×**). Kiểm chứng byte-exact qua 20.000
> lần cập nhật liên tiếp.

### 5.4 Điều KHÔNG được suy ra
Cam kết này **KHÔNG** cung cấp bằng chứng thành viên ngắn gọn như Merkle. Ứng dụng cần chứng minh
"ô X có trong trạng thái" **PHẢI** dùng cơ chế riêng (cây phụ trợ hoặc vector commitment). Đặc tả này
**KHÔNG** tuyên bố `f_A` thay thế Merkle ở chức năng đó.

> Tầng DA của LOGOS-Σ lấp lỗ hổng này bằng một sơ đồ **hash-based có mở vị trí** (LeanDA) —
> xem §5.5 và `ARCH_LOGOS_SIGMA_DA.md`.

### 5.5 Tầng sẵn-sàng-dữ-liệu (DA) — quy phạm

1. Sơ đồ DA **PHẢI** kháng lượng tử. Cài đặt **KHÔNG ĐƯỢC** dùng cam kết đa thức kiểu KZG.

   *Lý do:* gốc trạng thái ở §5 dựa trên giả thiết lattice kháng lượng tử. Ghép nó với một tầng DA
   dễ vỡ trước máy lượng tử làm **mâu thuẫn mô hình đối thủ** — kẻ tấn công chỉ cần đi cửa yếu hơn.

2. Cài đặt tham chiếu **NÊN** dùng sơ đồ kiểu **LeanDA**: Reed-Solomon `ρ=1/2`, cam kết Merkle theo
   lưới ô với băm Poseidon, và một chứng minh ngắn gọn rằng vật đã cam kết là **codeword RS hợp lệ**.
   Sơ đồ **NÊN** có tính **repairability** (symbol khôi phục kiểm được lại với cam kết).

3. **DA-1 — thứ tự tầng.** Dedup **PHẢI** chạy ở tầng **payload**, theo khung tự nhiên của dữ liệu
   (32 byte với calldata ABI), **TRƯỚC** khi vào lưới ô và mã hoá RS. Cài đặt **KHÔNG ĐƯỢC** dedup
   trên ô **đã mã hoá**.

> **Cơ sở — Định lý 6 + đo trên calldata mainnet thật** (`bench/bench_da.c`):
> dedup ở khung ABI 32 B đạt **2,172×**, còn ở độ hạt ô LeanDA (256 B) chỉ **1,138×** — làm sai thứ tự
> mất **1,9×** phần lợi. Vế cấm dedup sau mã hoá không phải suy đoán: mã xoá làm dữ liệu gần ngẫu nhiên,
> và Định lý 5 cho đúng **×1** trên dữ liệu ngẫu nhiên (đối chứng đo được 0,00 %).
>
> **Chiếu sang nút cổ chai của LeanDA** (proving 907,38 KiB/s **họ công bố**, không phải số đo của tôi):
> 2,172× ít byte phải chứng minh ⟹ ~4,72 s proving tiết kiệm trên cửa sổ 60 block. Ba điều không được
> suy ra từ con số này: `ARCH_LOGOS_SIGMA_DA` §4.3.

---

## 6. MẬT MÃ

### 6.1 Chữ ký giao dịch
Cài đặt **PHẢI** hỗ trợ **Ed25519** (RFC 8032) ở v0.1.
Cài đặt **NÊN** chuẩn bị đường nâng cấp sang **ML-DSA** (FIPS 204) trước mainnet.
Cài đặt **KHÔNG ĐƯỢC** tự chế lược đồ chữ ký.

### 6.2 Hàm băm
`SHA-256` (FIPS 180-4) cho `CellSig`, `txRoot`, `blockHash`. `SHAKE-256` cho sinh `A`.

### 6.3 Tham số cam kết — CẢNH BÁO QUY PHẠM

`(Q, M, N_TRIT) = (3⁸, 100, 1024)` là **tạm thời**.

Cài đặt **KHÔNG ĐƯỢC** dùng bộ tham số này cho mạng có giá trị kinh tế thật trước khi:
1. chạy lattice-estimator chính thức và công bố kết quả;
2. có ít nhất một đợt phân tích mật mã độc lập;
3. công bố bộ test vector chuẩn.

> **Lý do — và đây là lỗi đã từng mắc trong chính dòng nghiên cứu này:** birthday bound (`2^{digest/2}`)
> **KHÔNG** phải mức an toàn thật của cấu trúc SIS. Tấn công lattice rẻ hơn birthday rất nhiều khi nén
> quá mạnh. Bộ tham số minh hoạ cũ `m=32` có birthday `2²⁰³` nhưng chỉ đạt `~2¹⁷` trước tấn công lattice
> — tức **đã bị phá**. `m=100` là ước lượng cho 128-bit; nó vẫn cần được kiểm định độc lập.

---

## 7. SHARDING

### 7.1 Đơn vị
Đơn vị gán shard **PHẢI** là **ô**. Cài đặt **KHÔNG ĐƯỢC** gán theo địa chỉ tài khoản.

> **Cơ sở — Định lý 1.** Gán theo tài khoản bị chặn dưới bởi `V·p_max`, và trên tải mainnet thật
> `p_max = 0,3091` cho chặn `19,78×`. Định tuyến Gibbs **chạm đúng chặn** đó, tức tối ưu — và vẫn chỉ
> cải thiện 1,03×. Không thuật toán nào thoát; chỉ đổi đơn vị mới thoát.

### 7.2 Quantum
Cài đặt **PHẢI** giữ tải mỗi ô `≤ q_cell`, với `q_cell` chọn sao cho `q_cell ≤ W/V` (tổng tải chia số shard).

> **Cơ sở — Định lý 2.** Khi `q_cell ≤ W/V`, chặn dưới bằng `W/V` và LPT đạt `≤ 4/3·OPT` **không phụ thuộc
> độ lệch tải gốc**. Đo, quét `q`: `q=512 → 3,956×` (khớp chặn), `q=1 → 1,047×`.

### 7.3 Định tuyến
Gán ô **NÊN** dùng `p(v) ∝ e^{−β·load_v}` với `β = BETA_ROUTE`, và lựa chọn **PHẢI** tất định theo
`sig` của ô để mọi node ra cùng kết quả.

> **Đo, và phải đọc cho đúng:** ở cùng độ hạt ô, Gibbs thắng hash đều **1,20×** (160 → 133).
> Toàn bộ cải thiện `19,45×` phân rã thành **16,2× do độ hạt** và **1,20× do định tuyến**.
> Tài liệu tiếp thị **KHÔNG ĐƯỢC** quy cải thiện đó cho thuật toán định tuyến.

---

## 8. ĐỒNG THUẬN — OG-BFT

### 8.1 Cấu trúc
Ba pha `PROPOSE → PREVOTE → PRECOMMIT`, quorum `2f+1`, theo Tendermint/HotStuff. Phần **an toàn**
**KHÔNG ĐƯỢC** sửa đổi so với thiết kế gốc đã được chứng minh.

### 8.2 Chọn leader
`p(v) ∝ e^{−β·load_v}`, tất định theo chiều cao khối. Cài đặt **PHẢI** đảm bảo mọi node tính ra cùng
một leader từ cùng một trạng thái.

### 8.3 Phí
```
  fee = FEE_BASE + FEE_FRESH · (#ô mới) + FEE_DUP · (#ô trùng)      với FEE_FRESH ≫ FEE_DUP
```
Cài đặt **PHẢI** tính phí theo **ô chạm**. Cài đặt **KHÔNG ĐƯỢC** dùng mô hình gas-limit đoán trước
cho chi phí lưu trữ.

*Lý do kinh tế:* ô mới chiếm chỗ trạng thái vĩnh viễn; ô trùng chỉ tăng một bộ đếm. Hai thứ có chi phí
biên khác nhau bậc độ lớn, nên giá phải khác nhau.

### 8.4 Định cỡ khối
Giới hạn khối **PHẢI** tính theo rate vận hành `R(n,ε) = H + √(V/n)·Q⁻¹(ε)`, với `H`, `V` đo trực tuyến.
Cài đặt **KHÔNG ĐƯỢC** dùng sàn tiệm cận `n·H`.

> **Cơ sở:** `ARCH_VMC_RATE_UPGRADE` đo: dùng `n·H` **tràn 42 %**, tức mất dữ liệu.

---

## 9. BỘ KIỂM TRA TUÂN THỦ

Một cài đặt tự nhận là **LOGOS-Σ v0.1 compliant** PHẢI vượt cả sáu:

| # | Bài kiểm | Tiêu chí ĐẠT | Đã có |
|---|---|---|---|
| C1 | Đồng thuận | `n` node cùng chiều cao **và** cùng gốc trạng thái sau khi bơm tải | ✅ `node/devnet.mjs` T1 |
| C2 | Cam kết tăng dần | gốc tăng dần == gốc tính lại, **byte-identical**, sau ≥ 10.000 cập nhật | ✅ T2 |
| C3 | Dedup | ghi trùng KHÔNG cấp ô mới **và** KHÔNG đổi gốc | ✅ T3 |
| C4 | Chịu lỗi | tắt `f` node bất kỳ (`n ≥ 3f+1`) ⟹ chuỗi vẫn chốt khối | ✅ T4 |
| C5 | **Đối chứng pigeonhole** | dữ liệu ngẫu nhiên ⟹ dedup tiết kiệm ≤ 0,1 % | ✅ `bench_sigma_chain` §5, `bench_cdc` |
| C6 | Cắt khung | cắt theo đối tượng, cố định 32 B; kiểm bằng bộ dữ liệu chuẩn | ⬜ cần bộ test vector |
| C7 | Thứ tự tầng DA | dedup chạy TRƯỚC mã hoá RS; dedup sau mã hoá phải cho ≤ 0,1 % | ⬜ cần cài đặt DA |

**C5 là bắt buộc và không được bỏ.** Một cài đặt báo "tiết kiệm" trên dữ liệu ngẫu nhiên là một cài đặt
sai (hoặc lossy), và phải bị coi là không tuân thủ. Đây là cách đặc tả này tự bảo vệ khỏi tuyên bố
vượt Shannon.

---

## 10. PHIÊN BẢN VÀ NÂNG CẤP

- Đặc tả dùng SemVer. Thay đổi `CELL_SIZE`, `Q`, `M`, `N_TRIT`, hay ánh xạ §5.2 là **breaking**:
  chúng đổi mọi `sig` hoặc mọi gốc trạng thái.
- Nâng cấp chữ ký Ed25519 → ML-DSA **PHẢI** qua giai đoạn chấp nhận cả hai, không cắt đột ngột.
- Mọi thay đổi tham số mật mã **PHẢI** kèm kết quả lattice-estimator công bố cùng lúc.

---

## 11. AN NINH — ĐIỀU ĐÃ BIẾT LÀ CHƯA GIẢI

Đặc tả liệt kê thẳng, không giấu ở phụ lục:

1. **Tham số `f_A` chưa kiểm định** (§6.3). Đây là rủi ro lớn nhất của tài liệu này.
2. **Không có bằng chứng thành viên ngắn gọn** (§5.4). Ứng dụng cần nó phải tự lo.
3. **DoS bằng ô độc nhất.** Kẻ tấn công có thể cố tình sinh ô không trùng để ép cấp phát. Giảm nhẹ:
   `FEE_FRESH` cao. **Chưa đo** ngưỡng kinh tế đủ.
4. **Định tuyến Gibbs cần trạng thái tải chung.** Node bất đồng về `load` sẽ bất đồng về gán ô.
   Cài đặt **PHẢI** lấy `load` từ trạng thái đã chốt, không lấy từ quan sát cục bộ.
   *Cài đặt tham chiếu hiện tại lấy từ quan sát cục bộ và do đó CHƯA tuân thủ điều khoản này.*
5. **Chưa đo trên `n` máy thật.** Mọi số hiệu năng là makespan hoặc thao tác trên một máy.
6. **Chưa kiểm toán.** Không có bên thứ ba nào xem mã này.

---

## 12. THAM CHIẾU QUY PHẠM

RFC 2119 · RFC 8032 (Ed25519) · FIPS 180-4 (SHA-2) · FIPS 202 (SHA-3/SHAKE) · FIPS 204 (ML-DSA) ·
Ajtai 1996 · Micciancio–Regev · Buchman–Kwon–Milosevic (Tendermint, arXiv 1807.04938) ·
Yin et al. (HotStuff, arXiv 1803.05069) · Graham 1969 (LPT) · Dwork–Lynch–Stockmeyer 1988 ·
Nakamoto 2008 · Wood (Ethereum Yellow Paper) ·
*LeanDA: Design and Benchmark*, ethresear.ch/t/leanda-design-and-benchmark/25642 (tham chiếu **thông tin**
cho §5.5; LOGOS-Σ **không** tuyên bố đã cài đặt hay đã đo lại hệ thống đó).

---

∎ □ **SPEC_LOGOS_SIGMA_INDUSTRY v0.1 DRAFT** — đặc tả quy phạm: trạng thái theo **ô** (tài khoản không
sở hữu byte, ghi trùng không cấp ô và không đổi gốc); cắt khung **cố định 32 B theo đối tượng**, cấm cắt
liền mạch và cấm CDC cho calldata (Đ6: cố định thắng CDC **1,65×** vì khung ABI có thật); cam kết đồng cấu
`f_A` cập nhật `Θ(M)` bắt buộc tăng dần (**75,4×**/**68,6×**, byte-exact); sharding **PHẢI** theo ô với
`q_cell ≤ W/V` (Đ1–Đ2: gán theo tài khoản bị chặn `V·p_max = 19,78×` và Gibbs chạm đúng chặn nên vô ích;
cải thiện `19,45×` phân rã **16,2× độ hạt + 1,20× định tuyến**, tiếp thị **KHÔNG ĐƯỢC** quy cho thuật toán);
đồng thuận ba pha `2f+1` giữ nguyên phần an toàn; phí theo **ô chạm**; định cỡ khối theo `R(n,ε)` chứ không
`n·H`. **Sáu bài kiểm tuân thủ**, trong đó **C5 đối chứng pigeonhole là bắt buộc** — cài đặt nào báo tiết
kiệm trên dữ liệu ngẫu nhiên thì không tuân thủ. §6.3 và §11 liệt kê thẳng sáu điều chưa giải, đứng đầu là
**tham số `f_A` chưa qua lattice-estimator**. © 2026 HUA VAN ANH KHOA.
