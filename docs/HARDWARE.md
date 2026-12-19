# 硬體相容性分析

0.1.4 實測修正。按鍵在右使用 index 1，在左使用 index 3。使用者確認兩方向、紅藍白條、亮度變化正常，兩鍵皆為低有效。電池供電及 PWM 波形待驗證。以下原始候選值僅供追溯。

2026-12-19 更新。COM5 已識別 ESP32-S3 v0.2，esptool 偵測 16 MiB Flash。韌體讀到 8,388,608 bytes PSRAM，開機時 heap 為 8,386,295 bytes。兩者差異說明不能以 heap 大小判斷實體容量。下表保留初次文件審查基線，最新實測進度見 TEST_REPORT.md。

目標僅 LILYGO T-Display-S3 **無觸控版**。官方來源 commit `1cc41eb1c76b2f3215130a3dd64e7138ce00b482`，摘錄檔案與雜湊存於 docs/upstream、dependencies.lock.json。未連接或辨識任何實體設備，以下為文件確認，非硬體驗收。

| 項目 | 官方資料與 PoC 設定 | 實機狀態 |
|---|---|---|
| MCU | ESP32-S3R8，240 MHz | NOT RUN |
| Flash | 16 MB，QIO 80 MHz | 開機檢查容量；NOT RUN |
| PSRAM | 8 MB OPI，qio_opi | 開機檢查容量與 framebuffer 分配；NOT RUN |
| LCD | ST7789，原生170×320，8-bit parallel | NOT RUN |
| 控制腳 | CS6/DC7/RST5/WR8/RD9 | NOT RUN |
| D0–D7 | 39/40/41/42/45/46/47/48 | NOT RUN |
| 背光 | GPIO38，高電位；LEDC 5kHz/8-bit/channel0 | 頻率及極性待量測 |
| 供電 | GPIO15 HIGH；官方初始化供電使能 | USB/電池均待量測 |
| 按鍵 | GPIO14、GPIO0；INPUT_PULLUP，預期 active low | 極性、防彈跳待量測 |
| 方向 | 應用0°候選 index3；180°候選 index1 | 需確認0°按鍵在右 |

官方 pin_config 的 BUTTON_1 名稱為 GPIO0，與本專案邏輯 B1 命名不同。硬體常數依 SRS：0° B1=14/B2=0，180°全功能對換。不得直接套用官方按鍵名稱。GPIO0 上電按住會影響 bootloader strapping。

官方 tft 範例提供 LCD_MODULE_CMD_1 額外初始化，表示有不同面板版本。PoC 預設 `POC_LCD_NEW_MODULE=1`；若實體為舊模組，依畫面及官方板型確認後設為0並重建。睡眠退出120ms等待僅發生於初始化，loop 沒有長 delay。

TFT_eSPI 2.5.43 採 Setup206 同一 GPIO/offset/inversion/RGB 設定，使用 pushImage 傳輸已完成的 PSRAM RGB565 frame。LCD 色序、byte swap、offset 與兩個 rotation 均以 Serial 診斷驗證，不以成功編譯當作顯示通過。

來源：[官方硬體表](https://github.com/Xinyuan-LilyGO/T-Display-S3)、[固定板型](https://github.com/Xinyuan-LilyGO/T-Display-S3/blob/1cc41eb1c76b2f3215130a3dd64e7138ce00b482/boards/lilygo-t-display-s3.json)、[固定範例與模組初始化](https://github.com/Xinyuan-LilyGO/T-Display-S3/blob/1cc41eb1c76b2f3215130a3dd64e7138ce00b482/examples/tft/tft.ino)、[固定腳位](https://github.com/Xinyuan-LilyGO/T-Display-S3/blob/1cc41eb1c76b2f3215130a3dd64e7138ce00b482/examples/tft/pin_config.h)。
