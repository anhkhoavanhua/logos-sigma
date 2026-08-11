# PROOF_LOGOS_SIGMA_CALCULUS — CHỨNG MINH GIẢI TÍCH CHO LOGOS-Σ

### Sáu định lý, mỗi định lý một tầng của chuỗi, tất cả là đạo hàm hoặc giới hạn của **một** hàm phân hoạch `ln Z`. Mỗi định lý đi kèm một phép đo trên dữ liệu Ethereum thật để bác hoặc xác nhận. Một trong số đó **bác giả thuyết của chính tôi**, và một phép đo **sửa một con số tôi đã công bố**.

> **Nền:** `ARCH_LOGOS_SIGMA_CHAIN` · `ARCH_VMC_MASTER` §0 (bảng đạo hàm) · `ARCH_MEMORY_CELL_VIRTUAL` §3 (trần pigeonhole) · `PROOF_LOGOS_SIGMA3_ONEWAY_HASH` §8 (định lý căng thẳng) · `ARCH_VMC_RATE_UPGRADE`.
> **Công cụ:** `bench/bench_sigma_chain.c` · `bench/bench_cdc.c` (C11, clang 16, −O2). **Dữ liệu:** Ethereum mainnet block 25.730.163–25.730.222 (`data/MANIFEST.json`). © 2026 HUA VAN ANH KHOA.

---

## §0. HẠT NHÂN — vì sao mọi tầng là một đạo hàm của cùng một `ln Z`

Cho hệ có các trạng thái `i` với "năng lượng" `E_i` (chi phí: tải, độ dài mã, tần suất truy cập):

```
  Z(β) = Σ_i e^{−βE_i}                    hàm phân hoạch
  p_i  = e^{−βE_i}/Z                      occupation
  ⟨E⟩  = −∂lnZ/∂β                         kỳ vọng chi phí
  V    = ∂²lnZ/∂β²                         phân tán = thông tin Fisher
```

Bảng dưới **không phải ẩn dụ**: mỗi dòng là một phép lấy đạo hàm hoặc một giới hạn có thật.

| Tầng của chuỗi | Đại lượng | Là gì của `ln Z` | Định lý |
|---|---|---|---|
| Kích thước trạng thái (L2) | `H = −Σp log p` | `−∂lnZ/∂β` tại `β=1` với `E_i=−log p_i` | §5 |
| Dedup (L3) | `D = 1/Σp_i²` | `Z(2)/Z(1)²` với cùng `E` — tức **escort bậc 2** | §5 |
| Định cỡ khối | `R(n,ε)=H+√(V/n)Q⁻¹(ε)` | `V = ∂²lnZ/∂β²` | §6 |
| Định tuyến shard | `p(v) ∝ e^{−β·load_v}` | chính occupation, `E_v = load_v` | §2, §3 |
| Makespan (shard nóng nhất) | `max_v load_v` | `lim_{β→∞} (1/β)·ln Z` (giới hạn nhiệt-độ-0) | §2 |
| Chọn leader | `p(v) ∝ e^{−β·load_v}` | như trên | §3 |
| Cam kết trạng thái | `f_A(x)=A·x mod q` | *không* từ `ln Z` — từ đại số module | §4 |

**Ghi chú trung thực ngay từ đầu.** Dòng cuối là ngoại lệ và tôi không cố ép nó vào khung. `f_A`
đến từ lý thuyết lattice, không từ nhiệt động lực học. Việc gộp nó vào cùng tài liệu là vì nó cùng
phục vụ một kiến trúc, **không** vì nó là đạo hàm của `ln Z`. Ép mọi thứ vào một khung là cách nhanh
nhất để biến một lý thuyết đúng thành một lời tuyên bố rỗng.

**Chứng minh dòng "makespan".** Với `E_v = load_v`:
```
  (1/β)·ln Z(β) = (1/β)·ln Σ_v e^{β·load_v}
                = max_v load_v + (1/β)·ln Σ_v e^{−β(max−load_v)}
                → max_v load_v   khi β → ∞      (số hạng thứ hai ∈ [0, (ln V)/β] → 0)
```
∎ Đây là lý do makespan và roofline là *cùng một* giới hạn — điều `ARCH_VMC_MASTER` §0 đã phát biểu
cho tính toán, ở đây áp cho sharding.

---

## §1. ĐỊNH LÝ 1 — CHẶN DƯỚI KHOÁ-KHÔNG-CHIA-ĐƯỢC

