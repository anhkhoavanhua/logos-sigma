#!/usr/bin/env bash
# Tải tài liệu tham chiếu bên thứ ba. Không phân phối lại trong repo này —
# mỗi bài có giấy phép riêng của tác giả/nhà xuất bản.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")"
dl(){ curl -sSL -m 90 -o "$1" "$2" && echo "OK   $1" || echo "FAIL $1"; }
dl bitcoin.pdf              https://bitcoin.org/bitcoin.pdf
dl ethereum_yellowpaper.pdf https://ethereum.github.io/yellowpaper/paper.pdf
dl tendermint_bft.pdf       https://arxiv.org/pdf/1807.04938
dl hotstuff.pdf             https://arxiv.org/pdf/1803.05069
dl algorand.pdf             https://arxiv.org/pdf/1607.01341
dl casper_ffg.pdf           https://arxiv.org/pdf/1710.09437
dl verkle_trees.pdf         https://arxiv.org/pdf/2010.06378
dl rollup_survey.pdf        https://arxiv.org/pdf/2107.10881
dl state_bloat.pdf          https://arxiv.org/pdf/2308.01810
dl ajtai_sis_swifft.pdf     https://arxiv.org/pdf/cs/0703143
