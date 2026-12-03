#!/usr/bin/env bash
# =====================================================================
#  Clean build for Offline_voice_control (Linux host)
#  Thay cho build.bat trên Ubuntu.
#
#  Chạy:  ./vendor/project_file/build.sh
#  Toolchain: export COMPILER_PATH=/path/to/riscv-nuclei-elf-gcc/bin
#  Nếu không set, script thử vài đường dẫn thường gặp rồi báo lỗi rõ.
# =====================================================================
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
export PROJECT_NAME="Offline_voice_control"
TOOLS_BIN="$SCRIPT_DIR/../sdk/tools/build-tools/bin"

# Ưu tiên env; fallback các vị trí hay gặp trên máy dev.
if [[ -z "${COMPILER_PATH:-}" ]]; then
  for candidate in \
    "$HOME/Documents/riscv-nuclei-elf-gcc-9.2.0/gcc_form_raissrc/bin" \
    "$HOME/riscv-nuclei-elf-gcc-9.2.0/gcc_form_raissrc/bin" \
    "/opt/riscv-nuclei-elf-gcc-9.2.0/gcc_form_raissrc/bin" \
    "/opt/riscv/bin"
  do
    if [[ -x "$candidate/riscv-nuclei-elf-gcc" ]]; then
      COMPILER_PATH="$candidate"
      break
    fi
  done
fi

if [[ -z "${COMPILER_PATH:-}" ]] || [[ ! -x "${COMPILER_PATH}/riscv-nuclei-elf-gcc" ]]; then
  echo "[build] ERROR: không tìm thấy riscv-nuclei-elf-gcc" >&2
  echo "[build]   export COMPILER_PATH=/path/to/gcc_form_raissrc/bin" >&2
  exit 1
fi

# Dùng GNU make hệ thống; chỉ thêm toolchain + tool phụ trợ SDK.
export PATH="${COMPILER_PATH}:${TOOLS_BIN}:${PATH}"

cd "$SCRIPT_DIR"

echo "[build] toolchain: $(command -v riscv-nuclei-elf-gcc)"
echo "[build] cleaning ..."
make clean

echo "[build] compiling ..."
make
rc=$?

if [[ "$rc" -eq 0 ]]; then
  echo "[build] DONE  ->  vendor/project_file/build/${PROJECT_NAME}.elf  &  vendor/firmware/user_code/[0]code.bin"
else
  echo "[build] FAILED (exit $rc)" >&2
fi

exit "$rc"