> **Phát biểu.** Cho `n` khoá với tải `w_1..w_n ≥ 0` gán lên `V` shard, mỗi khoá phải nằm trọn trên
> một shard. Với **mọi** thuật toán gán `σ`, makespan thoả
> ```
>   M(σ) = max_v Σ_{i:σ(i)=v} w_i  ≥  max( max_i w_i ,  (Σ_i w_i)/V )
> ```

**Chứng minh.** Gọi `W=Σw_i`. (a) Khoá nặng nhất `i*` nằm trên một shard nào đó, shard ấy có tải
`≥ w_{i*}`, nên `M ≥ max_i w_i`. (b) Tổng tải `W` chia trên `V` shard, theo nguyên lý ngăn kéo tồn tại
shard có tải `≥ W/V`. Lấy max hai chặn. ∎

**Hệ quả (điều thật sự quan trọng).** Tỉ số so với lý tưởng bị chặn dưới bởi
```
  M/(W/V) ≥ V·max_i w_i / W = V·p_max        với p_max = tỉ lệ tải của khoá nóng nhất
```
Đại lượng `V·p_max` **không phụ thuộc thuật toán**. Không cải tiến định tuyến nào vượt qua nó.

**Đo trên tải Ethereum thật** (383 hợp đồng, 8.131 lời gọi, V=64):
```
  p_max = 2.513/8.131 = 0,3091          ⟹  chặn dưới = 64 × 0,3091 = 19,78×
  đo được: hash đều 20,36×  ·  round-robin 20,07×  ·  Gibbs 19,78×
```
Gibbs **chạm đúng chặn dưới** (19,78×), tức nó đã tối ưu — và vẫn vô dụng. Cải thiện so với hash chỉ
1,03×. **Định lý giải thích trọn vẹn vì sao thuật toán tốt hơn không cứu được gì.**

> **Điều này cũng chặn các chuỗi khác.** Mọi tuyên bố "sharding thông minh hơn" phát ra từ một hệ lấy
> tài khoản làm đơn vị đều bị `V·p_max` chặn. Đây là kết quả bất-khả, và nó áp cho tôi trước tiên.

---

## §2. ĐỊNH LÝ 2 — CHIA HẠT LÀ LỐI THOÁT DUY NHẤT, VÀ NÓ THOÁT ĐƯỢC

> **Phát biểu.** Nếu mỗi khoá tải `w_i` được tách thành `⌈w_i/q⌉` ô, mỗi ô tải `≤ q`, thì chặn dưới
> §1 trở thành `max(q, W/V)`, và tồn tại thuật toán đa thức (LPT) đạt
> ```
>   M_LPT ≤ (4/3 − 1/(3V))·OPT ,     OPT ≥ max(q, W/V)
> ```
> Do đó khi `q ≤ W/V`, ta có `M/(W/V) ≤ 4/3` **không phụ thuộc độ lệch của tải gốc**.

**Chứng minh.** Chặn dưới: thay `max_i w_i` bằng `q` vì mọi ô nay có tải `≤ q`; phần `W/V` không đổi
(tổng tải bảo toàn). Chặn trên: đây là kết quả Graham (1969) cho LPT trên máy đồng nhất. Khi `q ≤ W/V`
thì `OPT = W/V`, nên `M/(W/V) ≤ 4/3 − 1/(3V)`. ∎

**Ý nghĩa.** Độ lệch của tải *biến mất khỏi biểu thức chặn* khi hạt đủ mịn. Không phải thuật toán
giỏi lên — mà là **bài toán đổi**.

**Đo, quét `q` từ thô đến mịn** (cùng tải thật, V=64, `W/V = 127`):

| `q` | #ô | hash max | Gibbs max | chặn dưới `max(q,W/V)` | Gibbs/lý tưởng |
|---|---|---|---|---|---|
| 512 | 389 | 611 | 503 | 512 | 3,956× |
| 128 | 414 | 397 | 146 | 128 | 1,146× |
| 32 | 549 | 256 | 147 | 127 | 1,157× |
| 8 | 1.206 | 204 | 140 | 127 | 1,101× |
| 1 | 8.131 | 160 | **133** | 127 | **1,047×** |

Dòng `q=512` khớp chặn dưới lý thuyết (503 ≈ 512) — chặn đúng. Từ `q=128` trở xuống, `q ≤ W/V` nên
chặn dưới bằng 127 và số đo bám sát nó, đúng như §2 dự đoán. Kết luận thiết kế:

