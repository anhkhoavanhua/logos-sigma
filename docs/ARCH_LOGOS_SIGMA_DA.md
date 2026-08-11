# ARCH_LOGOS_SIGMA_DA — TẦNG SẴN-SÀNG-DỮ-LIỆU CỦA LOGOS-Σ, XÂY TRÊN LeanDA

### LeanDA lấp đúng lỗ hổng mà `SPEC_LOGOS_SIGMA_INDUSTRY` §5.4 đã tự khai báo: cam kết `f_A` **không** có bằng chứng thành viên ngắn gọn. Tài liệu này ghép hai kiến trúc, chỉ ra chỗ chúng bổ trợ, chỗ chúng **không** thay được nhau, và một quy tắc thiết kế mà Định lý 6 của LOGOS-Σ áp thẳng vào lưới ô của LeanDA.

> **Nguồn ngoài:** *LeanDA: Design and Benchmark* — ethresear.ch/t/leanda-design-and-benchmark/25642 (đọc ngày 11/08/2026).
> **Nền trong:** `ARCH_LOGOS_SIGMA_CHAIN` · `PROOF_LOGOS_SIGMA_CALCULUS` (Đ5 trần dedup, **Đ6 khung cắt**) · `SPEC_LOGOS_SIGMA_INDUSTRY` §4.2, §5.4 · `PROOF_LOGOS_SIGMA3_ONEWAY_HASH` · `ARCH_VMC_MESH` (NL5 RS-mesh).
> **Công cụ:** `bench/bench_da.c` → `bench/bench_da_output.txt` (C11, trên calldata Ethereum mainnet thật). © 2026 HUA VAN ANH KHOA.

---

## 1. VÌ SAO GHÉP — LỖ HỔNG ĐÃ ĐƯỢC KHAI BÁO TRƯỚC

`SPEC` §5.4 viết nguyên văn: cam kết `f_A` **không** cung cấp bằng chứng thành viên ngắn gọn như Merkle;
ứng dụng cần nó **phải** dùng cơ chế riêng. Đó là một lỗ hổng thật, được ghi vào đặc tả trước khi biết
tới LeanDA. LeanDA là đúng loại cơ chế riêng đó.

**Điều quan trọng nhất phải nói ngay: `f_A` KHÔNG thay được LeanDA, và LeanDA KHÔNG thay được `f_A`.**

| | `f_A` (LOGOS-Σ, §5 SPEC) | LeanDA |
|---|---|---|
| bài toán | cam kết **toàn bộ trạng thái**, cập nhật liên tục | chứng minh **một blob** là codeword RS hợp lệ, cho phép lấy mẫu |
| nền an toàn | lattice / SIS–SVP (Ajtai) | băm (Poseidon) + STARK, Fiat-Shamir |
| cập nhật một phần tử | `Θ(m)`, **đo 68,6× nhanh hơn đường Merkle** | không phải mục tiêu — blob là bất biến |
| mở một vị trí | ✗ **không có** | ✓ có, đó chính là điểm bán |
| gộp nhiều cam kết | ✓ một phép cộng vector | ✗ cần đệ quy/tổng hợp chứng minh |
| kháng lượng tử | ✓ (giả thiết SVP) | ✓ (băm + STARK) |

⟹ Hai thứ giải hai bài toán khác nhau, và **cùng một mô hình đối thủ hậu lượng tử**. Đây là lý do
kỹ thuật để ghép, không phải lý do thời thượng: một chuỗi dùng cam kết trạng thái kháng lượng tử mà lại
dùng DA dựa trên KZG thì **mâu thuẫn mô hình đối thủ** — kẻ tấn công lượng tử chỉ cần đi cửa yếu hơn.

---

## 2. LeanDA TÓM TẮT (theo bài gốc, không diễn giải thêm)

```
  mã xoá:      Reed-Solomon rate ρ=1/2 trên mở rộng bậc 5 của KoalaBear (m = 2k)
  cam kết:     Merkle trên digest ô → root_row ; Merkle trên cột → root_col
               root = H(root_row, root_col)          băm: Poseidon
  chứng minh:  STARK trên LeanVM, chứng "vật đã cam kết là codeword RS hợp lệ"
  kiểm RS:     tích trong với vector ngẫu nhiên L (Fiat-Shamir), chi phí O(nm) phép trường
  bốn pha:     Initialization → Commit → Download → Sampling
```

