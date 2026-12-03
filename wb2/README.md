# wb2: firmware nền cho Ai-WB2-12F (BL602)

Đây là bản rút gọn từ firmware VOICEBOX (`ai-wb2-2026/smarthome_devices`). Bản này chỉ giữ lại phần cần thiết và sắp xếp lại thư mục; chức năng thêm mới duy nhất là phát thử một file MP3 (`audio_task`). Chỉ hỗ trợ một board là VOICEBOX HW V2.

## Cấu trúc

```
user/                      code của project
  main.c, app_config.h     boot và cấu hình chung (file cấu hình duy nhất)
  application/             task_list.c/.h liệt kê các task ứng dụng
    main_task/             vòng lặp state machine Wi-Fi/MQTT, HTTP client, feed WDT
    msg_task/              hàng đợi bản tin BLE/MQTT, giải mã AES, gọi xử lý lệnh
      process_data/        handler cho từng lệnh MQTT/BLE, app_volume
    button_task/           quét nút bấm, app_button (tăng/giảm âm lượng, giữ nút để vào config)
    audio_task/            tải MP3 qua HTTP vào RAM rồi cấp cho CI13162 qua UART (lệnh 30, 31, 32)
    defines/               enum lệnh (commands.h), kiểu dữ liệu chung
  middleware/              driver và dịch vụ m_<tên>:
                           ble, ci13162, database, event_driven, http, led_stt, mqtt, wifi
  hardware/                chân GPIO, LED, nút bấm, cấu hình UART của CI13162
  third_party/             aes (kèm base64), huytv_button, debugger (macro os_trace)
vendor/                    phần build
  Makefile, proj_config.mk cấu hình build của SDK
  Flash_Partition_table/   03-partition_cfg_2M-OTA.toml (giữ nguyên layout)
  build_out/               kết quả build (sinh ra khi build)
```

Mỗi thư mục `application`, `middleware`, `hardware`, `third_party` trong `user/` có một `bouffalo.mk` và tạo thành một component. Riêng `user/bouffalo.mk` build `main.c`.

## Build

```
cd vendor
export BL60X_SDK_PATH=~/Project/Ai-Thinker-WB2 CONFIG_CHIP_NAME=BL602
make clean && make -j12
```

Kết quả build là `vendor/build_out/xiaozhi_wb2.bin`. Nếu sửa `CPPFLAGS` thì phải chạy lại `make clean`.

## Nạp firmware

Chạy trong `vendor/`, giống README của bản gốc:

```
make flash b=921600
```

Lệnh `make flash` của SDK dùng file `tools/flash_tool/chips/bl602/partition/partition_cfg_2M.toml` trong SDK. File này giống hệt `vendor/Flash_Partition_table/03-partition_cfg_2M-OTA.toml` của project.

Log được xuất ra UART0 TX GPIO16, baud 115200.

## Phần đã giữ

- Device ID, easyflash và database (giữ nguyên key và layout).
- Phần cứng:
  - UART1 tới CI13162: TX GPIO4, RX GPIO3, 115200 baud.
  - Nguồn của chip CI13162: GPIO17.
  - LED: GPIO2.
  - Nút bấm: IO21 (tăng âm lượng), IO20 (chức năng), IO0 (giảm âm lượng).
- Giữ nút chức năng để vào smart config hoặc AP config. LED báo trạng thái như bản gốc.
- Kết nối: BLE slave, smart config, AP config, Wi-Fi STA.
- MQTT qua TCP thường (không TLS):
  - Lệnh MQTT 35, 36, 105, 123, 128, 132, 151, 225, 226, 322, 990.
  - Lệnh BLE config 1 và 3.
- Giao tiếp UART với CI13162:
  - Lệnh 0, 3, 8, 9, 11, 22.
  - Thêm mới: lệnh 30, 31, 32 để phát file MP3 lấy từ `AUDIO_SERVER` trong `app_config.h` (khi có IP lần đầu sau mỗi lần boot, và mỗi lần nhấn nhả nút chức năng).
  - Lỗi được báo lên MQTT bằng lệnh 299.
- Thư viện: cJSON (của SDK), AES, thư viện nút bấm.

## Phần đã bỏ

- TLS.
- Toàn bộ OTA, kể cả OTA cho CI13162 (lệnh 134).
- CWSL, scene, chọn giọng, beep/buzz, quạt.
- Các loại thiết bị khác, HW V1, macro `VOICEBOX_HW`.
- Beacon BLE, host test và mock.

## Broker MQTT

Địa chỉ broker không được cấu hình cứng trong firmware. Host, port, user và pass của broker lấy từ một trong ba nguồn:

- Info server qua HTTP, cấu hình bằng `WEB_SERVER` và `WEB_PORT` trong `app_config.h`.
- Lệnh MQTT 990.
- Bước 2 của BLE config.

Các giá trị này được lưu trong flash với key `mqtt_info`. Firmware luôn kết nối broker bằng `MQTT_TRANSPORT_OVER_TCP` tới host và port đó, vì vậy broker phải mở cổng TCP thường (ví dụ 1883).