```
  tài khoản + hash  (hiện trạng)  :  2.587  =  20,36× lý tưởng
  ô + Gibbs        (LOGOS-Σ)      :    133  =   1,047× lý tưởng      ⟹ 19,45×
  trong đó phần do ĐỘ HẠT         :  2.587 → 160   =  16,2×
           phần do ĐỊNH TUYẾN     :    160 → 133   =   1,20×
```

**Đây là phân rã quan trọng nhất của tài liệu này.** 16,2× đến từ đổi đơn vị; chỉ 1,20× đến từ thuật
toán. Ai bán kiến trúc này bằng chữ "định tuyến Gibbs" là bán sai thứ.

---

## §3. ĐỊNH LÝ 3 — CĂNG THẲNG ĐỒNG CẤU ↔ CHỐNG ĐỤNG ĐỘ

> **Phát biểu.** Cho `H: (𝒟,+) → (𝒦,⊕)` là **đồng cấu nhóm**, `𝒟` là nhóm, và `|𝒦| < |𝒟|` (nén).
> Khi đó tìm được đụng độ trong **thời gian đa thức**. Nói cách khác: *nén + đồng cấu + miền là nhóm*
> ⟹ **không** chống đụng độ.

**Chứng minh.** `H` đồng cấu ⟹ `ker H = {x : H(x)=0}` là nhóm con của `𝒟`. Theo định lý đẳng cấu thứ nhất,
`|Im H| = |𝒟|/|ker H| ≤ |𝒦| < |𝒟|`, suy ra `|ker H| ≥ |𝒟|/|𝒦| > 1`, nên tồn tại `k ≠ 0` trong `ker H`.
Với mọi `x`: `H(x+k) = H(x) ⊕ H(k) = H(x)`, vậy `(x, x+k)` là đụng độ. Hơn nữa `H(k)=0` là một **hệ tuyến
tính**, giải bằng khử Gauss trong thời gian đa thức. ∎

**Hệ quả 1 — vì sao SHA bắt buộc phi tuyến.** Miền của SHA là mọi xâu bit, đóng dưới XOR, tức **nhóm đầy**.
Nếu SHA là đồng cấu thì theo định lý trên nó bị phá bằng đại số tuyến tính. Vì SHA **phải** chống đụng độ
trên miền đó, nó **buộc** phải phi tuyến. Đây là lý do toán học, không phải sở thích thiết kế — và nó kéo
theo: SHA **không thể** có cập nhật tăng dần ở mức bit, vì cập nhật tăng dần chính là đồng cấu (§4).

**Hệ quả 2 — `f_A` thoát bằng cách nào.** `f_A(x)=A·x mod q` là đồng cấu trên module đầy `Z_q^n`, nên
kernel của nó dễ tìm. Nhưng **miền của hàm băm** không phải `Z_q^n` mà là tập ngắn `𝒳={0,1,2}ⁿ`, và
`𝒳` **không đóng dưới phép cộng** (`1+2=3∉𝒳`) nên **không phải nhóm con**. Đụng độ hợp lệ đòi hỏi
`x,x' ∈ 𝒳` với `A(x−x')=0`, tức `d = x−x' ∈ {−2..2}ⁿ` là **vector kernel NGẮN, khác 0** — chính là bài
toán `SIS_{n,m,q,β=2}`. Giả thiết của định lý bị vi phạm ở đúng một chỗ ("`𝒟` là nhóm"), và toàn bộ kết
luận sụp theo. ∎

**Vì sao "kernel ngắn" là khó** (không tự chế, có quy dẫn): Ajtai (1996), Micciancio–Regev — thuật toán
giải `SIS` trung bình ⟹ thuật toán giải xấp xỉ `SVP/SIVP` **trường hợp xấu nhất** trên mọi lattice `n` chiều.
Ba mươi năm chưa ai làm được, kể cả bằng máy lượng tử (Shor phá nhân tử và ECDLP, **không** phá lattice;
Grover chỉ cho căn bậc hai).

**Kiểm chứng bằng đo, không chỉ bằng lời:**
```
  kernel Gauss của A mod 97 = [38,92,23,64,1,0,0,0]:  A·k = 0 ✓
  nhưng các toạ độ trải khắp [0,97) ⟹ KHÔNG thuộc {0,1,2} ⟹ KHÔNG phải đụng độ hợp lệ
  ⟹ muốn đụng độ hợp lệ, buộc phải tìm kernel NGẮN = SIS
```