**Số họ công bố** (hồ sơ tốt nhất `b4-c64-r14-w1`: n=14 hàng, k=32.768, m=65.536, ô 64 symbol):

| | Intel i9-14900 | AMD EPYC |
|---|---|---|
| LeanVM proving | **907,38 KiB/s** | 1.183,20 KiB/s |
| toàn tuyến DAS | **623,21 KiB/s** | 794,57 KiB/s |

**Nút cổ chai họ tự nêu:** quan hệ chứng minh bị chi phối bởi **số lời gọi Poseidon** cho cam kết ô/hàng/cột
và phép trường mở rộng cho kiểm RS. Thông lượng ~0,9 MiB/s vẫn **dưới** mức mong muốn.

**Tính chất họ nhấn mạnh, và nó quan trọng với chúng ta:** *repairability* — symbol khôi phục được có thể
đưa lại vào mạng và vẫn kiểm được với cam kết. FRIDA/ZODA không có. Đây đúng là tính chất mà một
RS-mesh (`ARCH_VMC_MESH` NL5) cần để hội tụ.

---

## 3. GHÉP VÀO NGĂN XẾP LOGOS-Σ

```
 ├─ L2 ──── VMC-Cell Rollup: N cell ảo/1 máy, gộp cam kết bằng PHÉP CỘNG (f_A) ─────────┤
 │                                    │
 │                                    ├─ đăng dữ liệu ─────────────────────────────────┐
 │                                    ▼                                                │
 ├─ DA ──── ① dedup payload ở khung 32 B (SPEC §4.2)   ← LOGOS-Σ đóng góp ở ĐÂY        │
 │          ② RS rate 1/2 + lưới ô + Merkle/Poseidon    ← LeanDA                       │
 │          ③ STARK: "là codeword RS hợp lệ"            ← LeanDA                       │
 │          ④ lấy mẫu + repair                          ← LeanDA, hợp với NL5 RS-mesh  │
 ├─ L1 ──── ΣCell + gốc trạng thái f_A (KHÔNG dùng cho DA — xem §1) ────────────────────┘
```

Thứ tự ①→② là **bắt buộc và có cơ sở đo** (§4). Đảo thứ tự sẽ mất gần hết phần lợi.

---

## 4. ĐÓNG GÓP CỦA LOGOS-Σ VÀO LeanDA — ĐỊNH LÝ 6 ÁP CHO LƯỚI Ô

Nút cổ chai của LeanDA là **thời gian chứng minh, tỉ lệ với số byte phải chứng minh**. Vậy câu hỏi
đúng để hỏi là: *payload DA thật có giảm được trước khi vào mã hoá không?* Đo trên 7,75 MiB calldata
Ethereum thật:

| | byte còn lại | lợi |
|---|---|---|
| thô | 7.933,4 KiB | — |
| sàn entropy bậc 0 (`H₀ = 3,9303 bit/byte`) | 3.897,6 KiB | 2,035× |
| **L3-dedup ô 32 B (theo đối tượng)** | **3.652,6 KiB** | **2,172×** |

> **⚠ Một chỗ dễ bị đọc sai thành "phá Shannon", phải nói rõ.** Dedup (3.652 KiB) đi **thấp hơn** sàn
> entropy bậc 0 (3.897 KiB). Đây **không** phải vi phạm Shannon. `H₀` chỉ là entropy **bậc 0 theo byte
> đơn lẻ**; nó không nhìn thấy cấu trúc bậc cao — cụ thể là các khối 32 byte **lặp lại**. Sàn thật là
> entropy **rate** `H∞ ≤ H₀`, và dedup đang khai thác đúng phần `H₀ − H∞`. Hai cơ chế L2 (entropy) và
> L3 (dedup) là **hai phép chiếu khác nhau của cùng một `ln Z`**, không cộng thẳng được, và cái nhỏ hơn
> không phải là "vượt trần".

