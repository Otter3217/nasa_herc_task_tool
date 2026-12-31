# nasa_herc_task_tool — Task Tool Firmware

## What It Does

Displays a greeting and two touch switches using LVGL 8.

## Hardware Required

- ESP32-S3-Touch-LCD-3.5 without enclosure, or ESP32-S3-Touch-LCD-3.5-C with enclosure.
- A USB data cable; OV5640 camera or equivelant; microSD card; SA868S-VHF radio module.

## How to Run

1. Follow the [development environment](../../../../README.md#development-environment) to install Arduino-ESP32 and make the [bundled libraries](../../libraries/) available in your sketchbook's `libraries` directory.
2. Select **ESP32S3 Dev Module**, Flash **16MB**, PSRAM **OPI PSRAM**, and the remaining board options.
3. Open `nasa_herc_task_tool.ino` and upload. Set the serial monitor to **115200 baud**.

## Expected Result

The screen shows the HPRC logo and the UI responds to touch.

## Troubleshooting

Use the bundled LVGL 8.4 library and this sketch's `lv_conf.h`. Its APIs are not interchangeable with LVGL 9.
