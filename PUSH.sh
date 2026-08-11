#!/usr/bin/env bash
# Đẩy repo lên GitHub sau khi đã thêm khoá SSH vào tài khoản anhkhoavanhua.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
echo "▸ kiểm tra khoá SSH đã được GitHub chấp nhận…"
# ssh tới GitHub LUÔN thoát mã 1 (không có shell access), nên phải bắt output ra
# biến trước rồi mới kiểm — đưa thẳng vào pipe sẽ bị `pipefail` báo lỗi giả.
probe="$(ssh -o StrictHostKeyChecking=accept-new -T git@github.com 2>&1 || true)"
if grep -q "successfully authenticated" <<<"$probe"; then
  echo "  ✓ GitHub nhận khoá"
else
  echo "  ✗ GitHub CHƯA nhận khoá. Thêm khoá công khai dưới đây vào"
  echo "    https://github.com/settings/keys  (New SSH key), rồi chạy lại:"
  echo; cat ~/.ssh/id_ed25519.pub; echo; exit 1
fi
echo "▸ đẩy lên origin/main…"
git push -u origin main
echo "✓ xong → https://github.com/anhkhoavanhua/logos-sigma"