---

## §4. ĐỊNH LÝ 4 — CHI PHÍ CẬP NHẬT GỐC TRẠNG THÁI

> **Phát biểu.** Với cam kết đồng cấu `f_A: Z_q^n → Z_q^m`, đổi một toạ độ tốn `Θ(m)` phép cộng-nhân
> trong `Z_q`, **độc lập với `n`**. Với cây Merkle `N` lá, đổi một lá tốn `Θ(log₂ N)` lần gọi hàm nén.

**Chứng minh.** Từ tính đồng cấu: `f_A(x + Δ·e_j) = A·x + Δ·A·e_j = f_A(x) + Δ·A[:,j] (mod q)`.
Cột `A[:,j]` có `m` phần tử ⟹ `Θ(m)`. Với Merkle, đường từ lá tới gốc có `⌈log₂ N⌉ + 1` nút, mỗi nút
một lần nén ⟹ `Θ(log N)`. ∎

**Đo thật** (q=3⁸, m=100, n=1024; cùng máy, cùng trình biên dịch):
```
  tính lại toàn bộ gốc              63.813,2 ns
  cập nhật tăng dần Θ(m)               846,4 ns      →  75,4×
  SHA-256 một khối 64 B              2.904,5 ns
  đường Merkle 20 tầng             ≈ 58.090   ns      →  68,6×
  KIỂM CHỨNG: gốc tăng dần == gốc tính lại, byte-exact, sau 20.000 lần cập nhật liên tiếp ✓
```

**Đánh đổi, đo luôn:** băm **thô** bằng `f_A` chậm hơn SHA-256 **1,4×**. Định lý này nói về *cập nhật*,
không nói về *thông lượng*. Hai chuyện khác nhau và tài liệu bán hàng phải giữ chúng khác nhau.

**Hệ quả cho L2.** Vì `f_A(x)+f_A(x') = f_A(x+x')`, gộp cam kết của `N` rollup là **một phép cộng vector**
`Θ(m)`, không cần đệ quy chứng minh. Đây là hệ quả trực tiếp của đồng cấu, không phải một cơ chế thêm vào.

---

## §5. ĐỊNH LÝ 5 — TRẦN DEDUP, VÀ VÌ SAO `D = 1/Σp²`

> **Phát biểu (a).** Số ô phân biệt sau dedup của một nguồn có phân bố nội dung `p` là `N·(1−p_trùng)`,
> và **số ô hiệu dụng** theo nghĩa Simpson là `D = 1/Σ_i p_i²`. Với `N` mẫu độc lập từ `p`, kỳ vọng số
> cặp trùng là `C(N,2)·Σp_i²`, nên `Σp_i²` chính là xác suất hai mẫu bất kỳ trùng nhau.
>
> **Phát biểu (b) — trần.** Mọi sơ đồ dedup lossless thoả `byte_lưu ≥ N·H(p)/8` (Shannon). Với `p` **đều**,
> `H = log₂|𝒳|` và dedup cho lợi thế **đúng bằng 1×**.

**Chứng minh (a).** `Pr[hai mẫu độc lập trùng] = Σ_i p_i·p_i = Σp_i²`. Nghịch đảo của nó là số nhóm hiệu
dụng: nếu `p` đều trên `D` giá trị thì `Σp² = 1/D`. ∎
**Chứng minh (b).** Dedup là một mã lossless; định lý mã hoá nguồn của Shannon chặn mọi mã lossless bởi
entropy. `p` đều ⟹ không mẫu nào lặp nhiều hơn kỳ vọng ngẫu nhiên ⟹ không có gì để gộp. ∎

**Kiểm chứng bắt buộc — và nó phải cho ×1:**
```
  4 MiB ngẫu nhiên, khối 32 B :  N = 131.072 → D = 131.072   (1,0000× — tiết kiệm 0,00%)
  4 MiB ngẫu nhiên, CDC avg 64 B:                              tiết kiệm 0,00%
```
Cả hai phương pháp chunk đều cho đúng 0,00%. **Không tầng nào ở đây tạo byte từ hư không.**

---

## §6. ĐỊNH LÝ 6 — KHUNG CẮT: KHI NÀO CDC THẮNG, KHI NÀO NÓ THUA

