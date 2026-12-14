# TXW82x AHD 720p/1080p Demo

English | [简体中文](README.zh-CN.md)

This repository contains the Taixin Semiconductor TXW82x SDK and a dual-camera demo that pairs a 1080p MIPI camera with a 720p AHD camera. Both channels support recording, RTSP streaming and snapshots at their native resolutions. The demo also supports the Viidure app.

- **Demo** `82xApp_AHD720_1080P_Demo` (`CUSTOMER_ID 13`)
- [English changelog](changlog.md) · [简体中文更新日志](changlog.zh-CN.md)

## Camera channels

| Input | Video | SD card recording | Default RTSP URL |
| --- | --- | --- | --- |
| MIPI | 1080p at 25 fps, I-frame-only H.264 | MP4 with H.264 and AAC (8 kHz, 16-bit) | `rtsp://<device-ip>:554/h264?0` |
| AHD | 720p at 25 fps, MJPEG | AVI with MJPEG and PCM | `rtsp://<device-ip>:554/webcam?ahd` |

Replace `<device-ip>` with the device's IP address in your RTSP player.

## Development environment

Use [XuanTie CDK](https://www.xrvm.cn/soft-tools/tools/CDK) on Windows. The supplied project uses shell scripts and Windows executables to build and package the firmware.

> **Host support** — XuanTie CDS is a separate toolset. A Linux build using CDS has not been verified for this release.

Text files use LF line endings. CDK project files, XML files and Windows scripts retain their original line endings.

## Getting started

1. Install XuanTie CDK on Windows.
2. Open [`txw82xApp.cdkproj`](project/txw82xApp/txw82xApp.cdkproj) in CDK and select the `FLASH` configuration.
3. Review [`project_config.h`](project/txw82xApp/project_config.h). The dual-camera demo is selected by default with `CUSTOMER_ID` set to `13`. It requires a 240 MHz CPU clock, an 80 MHz flash clock and a 4-bit SD bus.
4. Check the pin assignments in [`config.cfg`](project/txw82xApp/config.cfg) against your board. The supplied configuration targets development board `NO.25-439` with two cameras and an LCD.
5. Build the project in CDK. The `FLASH` configuration runs [`prebuild.sh`](project/txw82xApp/prebuild.sh) before compilation and [`BuildBIN.sh`](project/txw82xApp/BuildBIN.sh) afterward to package the firmware.

## Repository layout

- `project/txw82xApp/` — Demo application, CDK project, board configuration and packaging scripts
- `sdk/` — TXW82x SDK sources, headers, drivers and middleware
- `libs/` — Prebuilt TXW82x libraries
- `csky/` — C-SKY core support and runtime components
- `ohos/` — OpenHarmony LiteOS-M components
- `tools/` — Stack analysis utility and ISP tuning configuration

## Production use

Before shipping, verify the board configuration and replace any demo credentials, private keys, certificates and device-specific defaults.

## Links

- [Taixin Semiconductor](https://taixin-semi.com)
- [XuanTie CDK and CDS development tools](https://www.xrvm.cn/soft-tools/tools/CDK)

## License

Copyright 2026 Taixin Semiconductor.

Licensed under the [Apache License 2.0](LICENSE). Third-party components retain their respective copyright and license notices.
