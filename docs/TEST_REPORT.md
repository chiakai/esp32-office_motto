# esp32-office_motto TEST_REPORT

## 0.5.5 — 2026-12-19

Windows 主機。python scripts/test_host.py 通過 TC-P58 出廠資料提交、復原及 25 組 FreeType 渲染，TC-P53 模擬 HTTP 恢復原廠，及既有回歸測試。第一次測試替身的 ESP_OK 定義與 SDK 不符，修正為 0 後通過。python scripts/test_assets.py 四項通過。node scripts/test_web.cjs Chrome 模擬 360、1280 px 通過。

pio run、pio run -t buildfs、python scripts/package_poc.py 通過。核對韌體內嵌資料與 data/config/default.json 均與 docs/sample.json 相同。[產物清單](../artifacts/0.5.5/manifest.json)。未執行 upload、uploadfs 或實機恢復原廠，首次開機時間與實際輪播待驗。

## 0.5.4 — 2026-12-19

COM5 無觸控 T-Display-S3。python scripts/test_host.py 通過 TC-003/004/016 主機部分，涵蓋 B1 上一組、B2 下一組、單組、首尾循環、停用跳過、方向對換與輪播計時。python scripts/test_assets.py 四項及 node scripts/test_web.cjs 的 360、1280 px 模擬 API 測試通過。

pio run、pio run -t buildfs、pio run -t upload --upload-port COM5、python scripts/package_poc.py 成功。[產物](../artifacts/0.5.4/manifest.json)。未 uploadfs。開機 stage=ready，第一組、0°、亮度 90%、輪播關閉，首畫面 2760 ms。實體按鍵尚未測試，COM6 未更新。

## 0.5.3 — 2026-12-19

Windows、COM5 無觸控 T-Display-S3。pio run、pio run -t buildfs、pio run -t upload --upload-port COM5、python scripts/package_poc.py 成功。[產物](../artifacts/0.5.3/manifest.json)。韌體寫入 1042832 bytes，校驗成功，未 uploadfs。讀回亮度 100%，升級前即時值未量測。

- PASS。python scripts/test_host.py，TC-P30、P40、P50、P57 及既有回歸。首次壓力樣本未達指定檔案大小，改為每行 256 bytes 並含跳脫後，50 組 150 行共 51470 bytes 在記憶體後端提交及復原，51 組拒絕。測試包含反向 B2 單點、長按循環、Help 字型與 SSID 跳脫、最長 IPv4 網址。python scripts/test_assets.py 四項通過。
- PASS。node scripts/test_web.cjs，Chrome 模擬 API，360 與 1280 px 核對操作表、50 組隱藏新增、49 組恢復、切換顯示保留草稿。
- 部分實測。AP 192.168.4.1，首次畫面 1768 ms，HTTP home 200、unauthorized 401。USB h 與 w 一起送出時 Help 5/5 耗時 547403 µs，超過 500 ms 目標。再次開啟 104966 µs，重啟後單獨送 h 首次開啟 153742 µs。未確認超時原因，不宣告完整效能通過。
- NOT RUN。實體 B2 操作、手機掃 AP/STA 碼、STA 斷線回退、50 組實機寫入與復原、完整長測。

## 0.5.2 — 2026-12-19

COM5 無觸控 T-Display-S3。pio run、pio run -t buildfs、pio run -t upload --upload-port COM5 成功並比對韌體，未 uploadfs。[產物](../artifacts/0.5.2/manifest.json)。板端單次記錄 SPLASH first_ms=1301 held_ms=3012 white_ms=1002 motto_start_ms=5345 ap_open=1。stage=white 後 stage=ready，page=1、亮度 30%、方向 0°。HTTP home 200、unauthorized 401。

python scripts/test_assets.py 四項及 node scripts/test_web.cjs 模擬 360、1280 px 通過。python scripts/test_host.py 通過含 TC-P56 模擬憑證的預設登入、換密碼、原密碼失效與重新登入。TC-P54 主機渲染英文 308×57，垂直字級 68 px，中文 27 px，檢查兩行置中、各段顏色和兩段計時邊界。[主機渲染](startup.png)。未目視 LCD 或驗證手機登入、改密碼跨重啟。非整機驗收。

## 0.5.1 — 2026-12-19

COM5 無觸控 T-Display-S3，沿用 0.5.0 環境。python scripts/test_host.py 通過 TC-P54 兩行 99 px 及 2999/3000 ms 邊界、TC-P55 設定與舊 AP 密碼忽略、既有回歸。python scripts/test_assets.py 四項、node scripts/test_web.cjs 兩種寬度通過。
pio run、pio run -t buildfs、pio run -t upload --upload-port COM5 成功，韌體寫入校驗成功，未 uploadfs。[產物](../artifacts/0.5.1/manifest.json)。

