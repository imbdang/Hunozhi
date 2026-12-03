# CI13162 — firmware nền cho demo trợ lý giọng nói

Project gốc tách từ firmware sản phẩm `ci13162_voice_offline` (nhánh
`imbdang/dev/sdk3-algorithm`), bỏ các tính năng riêng của sản phẩm. Chip nghe
từ đánh thức offline, báo `CMD_WAKE` lên chip Wi-Fi qua UART0 và phát câu trả
lời đánh thức.

Tính năng mới duy nhất: phát MP3 kéo từ chip Wi-Fi qua UART0
(`user/application/main_task/process_data/audio/`). Chip Wi-Fi gửi
`CMD_AUDIO_START` 30 `[size u32 LE]`; chip gửi `CMD_AUDIO_REQ` 31 `[n u16 LE]`
(1..1024), chip Wi-Fi trả đúng n byte thô, không khung JSON; hết file và phát
xong thì chip gửi `CMD_AUDIO_END` 32 `[]`. File: MPEG-2 Layer III, 16 kHz, mono,
CBR, không ID3/Xing.

## Cấu trúc

| Đường dẫn | Nội dung |
|---|---|
| `user/app_config.h` | File cấu hình duy nhất (`LOG_ENABLE`, `APP_MIC_STREAM_ENABLE`, gain mic, VAD, âm lượng) |
| `user/main.c` | Khởi động phần cứng, tạo init task |
| `user/application/` | `task_list.c` + task `main_task/` (FSM idle/serving, lệnh UART) và `uart_rx_task/`; `defines/` chứa ID lệnh |
| `user/middleware/` | Driver: `m_asr` (engine ASR, log VAD), `m_uart` (UART0, log PA2), `m_volume` (âm lượng + NV) |
| `user/hardware/` | Bring-up chip, codec mic (gain cố định, HPF) |
| `user/third_party/` | `cJSON`, `debugger` (log `DBG_*`) |
| `vendor/sdk/` | SDK Chipintelli 3.0.9 (có `glue/` nối SDK với app) |
| `vendor/project_file/` | `makefile`, `source_file.prj`, `ci13lc.lds`, `build.sh` / `build.bat` |
| `vendor/firmware/` | Model ASR/DNN, voice, cmd_info, `config.ini` |
| `vendor/tools/` | `pack_firmware.py` (đóng gói), `check_flash.py` (makefile gọi), `mic_capture.py` (thu mic qua PA2) |

## Build trên Ubuntu

```bash
bash vendor/project_file/build.sh
```

- Toolchain: `riscv-nuclei-elf-gcc` 9.2.0. Script tự tìm ở
  `~/Documents/riscv-nuclei-elf-gcc-9.2.0/gcc_form_raissrc/bin`; chỗ khác thì
  `export COMPILER_PATH=/path/to/bin`.
- Kết quả: `vendor/project_file/build/Offline_voice_control.elf` và
  `vendor/firmware/user_code/[0]code.bin`.
- `vendor/sdk/libs/linux/` là bản đã sửa: `libasr.a`, `libasr_cwsl.a` của hãng
  cho Linux chứa 13–14 object cũ (2024) trùng với `ci13lc_nn_cbb.o`, gây
  "multiple definition". Đã xóa các object đó; danh sách object giờ bằng đúng
  bản Windows trong `vendor/sdk/libs/`.
- Đóng gói firmware đầy đủ: `python3 vendor/tools/pack_firmware.py`.

## Giữ lại

- Khởi động, engine ASR, prompt player, gain mic/VAD/HPF như bản gốc.
- Từ đánh thức: FSM idle → serving, phát câu `RESP_WAKE_1`, gửi
  `{"cmd":22,"data":[id]}`, hết 15 s (`EXIT_WAKEUP_TIME`) thì phát
  `<inactivate>` và về idle. Lúc serving, câu không phải từ đánh thức bị bỏ qua.
- UART0 JSON: `CMD_RESET` 0, `CMD_VER` 3, `CMD_VOLUME` 8, `CMD_VOLUME_INFO` 9,
  `CMD_VOLUME_GET` 11, `CMD_WAKE` 22, `CMD_LOG` 205.
- Âm lượng 1..7, tắt/bật tiếng, lưu NV.
- Log `LOG_ENABLE` ra PA2, thu mic `APP_MIC_STREAM_ENABLE` (921600 baud).

## Đã bỏ

- Tự học lệnh CWSL (`m_cwsl`, `m_rescore`, `main_cwsl`), link `libasr.a` thay
  cho `libasr_cwsl.a` + `libcwsl.a`.
- Lệnh thoại khác từ đánh thức (âm lượng, ngữ cảnh, nhà thông minh) và các
  lệnh UART 4, 5, 6, 10, 12, 13.
- Chọn câu trả lời / giọng (15–18), ngưỡng (19, 20), ghi voice (21), beep (200).
- Tool `cwsl_uart_web.py`, `test_cwsl_guard_elf.py`, `import_voices.py`.

Model và voice trong `vendor/firmware/` giữ nguyên: model vẫn có các lệnh cũ,
firmware chỉ bỏ qua chúng.
