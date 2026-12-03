#!/usr/bin/env bash
# =====================================================================
#  Linux pack wrapper. Giữ file này cho lệnh cũ; logic đầy đủ nằm ở
#  vendor/tools/pack_firmware.py (gen 5 partition + make-firmware).
#  KHÔNG nạp chip.
#
#  Chạy:  ./vendor/firmware/make_bin.sh
#         python3 vendor/tools/pack_firmware.py
# =====================================================================
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
exec python3 "$SCRIPT_DIR/../tools/pack_firmware.py" "$@"