COM5 單次量測 SPLASH first_ms=1331 held_ms=3007 motto_start_ms=4338 ap_open=1。進入 page=1、rotation=0、brightness=30、saved=1。NET AP 192.168.4.1，驅動查核 WIFI_AUTH_OPEN，loopback HTTP home 200、unauthorized 401。待驗 TC-P54 目視、TC-P55 手機及 STA 失聯備援 AP、重新排序與多次冷啟動，尚未完整硬體驗收。

## Phase 5 0.5.0 — 2026-12-19

Codex，Windows，COM5 無觸控 T-Display-S3，16 MiB Flash / 8 MiB PSRAM。沿用固定依賴與 TTF 子集，非 Git 工作區。[產物雜湊](../artifacts/0.5.0/manifest.json)及 [COM5 節錄](test-evidence/phase5.txt)。

- PASS。python scripts/test_host.py，TC-P50、P53、TC-062 預覽隔離與既有排版、按鍵、雙槽測試。初版無 IP 的置中文字測試誤要求保留 QR 全寬，修正斷線畫面的測試範圍後通過。python scripts/test_assets.py 四項通過。
- PASS。node scripts/test_web.cjs，Chrome 360、1280 px 模擬 API，TC-P51 涵蓋 TC-051–054、061 的 UI 部分。TC-P53 測試使用模擬 HTTP、憑證與網路，未代替真機登入。
- PASS。pio run、pio run -t buildfs、pio run -t upload --upload-port COM5。修正 HTTPD 型別與網頁連結符號後成功。RAM 49300 bytes，程式 1040497 bytes，firmware.bin 1040864 bytes。未 uploadfs。升級後讀到 0°、亮度 30%、輪播關閉。前次報告記載 100%，未核對升級前一刻的亮度，故未判定此項遷移驗收。
- 部分實測。開機首畫面 1406 ms，AP 192.168.4.1。TC-P52 loopback GET / 200、未授權 PUT 401。USB h 切換 Help 5/5 耗時 100553 µs，無 QR 錯誤回報。
- 待驗。手機掃碼與文字目視、實際 Wi-Fi 登入及管理、STA DHCP 與失聯回退、密碼修改、重設、實際電源中斷、長測及完整效能統計。未消耗首次憑證，未宣告整機驗收。

## Phase 4 實機紀錄 — 2026-12-19

Codex，Windows，COM5 無觸控 T-Display-S3，16 MiB Flash / 8 MiB PSRAM。0.4.0，非 Git 工作區。[產物雜湊](../artifacts/0.4.0/manifest.json)及 [COM5 節錄](test-evidence/phase4.txt)。啟動初始 STATE 為尚未載入的零值，請以 ready 為準。

- PASS。python scripts/test_host.py 通過 TC-P40、按鍵時序、Help、渲染與快取回歸。python scripts/test_assets.py 四項通過。TC-P40 採記憶體後端模擬。
- PASS。pio run、pio run -t buildfs、pio run -t upload --upload-port COM5。RAM 23568 bytes，程式 517929 bytes，firmware.bin 518288 bytes。未 uploadfs。首次 PowerShell 過濾輸出的命令回傳 1，PlatformIO 顯示 SUCCESS，後續 upload 建置及校驗 exit 0。
- TC-P41 PASS。升級後 0°、100%、輪播關閉。br 改 180°、30%，esptool RTS 重置後仍為 180°、30%、saved=1。bbbn 還原並重置，確認 0°、100%、輪播關閉、page=1、saved=1。最後首畫面 1287 ms。舊值與出廠值相同，未獨立驗證非預設舊值遷移。
- NOT RUN。TC-042 逐階段實際斷電、Flash 滿載、TC-067 輪播開關跨重啟、Web 匯入匯出與認證、168 小時長測。初始憑證提供留至 Phase 5。未宣告原子性或整機驗收。

變更包含 platformio.ini、include/ConfigurationManager.h、StorageManager.h、DeviceStorage.h、SystemManager.h、Version.h、src/SystemManager.cpp、test/config_cases.h、host_tests.cpp、scripts/test_host.py、README、SDD、BUILD、API、USER_GUIDE、TEST、TEST_REPORT、Serial 紀錄及 artifacts/0.4.0。

## Phase 3 實機紀錄 — 2026-12-19

