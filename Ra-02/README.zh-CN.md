# Ra-01 & Ra-02 共用工程索引

[![English](https://img.shields.io/badge/English-README-green)](README.md)

Ra-01 与 Ra-02 的 SX1278 射频部分完全相同，共用同一套 STM32F103C8T6 工程；区别只在天线形式（Ra-02 为 IPEX 座）。为避免仓库里出现两份完全相同的代码，工程本体只保留在 [`Ra-01/`](../Ra-01/)，本目录是 Ra-02 的索引。

| 工程 | 频点 | 工程本体（唯一副本） |
| :--- | :--- | :------------------- |
| STM32F103C8T6-Demo | 435 MHz | [`Ra-01/STM32F103C8T6-Demo`](../Ra-01/STM32F103C8T6-Demo) |
| STM32F103C8T6-PingPong | 434 MHz | [`Ra-01/STM32F103C8T6-PingPong`](../Ra-01/STM32F103C8T6-PingPong) |
| STM32F103C8T6-LedControl | 470.5 MHz | [`Ra-01/STM32F103C8T6-LedControl`](../Ra-01/STM32F103C8T6-LedControl) |
| STM32F103C8T6-CubeMX-PingPong | 470 MHz | [`Ra-01/STM32F103C8T6-CubeMX-PingPong`](../Ra-01/STM32F103C8T6-CubeMX-PingPong) |
| STM32F103C8T6-OLED-Temp-RH | 470.5 MHz | [`Ra-01/STM32F103C8T6-OLED-Temp-RH`](../Ra-01/STM32F103C8T6-OLED-Temp-RH) |