### 4.1 Quy tắc thiết kế rút ra — dedup PHẢI đứng trước lưới ô

Định lý 6 (`PROOF` §6) nói: *biết khung thì cắt theo khung*. Calldata có khung ABI **32 byte** thật.
Lưới ô của LeanDA là **256 byte** (64 symbol × 4 B, xem giả định ở §6). Đo dedup ở từng độ hạt:

| độ hạt dedup | byte còn lại | lợi |
|---|---|---|
| 32 B (khung ABI) | 3.652,6 KiB | **2,172×** |
| 64 B | 4.895,0 KiB | 1,621× |
| 128 B | 6.244,0 KiB | 1,271× |
| **256 B — đúng ô LeanDA** | 6.972,7 KiB | **1,138×** |
| 512 B | 7.295,8 KiB | 1,087× |

⟹ **Dedup ở độ hạt ô LeanDA chỉ được 1,138×, so với 2,172× ở khung ABI — mất 1,9× phần lợi.**
Quy tắc quy phạm rút ra:

> **DA-1 (quy phạm).** Dedup **PHẢI** chạy ở tầng **payload**, theo khung tự nhiên của dữ liệu
> (32 B với calldata ABI), **TRƯỚC** khi đưa vào lưới ô và mã hoá RS.
> Cài đặt **KHÔNG ĐƯỢC** dedup trên ô đã mã hoá — mã xoá làm dữ liệu gần như ngẫu nhiên, và theo
> Đ5 thì dedup trên dữ liệu ngẫu nhiên cho đúng **×1**.

Vế sau của DA-1 không phải suy đoán: đối chứng pigeonhole đã đo cho đúng **0,00 %** trên dữ liệu ngẫu nhiên.

### 4.2 Quy đổi sang nút cổ chai của họ — PHÉP CHIẾU, không phải phép đo

> **⚠ Tôi chưa chạy LeanVM.** Bảng dưới là phép chia số byte cho thông lượng **họ công bố**, giả định
> thông lượng tuyến tính theo payload. Nó là một **phép chiếu**, và tôi ghi nhãn như vậy ở mọi nơi.

| payload | KiB | proving (s) | toàn DAS (s) |
|---|---|---|---|
| calldata thô | 7.933,4 | 8,74 | 12,73 |
| **sau L3-dedup 32 B** | 3.652,6 | **4,03** | **5,86** |

⟹ trên cửa sổ 60 block này: **2,172× ít byte phải chứng minh**, tương đương **~4,72 s proving tiết kiệm**.
Vì nút cổ chai LeanDA nằm ở số lời gọi Poseidon **tỉ lệ với số ô**, giảm payload đánh **trực tiếp** vào
đúng chỗ nghẽn chứ không phải chỗ khác.

### 4.3 Ba điều KHÔNG được suy ra từ bảng trên

1. **Rollup thật thường đã nén blob trước khi đăng.** Số ở đây đo calldata L1 **thô**, nên nó là
   **cận trên** của phần lợi, không phải phần lợi thực tế trên blob đã nén. Muốn biết con số thật phải
   đo trên blob EIP-4844 thật — **chưa làm**.
2. **Dedup xuyên blob cần trạng thái chung giữa các blob.** LeanDA không có sẵn thứ đó, và LOGOS-Σ
   cũng chưa thiết kế. Đây là **việc chưa làm**, không phải tính năng đã có.
3. **Thông lượng proving chưa chắc tuyến tính.** Chính bài LeanDA báo có *proving-time cliff* ở luỹ thừa
   hai và khuyên dùng n=12–14 để tránh. Phép chia ở §4.2 bỏ qua hiệu ứng đó.

---

## 5. HAI CHỖ GIAO NHAU KHÁC, CHƯA ĐO

Ghi ở đây để không lẫn với phần đã đo.

1. **Repairability ↔ RS-mesh NL5.** LeanDA đảm bảo symbol khôi phục **kiểm được lại** với cam kết —
   đúng tính chất mà `ARCH_VMC_MESH` NL5 cần để mesh hội tụ sau mất node. Ghép hai thứ có vẻ tự nhiên.
   **Chưa đo, chưa thiết kế chi tiết.**