Codex 與使用者，Windows、COM5、無觸控 T-Display-S3、16 MiB Flash / 8 MiB PSRAM。版本 0.3.0，非 Git 工作區。[產物及來源雜湊](../artifacts/0.3.0/manifest.json) · [Serial 節錄](test-evidence/phase3.txt)

- PASS。python scripts/test_host.py 通過 TC-P30、TC-031/032/055–058/065/068 H、既有排版與快取測試。四頁 Help 最大基準字級依序為 42、48、44、39 px。python scripts/test_assets.py 四項通過。
- PASS。pio run、pio run -t buildfs、pio run -t upload --upload-port COM5 成功。RAM 23048 bytes、Flash 499201 bytes、firmware.bin 499568 bytes。保留板上原字型，未 uploadfs。
- 初次操作未如預期，開機時間數值改變，三頁模式未保留。原因未確認。記錄到輪播開啟及亮度 30、60、90、100。修正後的預設頁 ID 為 1，與診斷代號 3 分開。
- TC-P31 D 重測 PASS。保持連線送 d 後記錄 1→2→3→1→2。使用者長按 B1 進入 Help 1，連續多次狀態為 page=2 help=1 slide=1，B2 單點至 Help 2，長按回到原頁 2，之後輪播 3→1→2。B1 雙擊後 slide=0 saved=1。使用者確認畫面。最後送 t，page=1 help=0 rotation=0 brightness=100 slide=0 saved=1。
- 尚未逐項完成實機反向鍵表、Help 3/4 與端點、手動換頁計時、各設定斷電持久化及長測。上次重啟成因仍未釐清。完整 JSON 交易、Web 與網路待後續階段。

變更含 include/Controls.h、SystemManager.h、Version.h，src/SystemManager.cpp，test/control_cases.h、host_tests.cpp，scripts/test_render_device.py、README、SDD、TEST、USER_GUIDE、TEST_REPORT、Serial 紀錄及 artifacts/0.3.0。

## Phase 2 實機紀錄 — 2026-12-19

Codex，Windows，COM5 同一台無觸控 T-Display-S3，16 MiB Flash / 8 MiB PSRAM。0.2.0，無 Git commit。[封裝與 SHA-256](../artifacts/0.2.0/manifest.json)及 [Serial 原始紀錄](test-evidence/phase2.txt)。

| TC-P21，交替各 10 次 | 中位數 ms | 最大 ms |
|---|---:|---:|
| 單行繁簡英文數字標點 | 247.952 | 285.080 |
| 雙行含負 bearing | 185.501 | 213.440 |
| 預設三行 | 198.352 | 198.382 |

TC-P21 PASS。從開始排版至 LCD 傳輸結束，不含排隊時間。燒錄重置後首畫面 1178 ms，僅一次。TC-P22 PASS，24 筆中 5 筆完成，19 筆 BUSY，接著 t 成功，末次 hits 168、evictions 437。worker 最低剩餘堆疊 13,020 bytes。測試期間 uptime 由 32094 增至 40148 ms，未見重啟。無法據此排除 Phase 1 非預期重啟或長期洩漏。

scripts/test_host.py（TC-005–011 H、013 H、P01、P20）、scripts/test_assets.py 四項、pio run、pio run -t buildfs、pio run -t upload --upload-port COM5 均成功。靜態 RAM 22,840 bytes，程式 488,813 bytes，firmware.bin 489,184 bytes。新建 LittleFS 只封裝，板上沿用 Phase 1 已驗證的相同資源，未重刷。十次冷啟動、168h、所有頁面目視、TC-059/062 Web 部分均未執行。無完整產品驗收。

變更含 include/FontManager.h、SystemManager.h、Version.h，src/FontManager.cpp、SystemManager.cpp、main.cpp，test/host_tests.cpp，scripts/test_render_device.py、package_poc.py，README、SDD、TEST、BUILD、USER_GUIDE、TEST_REPORT、實測紀錄及版本產物。

## Phase 1 實機紀錄 — 2026-12-19

執行者 Codex，使用者指定 COM5 並授權 upload、uploadfs。目標為無觸控 T-Display-S3。ESP32-S3 rev 0.2，Flash 16 MiB，PSRAM 8 MiB。原始 0.1.0 報告與測試輸出保留在下方。

