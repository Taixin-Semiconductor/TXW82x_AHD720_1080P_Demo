# TXW82x AHD 720p/1080p 双摄示例

[English](README.md) | 简体中文

本仓库包含泰芯半导体 TXW82x SDK 和双摄示例，搭配一路 1080p MIPI 摄像头和一路 720p AHD 摄像头。两路均支持原分辨率录制、RTSP 图传和拍照，并支持录风者（Viidure）应用。

- **示例** `82xApp_AHD720_1080P_Demo`（`CUSTOMER_ID 13`）
- [简体中文更新日志](changlog.zh-CN.md) · [English changelog](changlog.md)

## 视频通道

| 输入 | 视频规格 | SD 卡录制格式 | 默认 RTSP 地址 |
| --- | --- | --- | --- |
| MIPI | 1080p，25 fps，H.264 纯 I 帧 | MP4，H.264 + AAC（8 kHz，16 位） | `rtsp://<device-ip>:554/h264?0` |
| AHD | 720p，25 fps，MJPEG | AVI，MJPEG + PCM | `rtsp://<device-ip>:554/webcam?ahd` |

在 RTSP 播放器中打开对应地址时，请将 `<device-ip>` 替换为设备的实际 IP 地址。

## 开发环境

请在 Windows 上使用[玄铁 CDK](https://www.xrvm.cn/soft-tools/tools/CDK)。本工程使用 Shell 脚本和 Windows 可执行程序构建并打包固件。

> **主机支持** — 玄铁 CDS 是独立的开发工具集。本版本尚未验证基于 CDS 的 Linux 构建流程。

文本文件使用 LF 换行符。CDK 工程文件、XML 文件和 Windows 脚本保留原有换行符。

## 快速开始

1. 在 Windows 上安装玄铁 CDK。
2. 在 CDK 中打开 [`txw82xApp.cdkproj`](project/txw82xApp/txw82xApp.cdkproj)，选择 `FLASH` 构建配置。
3. 检查 [`project_config.h`](project/txw82xApp/project_config.h)。工程默认将 `CUSTOMER_ID` 设为 `13`，启用双摄示例。该方案要求 CPU 时钟为 240 MHz、Flash 时钟为 80 MHz，SD 卡使用 4 位总线。
4. 根据实际硬件核对 [`config.cfg`](project/txw82xApp/config.cfg) 中的引脚分配。随附配置适用于配备双摄像头和 LCD 的 `NO.25-439` 学习板。
5. 在 CDK 中构建工程。`FLASH` 配置会在编译前运行 [`prebuild.sh`](project/txw82xApp/prebuild.sh)，编译后运行 [`BuildBIN.sh`](project/txw82xApp/BuildBIN.sh) 打包固件。

## 仓库结构

- `project/txw82xApp/` — 双摄示例应用、CDK 工程、开发板配置及打包脚本
- `sdk/` — TXW82x SDK 源码、头文件、驱动和中间件
- `libs/` — TXW82x 预编译库
- `csky/` — C-SKY 内核支持及运行时组件
- `ohos/` — OpenHarmony LiteOS-M 组件
- `tools/` — 栈分析工具和 ISP 调试配置

## 量产使用

产品量产前，请核对硬件配置，并替换示例中的默认凭据、私钥、证书及设备专用的默认设置。

## 相关链接

- [泰芯半导体官网](https://taixin-semi.com)
- [玄铁 CDK 与 CDS 开发工具](https://www.xrvm.cn/soft-tools/tools/CDK)

## 许可证

Copyright 2026 Taixin Semiconductor.

本项目采用 [Apache License 2.0](LICENSE) 许可证。第三方组件保留各自的版权及许可证声明。