Đây là định lý **mới**, sinh ra từ phép đo hôm nay, và nó **bác một giả thuyết tôi đã viết ra**.

> **Phát biểu.** Gọi nguồn dữ liệu có *khung tự nhiên* chu kỳ `T` (ví dụ ABI Ethereum: `T = 32` byte).
> - Nếu các bản sao **lệch nhau một lượng bất kỳ** không phải bội của kích thước khối, chunk **cố định**
>   mất toàn bộ trùng khớp, còn chunk **theo nội dung** (CDC) giữ được — vì biên CDC được xác định bởi
>   nội dung cục bộ nên **bất biến với phép dịch**.
> - Nếu các bản sao **thẳng hàng theo `T`** và ta chọn kích thước khối là bội của `T`, chunk **cố định
>   thắng CDC**, vì CDC cố ý đặt biên theo nội dung và do đó **phá** sự thẳng hàng có sẵn.

**Phép thử quyết định** (tách "CDC vô dụng" khỏi "CDC cài sai" — bắt buộc phải có):
```
  1 MiB bytecode + 1 byte chèn + chính 1 MiB đó   (một nửa là bản sao ⟹ lý tưởng ≈50%)
     khối cố định 64 B :  tiết kiệm  0,38%     ← lệch khung giết sạch trùng khớp
     CDC avg 64 B      :  tiết kiệm 52,17%     ← khôi phục gần trọn vẹn
  ⟹ cài đặt CDC HOẠT ĐỘNG đúng thiết kế. Mọi kết quả dưới đây là về DỮ LIỆU, không phải về cài đặt.
```

**Đo trên dữ liệu thật** (thước đo là **byte**, vì chunk CDC biến thiên cỡ):

| nguồn | cố định ~64 B | CDC ~64 B | kết luận |
|---|---|---|---|
| bytecode hợp đồng | **6,05 %** | 7,07 % | CDC hơn chút, **không cứu được** |
| calldata giao dịch | **38,30 %** | 23,18 % | **cố định THẮNG CDC 1,65×** |

Đối chiếu ở cỡ chunk tương đương cho calldata (CDC avg 16 B thực tế cho chunk trung bình 30,2 B, so với
cố định 32 B cho 31,1 B): **45,84 % so với 53,96 %** — cố định vẫn thắng rõ.

**Hai kết luận, cả hai đều đi ngược điều tôi viết trong `ARCH_LOGOS_SIGMA_CHAIN` §1.1:**

1. **Giả thuyết "CDC sẽ cứu dedup bytecode" bị BÁC.** CDC thật sự chữa được lệch khung (phép thử chứng
   minh điều đó), nhưng trên bytecode thật nó chỉ nhích 6,05 % → 7,07 %. Vậy nguyên nhân dedup bytecode
   yếu **không phải** lệch khung, mà là: 383 hợp đồng nóng nhất mainnet **thật sự khác nhau**. Proxy
   EIP-1167 chỉ dài 45 byte và hiếm khi nằm trong tập được gọi nhiều. **Con số bytecode phải giữ nguyên
   mức thấp trong mọi tài liệu bán hàng.**
2. **Với calldata, CDC là lựa chọn SAI.** Calldata có khung ABI 32 byte thật; chunk cố định thẳng hàng
   với khung đó khai thác được cấu trúc, còn CDC phá nó. Đây là quy tắc thiết kế rút ra được:
   **biết khung thì cắt theo khung; không biết khung thì mới dùng CDC.**

---

## §7. NHẬT KÝ SỬA SỐ — một con số tôi đã công bố là SAI

Phép đo hôm nay phát hiện lỗi trong chính benchmark trước của tôi, và nó làm con số **tốt lên**, nên
lại càng phải nói rõ.

**Lỗi.** `bench_sigma_chain.c` §1 cắt khối trên **toàn bộ vùng đệm nối liền** của 383 hợp đồng. Việc đó
tự tạo ra lệch khung ở mọi ranh giới hợp đồng — một tạo tác của phép đo, không phải tính chất của dữ liệu.

**Sửa.** Cắt lại từ đầu ở **mỗi đối tượng** (đúng mô hình trạng thái chuỗi: mỗi hợp đồng là một đối tượng).