- TC-P00/P01、TC-005–011 H、TC-013 H 通過。執行 scripts/test_assets.py 和 scripts/test_host.py，pio run、pio run -t buildfs 成功。
- 0.1.1-poc 修正 LittleFS 掛載標籤及 PSRAM 容量檢查，移除與 boot_app0.bin 重疊的 phy_init。pio run -t upload --upload-port COM5 成功，首次 uploadfs 在傳輸途中失敗。韌體回報 stage=mount，未自動格式化。
- 建置目錄中斷後已無映像檔，恢復採用先前 artifacts/poc/littlefs.bin，SHA-256 為 4a88ab8033a18abfdb2f77b8fe9be5712ecb51e7c11903c754b417f2ad4c6a70。mklittlefs 列出預期三個檔案，解包工具未匯出大字型。scripts/write_poc_fs.py 分段寫入，esptool verify_flash 確認 0x310000 起始 12,582,912 bytes 整體 digest matched。
- 0.1.1-poc 在恢復字型後出現 loopTask stack overflow 並反覆重啟。0.1.2-poc 將 loopTask 堆疊調為 32 KiB，加入最低剩餘量測。初次下載連線未成功。

- 手動進入下載模式後使用 esptool --before no_reset write_flash 0x10000 更新應用程式。0.1.2-poc 的 487,280 bytes 經獨立 verify_flash 比對相符。編譯靜態 RAM 20,496 bytes，程式 Flash 486,909 bytes。第一次重置後使用者回報黑屏或異常，COM5 仍可在不重置下連到 ROM 下載程式。
- 本次變更包含 src/main.cpp、src/SystemManager.cpp、include/SystemManager.h、include/Version.h、partitions/partitions.csv、scripts/ 下的診斷、分段寫入、資源測試及封裝工具、artifacts/poc 與 BUILD、HARDWARE、USER_GUIDE、TEST、TEST_REPORT。

## COM5 結果與量測

0.1.2 已能完成渲染，首畫面 38,405 ms，量測字框耗時 37,159,720 µs。0.1.3 新增 128 KiB PSRAM 串流快取，首畫面降至 4,640 ms，兩版皆未達 3 秒。使用者確認原 driver index 3 按鍵在右時上下倒置。0.1.4 改用 index 1，並將光柵化延後到完成字級搜尋後。

| 0.1.4-poc | 排版 µs | 光柵 µs | LCD 與背光 µs | 合計 ms | 首畫面 ms |
|---|---:|---:|---:|---:|---:|
| 燒錄重置後 | 115513 | 110118 | 28059 | 253.690 | 1157 |
| 操作測試後讀到的另一次啟動 | 115498 | 110105 | 28067 | 253.670 | 1155 |

首次讀值見 [COM5 log](test-evidence/com5-014.txt)。兩次最低堆疊餘量 13,100 bytes。第二次查詢有新的 memory、mount 階段和不同的開機計時，表示中間曾重啟，原因未確認。兩筆為 MCU 計時，僅預設頁，未完成十次冷啟動、1–3 行代表頁及 168h 穩定度驗收。

- TC-012 D 及 TC-013 D 通過。LittleFS TTF 經 FreeType 產生三行標語，使用者確認白底、前兩行藍、末行紅，色條左紅中藍右白。
- TC-001、TC-P02 部分通過。按鍵在右時正向，r/n 旋轉與復原、四次 b 亮度循環由使用者目視確認。GPIO14/0 閒置為 1/1，取樣約 0.99、9.76 秒為 0/1，44.91 秒為 1/0，46.75 秒恢復 1/1。未驗證正式按鍵事件、電池供電或以儀器量測 PWM 波形。
- TC-P03 已驗證 ready 可重讀、掛載失敗可查詢。USB 剛接上時舊 log 可能不完整，應以完整的 ready 及 boot 兩行為準。
- 最終 pio run、pio run -t upload --upload-port COM5 通過。靜態 RAM 20,760 bytes，程式 Flash 487,401 bytes，firmware.bin 487,760 bytes。artifacts/poc/manifest.json 對應 0.1.4。其他變更含 HardwareConfig、FontManager、TextLayoutEngine、SDD 與 README。尚未完成整機驗收。

## 2026-12-18 歷史基線 0.1.0-poc

執行者：Codex。環境：Windows / Python3.14 / PlatformIO6.1.18 / Zig0.13.0。版本0.1.0-poc；起始目錄非Git repository，commit為N/A，未自行建立Git紀錄；產物與原始碼SHA-256見 `../artifacts/poc/manifest.json`。命令輸出封存於 `test-evidence/`（PowerShell將unittest的stderr標成NativeCommandError，但原程式exit code為0且4 tests OK）。依賴與字型來源見 dependencies.lock.json、FONT.md。板型目標為無觸控T-Display-S3，**沒有指定或連接實機，未執行燒錄；實際Flash/PSRAM未量測**。

