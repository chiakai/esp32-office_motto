# 建置與重現

0.5.5 的日常建置請依 [README](../README.md)。原始碼與字型已在儲存庫內。編輯 docs/sample.json 後建置會自動產生 data/config/default.json，亦可單獨執行 python scripts/sync_defaults.py。請同時重建韌體與 LittleFS 映像。0.5.4 升級只需 upload 即可更新韌體內的出廠設定，已儲存的設定維持原值。以下為歷次建置紀錄。

Phase 5 沿用 poc 與固定版本框架，使用內建 esp_http_server、mbedTLS 與 qrcode。pio run、pio run -t buildfs 後可執行 python scripts/package_poc.py。0.4.0 升級只寫 firmware，保留 LittleFS。Chrome 測試使用 node scripts/test_web.cjs，需可載入 playwright 及已安裝 Chrome。

Phase 4 新環境先安裝 requirements-dev.txt，再執行 `pio pkg install -e poc` 供 host 與 ESP32 共用 .pio/libdeps/poc/ArduinoJson 的 6.21.5。0.3.0 升級只需 upload，沿用既有字型及 default.json。uploadfs 會覆蓋兩個 JSON 槽。


Phase 2 以相同 poc environment 建置。燒錄後執行 `python scripts/test_render_device.py COM5`，按實際指定埠調整。測試會暫時切換 LCD 畫面，最後還原標語。封裝工具 `python scripts/package_poc.py` 自 0.2.0 起輸出至 artifacts/版本號/，保留 artifacts/poc 的 Phase 1 基線。

## 0.1.1-poc 實機補充

Arduino 2.0.14 在 0xe000 寫入 8192 bytes 的 boot_app0.bin。分割表保留該區間，PHY 初始化資料由 SDK 內建。LittleFS 使用名為 littlefs 的 data/spiffs 分割區，程式明確指定掛載標籤並停用自動格式化。記憶體檢查採 esp_spiram_get_size()，PSRAM heap 另列。

若整份 uploadfs 傳輸中斷，先核對設備、分割表和映像檔。**恢復會覆蓋整個 LittleFS，先備份並確認已取得該設備的寫入授權。** 本版可用 `python scripts/write_poc_fs.py COM5 --overwrite-littlefs`，依已授權的實際埠號替換 COM5。此工具僅適用本專案 0x310000 起始的 12 MiB 分割區。它將 .pio/build/poc/littlefs.bin 分成十二段，用 esptool 4.5.1 逐段校驗，再比對整個分割區。完成後執行 `python scripts/poc_status.py COM5`。請先關閉占用該埠的 Serial Monitor。

驗證環境：Windows、Python 3.14、PlatformIO Core 6.1.18、Zig 0.13.0（僅host）、fonttools 4.61.1。專案內 `.venv`、`.pio-core`、`.pio` 分別放開發工具、固定平台工具及產物，不需修改系統Python或既有PlatformIO版本。

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements-dev.txt
.\.venv\Scripts\python.exe scripts/test_host.py
.\.venv\Scripts\python.exe scripts/test_assets.py
.\.venv\Scripts\pio.exe run
.\.venv\Scripts\pio.exe run -t buildfs
```

預設 environment `poc`。平台 espressif32 6.5.0，Arduino-ESP32 2.0.14 (`3.20014.231204`)，Xtensa/RISC-V工具鏈8.4.0+2021r2-patch5，esptool4.5.1，TFT_eSPI2.5.43，FreeType2.13.3。framework內建FS/LittleFS為2.0.0。原始碼使用C++17；host assertions 強制啟用，避免 release build 把測試跳過。

產物 `.pio/build/poc/firmware.bin`、`bootloader.bin`、`partitions.bin`、`littlefs.bin`。`python scripts/package_poc.py` 複製至 `artifacts/poc/` 並產生SHA-256 manifest；本次交付已執行。Flash總容量16MiB，factory app offset0x10000/size0x300000，LittleFS offset0x310000/size0xC00000，沒有OTA。PlatformIO摘要的「3MB Flash」係 app最大大小，不是板子實體Flash；板型flash_size仍為16MB。

正常建置使用已附 `lib/FreeType` 與 `data/fonts/OfficeMottoCJK-Bold.ttf`。重製來源需網路、額外磁碟空間及數分鐘：

```powershell
.\.venv\Scripts\python.exe scripts/fetch_dependencies.py
.\.venv\Scripts\python.exe scripts/test_assets.py
```

下載依固定commit/tag與已記錄SHA-256驗證；字型以fonttools 4.61.1、固定700 weight及明確範圍產生。FONT_COVERAGE.json詳列缺字；不使用字型時不將完整TTF載入RAM。fetch會重新產生FreeType上游檔案，專案差異由configure_freetype.py重套。

硬體確認後才可調整 `POC_LCD_NEW_MODULE`（1為官方額外初始化，0為基本初始化），並重建。不可自行改GPIO、memory_type或把無觸控版本切為觸控版本。

## 燒錄（本次未執行）

需使用者明確指定設備與授權；不能假設連接埠。命令範式為 `pio run -e poc -t upload --upload-port <指定埠>`、`pio run -e poc -t uploadfs --upload-port <指定埠>`。**uploadfs會覆蓋LittleFS及可能的使用者設定，必須先備份；PoC尚無保留設定的升級遷移流程。**

## 限制

TFT_eSPI 的 parallel mode 不支援DMA，PoC採同步傳輸；觸控未啟用的編譯警告符合目標硬體。Arduino2.0.14上游uart函式有return警告，Zig首次建置runtime亦可能有dllexport警告，詳測試報告。實機量測後若渲染超出按鍵採樣預算，Phase2採SDD單一渲染worker與有界佇列；不得直接把PoC同步渲染當成正式即時性通過。