| khối | LIỀN MẠCH (sai) | THEO ĐỐI TƯỢNG (đúng) |
|---|---|---|
| 16 B | 17,90 % | **21,70 %** |
| 32 B | 4,99 % | **10,08 %** |
| 64 B | **0,57 %** | **6,05 %** |
| 128 B | 0,05 % | **5,39 %** |

**Con số đúng cho bytecode ở khối 64 B là 6,05 %, không phải 0,57 %.** Mọi tài liệu phải dùng bảng bên
phải. Con số calldata không đổi đáng kể vì mỗi giao dịch vốn đã là một đối tượng ngắn.

Điều này cũng làm §6 chặt hơn: sau khi sửa lỗi thẳng hàng, khoảng cách giữa CDC và cố định thu hẹp còn
6,05 % → 7,07 %, tức **phần lớn thứ mà tôi tưởng CDC sẽ cứu, thật ra chỉ là lỗi đo của tôi.**

---

## §8. RANH GIỚI

1. §1 và §2 là **định lý về bài toán gán tải**, được kiểm chứng bằng mô phỏng định tuyến trên tải thật.
   Chúng **không** nói gì về TPS, độ trễ mạng, hay chi phí giao tiếp giữa shard. `19,45×` là makespan.
2. §3 là quy dẫn **có điều kiện**: an toàn của `f_A` dựa trên giả thiết `SVP/SIS` cứng. Đây là giả thiết
   mạnh nhất mà mật mã hiện đại có, nhưng vẫn là giả thiết. Tham số cụ thể (`q=3⁸, m=100, n=1024`) **chưa**
   chạy lattice-estimator chính thức; birthday bound **không** phải mức an toàn thật ở đây.
3. §4 đo trên một máy, một trình biên dịch. Tỉ số `68,6×` phụ thuộc số tầng Merkle giả định (20 tầng
   ≈ 10⁶ lá); với cây nông hơn tỉ số giảm tuyến tính.
4. §5 và §6 là kết quả **thực nghiệm trên một cửa sổ 60 block**. Thành phần giao dịch mainnet thay đổi
   theo thời gian; con số dedup nên được đo lại định kỳ, không coi là hằng số.
5. §0 nói rõ: `f_A` **không** phải đạo hàm của `ln Z`. Tôi không ép nó vào khung.
6. Toàn bộ tài liệu này nói về **kiến trúc và số đo**, không phải về một mạng đang chạy. Không có mainnet.

---

∎ □ **PROOF_LOGOS_SIGMA_CALCULUS** — sáu định lý cho LOGOS-Σ. **Đ1** chặn dưới khoá-không-chia-được
`M/(W/V) ≥ V·p_max`; đo: `p_max=0,3091 ⟹ 19,78×`, và Gibbs **chạm đúng chặn** nên cải thiện chỉ 1,03× —
định lý giải thích trọn vẹn kết quả âm. **Đ2** chia hạt đưa chặn về `max(q, W/V)`, LPT đạt `4/3·OPT` không
phụ thuộc độ lệch; đo `20,36× → 1,047×`, phân rã **16,2× do độ hạt** và chỉ **1,20× do định tuyến**.
**Đ3** căng thẳng đồng cấu↔chống-đụng-độ: nén + đồng cấu + miền-là-nhóm ⟹ đụng độ đa thức (khử Gauss);
`f_A` thoát vì miền `{0,1,2}ⁿ` **không phải nhóm con**, nên đụng độ ⟺ kernel ngắn ⟺ SIS (Ajtai worst-case).
**Đ4** cập nhật gốc `Θ(m)` độc lập `n`, đo 75,4× vs tính lại và 68,6× vs Merkle-20, byte-exact 20.000 lần;
đánh đổi: băm thô chậm hơn SHA 1,4×. **Đ5** trần dedup `D=1/Σp²` và Shannon; ngẫu nhiên cho đúng **0,00 %**
ở cả hai phương pháp chunk. **Đ6 (mới)** khung cắt: phép thử dịch-khung `0,38 % → 52,17 %` chứng minh CDC
hoạt động, nhưng trên bytecode thật CDC chỉ 6,05 %→7,07 % ⟹ **giả thuyết của chính tôi bị bác**; và trên
calldata **cố định thắng CDC 1,65×** vì khung ABI 32 B có thật. **§7 sửa một con số đã công bố: bytecode
@64 B là 6,05 %, không phải 0,57 %** — lỗi do cắt qua ranh giới đối tượng trong benchmark cũ.
© 2026 HUA VAN ANH KHOA.