2. **Distributed proving ↔ VMC-Cell.** LeanDA nêu hướng tương lai: chứng minh **theo từng hàng** từ
   từng người dùng, cần proof < ~278–588 KiB/hàng. Kiến trúc VMC-Cell (N cell ảo trên một máy,
   phối hợp qua bộ nhớ chung, đo 11,16×/15,36× ở tải phối hợp) là ứng viên cho việc điều phối đó.
   **Con số 11,16×/15,36× là mượn từ VMC-Mesh và CHƯA đo lại cho proving** — không được dùng để bán.

---

## 6. GIẢ ĐỊNH VÀ RANH GIỚI

1. **Giả định kích thước symbol.** Tôi lấy 4 B/symbol (KoalaBear base field) để ra ô 256 B. Nếu LeanDA
   dùng mở rộng bậc 5 cho symbol thì ô lớn hơn ~5× (≈1.280 B). Khi đó §4.1 **mạnh lên**, không yếu đi:
   độ hạt càng thô thì dedup càng mất. Kết luận định tính không đổi; con số cụ thể thì đổi.
2. **Tôi chưa chạy LeanDA.** Mọi số về LeanDA trong tài liệu này là **trích từ bài của họ**; mọi số về
   payload là **đo của tôi**; mục §4.2 là **phép chiếu ghép hai nguồn**. Ba loại đó được ghi nhãn riêng
   và không được trộn.
3. **LeanDA là bài nghiên cứu, chưa triển khai.** Thông lượng ~0,9 MiB/s của họ vẫn dưới nhu cầu
   Ethereum. Chọn LeanDA nghĩa là thừa hưởng cả hạn chế đó, và tài liệu bán hàng phải nói thế.
4. **Không có tuyên bố nào rằng LOGOS-Σ "cải thiện LeanDA".** Cái LOGOS-Σ đóng góp là **một quy tắc
   thứ tự tầng** (DA-1) rút từ Định lý 6, kèm số đo trên dữ liệu thật. Việc quy tắc đó có hữu ích
   trong hệ thật hay không, chỉ người chạy LeanDA mới trả lời được.

---

∎ □ **ARCH_LOGOS_SIGMA_DA** — tầng DA của LOGOS-Σ xây trên **LeanDA** (RS ρ=1/2 KoalaBear + Merkle/Poseidon
+ STARK LeanVM; 907,38 KiB/s proving, 623,21 KiB/s toàn DAS; có *repairability*). Lý do ghép: `f_A`
**không** có bằng chứng thành viên ngắn gọn — lỗ hổng đã tự khai báo ở `SPEC` §5.4 — và cả hai cùng mô hình
đối thủ **hậu lượng tử** (dùng KZG sẽ mâu thuẫn mô hình). Hai thứ **không thay được nhau**: `f_A` cam kết
trạng thái sống, cập nhật `Θ(m)`, gộp bằng phép cộng; LeanDA cam kết blob bất biến, mở được vị trí.
**Đóng góp đo được của LOGOS-Σ:** Định lý 6 áp cho lưới ô ⟹ dedup **PHẢI** đứng trước mã hoá và cắt theo
khung tự nhiên — đo trên calldata thật: **2,172× ở khung ABI 32 B** so với chỉ **1,138× ở độ hạt ô LeanDA
256 B** (mất 1,9× nếu làm sai thứ tự), thành điều khoản quy phạm **DA-1**. Chiếu sang nút cổ chai của họ:
**2,172× ít byte phải chứng minh ⟹ ~4,72 s proving tiết kiệm** trên cửa sổ 60 block — ghi nhãn rõ là
**PHÉP CHIẾU** dùng thông lượng họ công bố, **không** phải phép đo LeanVM. Ba điều không được suy ra
(blob rollup đã nén ⟹ đây là cận trên · dedup xuyên blob chưa thiết kế · proving có cliff phi tuyến) và
một chỗ dễ đọc sai đã giải thích (dedup xuống dưới `H₀` **không** phá Shannon — `H₀` là entropy bậc 0,
sàn thật là `H∞`). © 2026 HUA VAN ANH KHOA.