| 案例/命令 | 結果 | 證據及範圍 |
|---|---|---|
| TC-P00/P01：`python scripts/test_assets.py` | PASS，4 tests | partition對齊/重疊/16MiB上限、SHA-256、預設JSON、TTF glyf及繁簡/Help文字涵蓋、data容量 |
| TC-005–011 H：`python scripts/test_host.py` | PASS | 同一production C++及FreeType；1/2/3行、首行40%、單行50px及縮小、負bearing、繁簡英文標點、置中與margin、每一更大size不可行、buffer guard |
| TC-013 H | PASS | 紅0x8064/藍0x01F3/白0xFFFF、alpha端點；不是LCD色序驗收 |
| TC-P01 H | PASS | 拒絕overlong/surrogate/超範圍/截斷UTF-8、控制字元、257 bytes、缺字、空白、非法頁數/顏色；檔案失敗及close/reopen |
| `pio run` | PASS | ESP32-S3交叉編譯，FreeType與TFT_eSPI實際連結 |
| `pio run -t buildfs` | PASS | 12MiB LittleFS image，含最終TTF、OFL、default.json |
| TC-001/012/013 D、TC-P02 | NOT RUN | 供電、LCD模組、GPIO極性、旋轉、PWM、真實TTF stream與PSRAM待設備 |
| TC-002及其餘正式產品案例 | NOT RUN | 後續模組尚未實作；TC-005–011的D部分亦NOT RUN |
| 首畫面≤3s、渲染≤500ms、API≤500ms、168h | NOT RUN | host速度不能代表ESP32；韌體有量測log但尚無設備數據 |
| upload/uploadfs | NOT RUN | 未指定設備或授權 |

最終host範例選得S：單/雙/三行一般27；三行小首行66；雙行小首行68；單行短字50；256個W縮為1；含負bearing混合字串88。每次測試對所有更大候選作獨立可行性核對。只有少數代表性字串，並未窮舉全部28,196字元組合或宣稱完整Phase2驗收。

`poc-preview.png` 由同一C++ renderer的RGB565輸出轉成PNG，已檢視預設三行、白底、藍紅文字與置中。這是host預覽，不是實機照片。

## 容量與產物

- 編譯靜態RAM：20,456/327,680 bytes（6.2%），不包含runtime FreeType與PSRAM。
- 編譯程式Flash：486,485/3,145,728 bytes（15.5%）；firmware.bin 486,848 bytes。
- framebuffer：108,800 bytes，要求PSRAM；cache暫未啟用（0 bytes）。
- 字型：9,967,772 bytes，28,196映射碼點；LittleFS image 12,582,912 bytes。
- bootloader.bin 15,104 bytes；partitions.bin 3,072 bytes。binary SHA-256存manifest。

## 修正與已知限制

首次host連結缺少ftbitmap/ftmm，已補齊；曾發現host最佳化預設關閉assertions，該次輸出作廢，現強制`-UNDEBUG`與編譯防護並重跑通過。首次韌體預設C++11造成aggregate編譯失敗，已統一C++17並重跑成功。上述失敗均非最後結果。

Google Fonts TC字型缺部分簡體，完整上游CJK靜態字型超過Flash；依使用者核准改用明確範圍子集，詳細差異與範圍外拒絕政策見FONT.md。尚未量測LittleFS metadata/實際可用空間；buildfs成功僅證明image可建立。

上游警告：TFT_eSPI parallel不支援DMA、未定義TOUCH_CS；符合目前同步無觸控PoC。Arduino2.0.14 uartSetPins有return值警告；Zig首次runtime建置有dllexport警告；未改第三方程式掩蓋警告。

PoC單一同步渲染、沒有應用按鍵事件/Help/輪播、Wi-Fi/Web、設定驗證交易及持久化，default.json為後續設定模組資源；不冒充完整首次啟動TC-002。Serial r/n/b/c/t不持久化、不是正式按鍵流程。後續Phase2以實機量測決定glyph cache及渲染worker，Phase3起依DEVELOPMENT_PLAN推進。正式產品授權尚待擁有者指定；第三方授權已附。

## 變更檔案

新增platformio.ini、boards/、partitions/、include/、src/、lib/FreeType/、data/config/default.json、data/fonts/、scripts/、test/、requirements-dev.txt、README、LICENSE、dependencies.lock.json；新增docs/DEVELOPMENT_PLAN、HARDWARE、FONT、FONT_COVERAGE、API、BUILD、USER_GUIDE、TEST_REPORT、poc-preview與upstream證據；SRS/SDD/TEST追加核准字型決議及Phase0/1測試，原需求保留。AGENTS.md及sample.jpg未更動。
