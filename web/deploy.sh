#!/usr/bin/env bash
# deploy.sh — đưa logossigma.com lên Cloudflare Pages bằng MỘT lệnh.
#
#   ./deploy.sh
#
# Lần đầu chạy sẽ mở trình duyệt để đăng nhập Cloudflare — đó là bước duy nhất cần anh,
# và cũng là lý do tôi không tự chạy được nó trong phiên này.
#
# Muốn chạy không cần trình duyệt (CI, máy chủ), đặt trước hai biến môi trường:
#   export CLOUDFLARE_API_TOKEN=...     # token có quyền "Cloudflare Pages — Edit"
#   export CLOUDFLARE_ACCOUNT_ID=...
set -euo pipefail

PROJECT="${PROJECT:-logos-sigma}"
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

command -v npx >/dev/null || { echo "cần Node.js (để có npx)"; exit 1; }
[ -f "$DIR/index.html" ] || { echo "không thấy index.html trong $DIR"; exit 1; }

echo "▸ triển khai $DIR → Cloudflare Pages, project '$PROJECT'"
npx --yes wrangler@latest pages deploy "$DIR" \
  --project-name "$PROJECT" \
  --commit-dirty=true

cat <<'EOF'

▸ Triển khai xong. Còn hai việc trên giao diện, mỗi việc khoảng một phút:

  1) Cloudflare dashboard → Workers & Pages → logos-sigma → Custom domains
     → Set up a custom domain → nhập  logossigma.com  (rồi làm lại với  www.logossigma.com)

  2) Cloudflare sẽ hiện CHÍNH XÁC bản ghi DNS cần tạo. Sang https://zonedns.vn,
     mở phần DNS của logossigma.com và tạo đúng bản ghi đó.

     Nếu ZoneDNS không cho tạo CNAME ở gốc "@" — nhiều nhà cung cấp không cho, đây là
     hạn chế chuẩn của DNS chứ không phải lỗi — thì dùng bản ghi A mà Cloudflare chỉ định.
     Đừng tự đoán IP; địa chỉ đó thay đổi theo thời gian.

     Đường bền hơn: đổi hẳn nameserver ở ZoneDNS sang hai nameserver Cloudflare cấp.
     Khi đó tên miền tự gắn, SSL tự cấp, và có sẵn proxy chống DDoS.

  Kiểm tra:
     dig +short logossigma.com
     curl -sI https://logossigma.com | head -3
EOF
