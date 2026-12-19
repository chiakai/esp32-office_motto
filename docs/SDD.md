# esp32-office_motto — SDD v1.2.0

## Phase 5 0.5.5

scripts/sync_defaults.py 在 PlatformIO 建置前將 docs/sample.json 同步至 data/config/default.json，拒絕重複鍵、密碼欄位與超過 64 KiB 的輸入。同一份 JSON 嵌入韌體並包含於 LittleFS。初始化與 Web 恢復原廠共用 ConfigurationManager::defaults，先驗證再覆寫 AP SSID 為裝置名稱並提交。首次啟動僅在存在有效舊版按鍵設定時合併，原廠重設永遠使用樣本中的亮度、方向與輪播設定。

## Phase 5 0.5.3

app::maxPages 為 50。PSRAM 的兩份設定文件及單次輸入各 112 KiB，局部更新工作文件 224 KiB，原始 JSON 仍限 64 KiB。整批驗證先測小字排版可行性，未能容納再完整搜尋。顯示與預覽仍搜尋最大字級。Help 以 27 px 小字為上限，長行逐級縮小。第五頁 AP 使用實際啟動的 SSID，跳脫特殊字元後以 WIFI:T:nopass;S:名稱;; 編碼，STA 使用目前 IP 的 HTTP 網址。QR 最高 version 5，M 級。

## Phase 5 0.5.2

宣告頁使用 FreeType 分別量測水平與垂直字級，首行實際字高 57 px，收窄到可容納的最大字寬。快取區分水平字級，依 Unicode 字元索引換色。第二行字級為首行垂直字級的 40% 四捨五入。宣告 3000 ms 後送全白畫面，白屏送完起算 1000 ms，期間預繪第一組標語。啟動時 NVS 若無管理憑證才寫入預設密碼的加鹽雜湊，保留已有憑證，移除 USB p。

## Phase 5 0.5.1（歷史）

StartupScreen 使用兩行等大 FreeType 自動排版。背光亮起後以無號時間差計時，worker 先準備首個啟用頁，滿 3000 ms 再送 LCD，從此時開始輪播計時。WiFiManager 的 AP 和備援 AP 使用開放模式，啟動後查核 WIFI_AUTH_OPEN。舊 NVS 記錄保留大小以便升級，讀取時清空記憶體中的 AP 密碼，後續提交不再保存它。STA 與管理憑證不變。

## Phase 5 0.5.0

WiFiManager 在第一張畫面後啟動，輪詢 AP、等待 DHCP、STA 與 fallback。Help 5/5 以 Espressif qrcode.h 產生最高 version 5、M 級 QR，四模組以上留白，右欄依 FreeType 邊界縮放。正常頁、Help 與預覽共用同一個 worker 的 face。

WebServerManager 採 Arduino-ESP32 2.0.14 隨附 esp_http_server，SDK 限制標頭 1024 bytes、URI 512 bytes。HTTP 任務讀寫網路，最多一件請求交給 worker，輸入與輸出各 65537 bytes PSRAM，預覽另用 108800 bytes。worker 在設定交易成功後把 Controls 快照送回主迴圈，主迴圈套用後回傳畫面快照。佇列只保留最新畫面。網路切換與重啟延後 1250 ms。網頁同時包入韌體與 LittleFS，開機比對並更新 /web/index.html，供應韌體內的唯讀副本。

## Phase 4 0.4.0

ArduinoJson 6.21.5 使用兩份 112 KiB 文件及兩個 65537 bytes PSRAM 緩衝區。先檢查單一 JSON、重複鍵和跳脫，再逐欄驗證。欄名採 schema ASCII 原始拼法，裝置名上限 256 bytes、SSID 上限 32 bytes、提供的 STA 密碼 8–63 bytes、ID 為正 uint32。包含停用頁都須通過 FreeType 排版。按鍵僅修改既有合法文件三項值並共用提交。worker 獨占文件，snapshot 及 page 引用僅在下一次提交前有效。

/config/a.json 與 b.json 儲存脫敏 JSON。NVS motto-config 的 secretA/B 保存世代和秘密，markA/B 保存世代、JSON CRC32、秘密記錄 CRC32 及自身校驗。寫非活動槽，讀回逐 byte 比對後才寫其標記。依有效世代降序嘗試復原，兩槽均無效則讀韌體內嵌的 default.json，以 STA MAC 產生 AP 名稱（0.5.1 起不產生 AP 密碼），合併舊 motto-ui/settings。保留舊值，雙槽皆失效可能再次套用。無法提交預設則停在 config 報錯。CRC 僅供損壞檢查。


## Phase 3 0.3.0

Controls.h 實作 §4 的實體按鍵、方向、頁面、說明與輪播狀態機。SystemManager::tick 單獨寫應用狀態，先 GPIO14 後 GPIO0。模式或旋轉改變清除兩鍵事件，雙鍵穩定釋放後重啟。Help 保留 PageManager 的選擇，reconcile 依有效 ID 回復。單格覆寫佇列將最新顯示快照交給 worker，診斷命令另用四格 FIFO。過時的中間畫面可合併。

按鍵設定為 Preferences motto-ui/settings 單一 UShort，低 8 位為亮度、bit8 為反向、bit9 為輪播啟用。僅差異寫入，失敗每兩秒重試。索引、Help、測試頁不存。Phase 4 需將這三項整合至共用設定交易並處理舊值遷移。此版保留一頁預設及暫時三頁診斷選項。

## Phase 2 0.2.0

SystemManager 的 loop 以零等待送入四格 FreeRTOS 佇列。每格為一個診斷命令，測試頁由 worker 依 ID 建構，無跨任務文字指標。滿載時拒絕新命令並回報 BUSY，週期狀態可略過。Core 0 的 render 任務使用 32 KiB 堆疊，獨占 LittleFS 字型串流、face、framebuffer、LCD 及背光。未來可編輯頁需傳入有所有權的快照。

FontManager 沿用 128 KiB 串流快取。另有 32 格 LRU 灰階遮罩，每格 15 KiB PSRAM，含索引以編譯期檢查限制在 512 KiB。鍵包含 face、字級、glyph 與載入旗標，固定 normal 灰階。超大或負 pitch 直接使用當前 glyph。僅繪製選定字級時快取，量測不污染快取，換色時重新混白，close 清空。沿用逐級最大字體搜尋及實際字框比對。

## 2026-12-19 實機修正 0.1.4-poc

按鍵右側 0° 使用 TFT_eSPI index 1，180° 使用 3。loopTask 堆疊為 32 KiB。FontManager 在 PSRAM 使用 64 個 2 KiB 的 FIFO 檔案區塊，依 face 關閉清除，未啟用 glyph cache。全程使用 FT_LOAD_TARGET_NORMAL。FreeType 2.13.3 在載入後預算 bitmap bounds，選中尺寸才呼叫 FT_Render_Glyph，核對實際字框一致後送出。候選仍逐級向下，任一行過寬即可排除該候選，首行若取整後字級相同可沿用同次搜尋的量測。

## 2026-12-18 Phase 0/1 實作補充
階段及模組門檻見 `DEVELOPMENT_PLAN.md`。PoC 使用 TFT_eSPI 2.5.43、FreeType 2.13.3、Arduino-ESP32 2.0.14、C++17；同一 FontManager 在 host 使用 FILE stream、設備使用 LittleFS stream。字型依使用者核准由完整 Noto CJK TC 產生明確範圍子集（`FONT.md`、`FONT_COVERAGE.json`），不載入整份 TTF 至 RAM。單 framebuffer 108800 bytes、PSRAM 強制檢查；PoC cache=0，後續依實測決定有界 cache/worker。partition 為 app 3MiB、LittleFS 12MiB，實際位址見 `../partitions/partitions.csv`。實機門檻仍未通過。

## 1. 架構與技術
依 SRS v1.2.0。PlatformIO + Arduino-ESP32 + C++，TFT_eSPI 或 LovyanGFX 由硬體 PoC 決定；FreeType 為強制依賴，ArduinoJson、LittleFS、Preferences/NVS、Arduino WebServer 或經驗證的相容方案。Web 使用本機 HTML/CSS/Vanilla JS。

| 模組 | 介面與責任 |
|---|---|
| SystemManager | init(), tick(), dispatch(event)；唯一應用狀態寫入者 |
| DisplayManager | init(), render(layout), setRotation()；LCD/PSRAM framebuffer |
| FontManager | open(), measure(), rasterize()；FreeType face、有限 glyph cache |
| TextLayoutEngine | layout(page) → glyph positions 或 error |
| PageManager | previous(), next(), select(id), reconcile(config) |
| SlideshowManager | tick(now), resetDeadline(), pause() |
| ButtonManager | poll(now) → physical event；防彈跳及時間判斷 |
| ButtonMapper | map(gpio,rotation) → B1/B2 |
| HelpManager | enter(), previous(), next(), exit() |
| BacklightManager | setLevel(), cycle() |
| WiFiManager | apply(), tick(), status()；非阻塞 STA/AP |
| WebServerManager | 驗證、解析請求、提交命令、回傳結果 |
| ConfigurationManager | validate(), commit(), snapshot() |
| StorageManager | load(), stage(), recover(), commit() |

主迴圈定期掃描按鍵、處理事件、輪播、網路與 Web；渲染及 Flash 操作若超出按鍵採樣預算，使用獨立工作任務及有界佇列。FreeType face 只由渲染工作者使用；Web 預覽亦透過同一工作者，禁止並行修改 face。應用狀態以單一擁有者序列化，Web 取得不可變快照；不得持鎖等待網路或渲染。佇列滿回報忙碌，不無限分配。

## 2. 硬體抽象及 PoC
HardwareConfig.h 定義 GPIO14、GPIO0、LCD、PWM 及兩個 rotation driver 值。0°/180° 是應用邏輯角度，不直接假定等於 LCD library rotation index。實測按鍵極性、上拉、背光極性、供電及 BOOT strapping。先完成 FreeType 交叉編譯、TTF stream 從 LittleFS 讀取、中文渲染、PSRAM 分配及時間量測，再確定函式庫版本與 partition。16 MB Flash 初步預算：系統 256 KiB、app 3 MiB、LittleFS 12 MiB、保留 768 KiB；非可直接燒錄的 partition 表，須依對齊、實際 binary/字型容量調整；不預設 OTA。

## 3. 排版與渲染
使用 UTF-8 嚴格解碼；FT_Get_Char_Index 檢查缺字；FT_Set_Pixel_Sizes(face,0,size)，以 glyph advance、bearing、kerning、baseline、bitmap bounds 計算每行實際墨跡矩形。使用一致的量測與渲染 flags。每行尺寸按 SRS：全 S 或第一行 max(1,round(0.4S))；單行小字 S≤50。候選 S 由 162 向下搜尋至 1（或經證明安全的加速搜尋）；選最大可行尺寸，避免 hinting 非單調造成二分搜尋漏解。各行實際 bounds 寬≤312，總高度加 2px 行距≤162。空白行拒絕（本版設計決策）。以 bounds 左上偏移修正負 bearing，水平置中各行，垂直置中整體；像素取整誤差最多 1 px。無可行尺寸回傳驗證錯誤。

RGB565 使用 ((r>>3)<<11)|((g>>2)<<5)|(b>>3)，藍 0x01F3、紅 0x8064、白 0xFFFF。灰階 glyph alpha 與白底混合後轉 RGB565；LCD byte order 依驅動驗證。320×170×2=108800 bytes framebuffer，優先 PSRAM；必要時雙 buffer，先完成畫面再傳輸，避免清屏閃爍。cache key 包含 face、size、glyph index、render flags；設定上限並 LRU 淘汰，初始預算 512 KiB，依 PoC 調整。不得把完整 TTF 無條件載入 RAM。

## 4. 狀態機
### 按鍵（每個 physical GPIO 獨立）
IDLE → DOWN（穩定按下 30ms）→ WAIT_SECOND（短按釋放）→ SINGLE（500ms 到期且無待決第二次按壓）。若第二次穩定按下在窗口內，進入 SECOND_DOWN；第二次釋放間隔≤500ms 發 DOUBLE，若超過窗口且未長按則發兩個 SINGLE（第二個依自己的窗口判斷）；任一 DOWN 持續≥2000ms 發 LONG，取消待決 SINGLE，進入 HELD，釋放回 IDLE。第二次按壓未釋放時暫緩第一個 SINGLE，確保長按互斥。窗口邊界先處理有效釋放，再處理超時。使用 uint32_t(now-start) 比較時間。模式/旋轉變更清空待決事件，所有按鍵釋放後重新接受輸入。兩鍵同時事件按 GPIO14 優先，若首事件改變模式則丟棄其餘待決事件（設計決策）。

### 應用狀態
Normal：B1 single→previous/reset timer；double→toggle persisted slideshow；long→Help；B2 single→next/reset timer；double→rotate+remap；long→30/60/90 循環。Help：B1 single→max(0,index-1)；B2 single→min(last,index+1)；B2 long→Normal；其他 noop。Help 保存原 pageId，暫停實際輪播但不修改 enabled。離開採最新設定、原頁仍啟用則恢復，否則第一頁。Web 指定頁面在 Help 中只更新離開後的目標頁（設計決策）；Web 旋轉立即重繪 Help 並更新映射。

### 輪播
running = enabled && mode==Normal && enabledPages>1。進入 Normal、手動換頁、啟用輪播或間隔變更時重置起始時間；到期切換一次並重新計時，不補播累積頁。旋轉不重置計時。Help 暫停，離開重新計完整間隔。

### Wi-Fi
AP / STA_CONNECTING / STA_CONNECTED / AP_FALLBACK。設定 STA 後非阻塞嘗試 30 秒；失敗或連線中斷後重試至 30 秒，轉 AP_FALLBACK；保留 configuredMode=STA，activeMode=AP。由 Web 重試或重啟再嘗試 STA，避免反覆切換中斷管理。網路變更先完成持久化及 HTTP 回應，再重新初始化網路。

## 5. 資料及儲存
Config 結構依 SRS JSON；pages array 順序即播放順序。id 正整數且唯一；lineCount 與 lines 長度一致；嚴格驗證布林、整數、enum、UTF-8、字型、排版、64KiB 檔案及 256 bytes/行限制。拒絕空白行及未知 schemaVersion；未知欄位拒絕（設計決策）。固定常數不允許匯入覆寫。敏感欄位僅寫入授權的更新流程，匯出移除。

建議雙 generation 交易：LittleFS 兩份 JSON slot 含 generation/CRC；NVS 兩份對應秘密記錄；先寫非活動 slot 及秘密、讀回驗證，最後更新 NVS commit marker。開機依 marker 驗證配對，失敗回復上一完整 generation；兩份均無效才載入預設。不得在提交前覆寫活動 slot。需以實際 NVS/LittleFS 斷電測試確認，不宣稱已具原子性。所有 Web 寫入序列化；失敗保留 runtime。按鍵設定可短時間合併寫入，失敗記錄並重試；不寫輪播索引或 Help 狀態。預設管理密碼依 SRS，禁止記錄任何密碼。

## 6. Web 與 API
分頁：標語管理、輪播、網路、裝置/備份、按鍵使用說明。Help 區呈現 SRS 完整操作表、目前方向/GPIO 對應、時間門檻、亮度順序、Help 首尾及退出方式；從共用按鍵規格資料產生 Web 內容或以一致性測試防止漂移。定期讀 status 更新方向。預覽使用設備端 RGB565 轉可供瀏覽器顯示的 PNG/BMP 或等效格式，不改變實際 LCD；預覽請求限流。

| Method | Path | 行為 |
|---|---|---|
| GET | /api/status | mode、version、display.currentPageId/rotation/brightness、slideshow.enabled/running/intervalSeconds、network.configuredMode/activeMode/IP/RSSI、help.active/currentPage/totalPages |
| GET/PUT | /api/config | 讀取脫敏設定／完整更新 |
| GET | /api/config/export | JSON attachment |
| POST | /api/config/import | JSON 上傳，驗證及提交 |
| GET/POST | /api/pages | 列表／新增 |
| PUT/DELETE | /api/pages/{id} | 編輯／刪除 |
| PUT | /api/pages/order | 完整 ID 順序 |
| POST | /api/display/page/{id} | 指定啟用頁 |
| POST | /api/display/next | 下一頁 |
| PUT | /api/display/brightness | brightness |
| PUT | /api/display/rotation | rotation |
| PUT | /api/slideshow | enabled、intervalSeconds |
| PUT | /api/network | mode、SSID、可選密碼 |
| POST | /api/display/preview | 頁面資料→預覽影像 |
| POST | /api/system/reboot | 重啟 |
| POST | /api/system/reset | 確認後恢復原廠 |

錯誤 JSON：{"error":{"code":"INVALID_CONFIG","field":"pages[0].lines[0].text","message":"..."}}。HTTP 200/201 成功、400 格式、401 未授權、404 不存在、409 衝突、413 過大、422 驗證、500 內部錯誤、507 空間不足。管理驗證採具隨機秘密的 session、CSRF token、SameSite cookie、登入限流；密碼雜湊加 salt。HTTP 僅可信區網，非傳輸加密；若需不可信網路須另設 HTTPS。HTML 文字以 textContent 等安全方式輸出，防 XSS。網路切換後提示新 IP/SSID。

## 7. 目錄與建置
根目錄 platformio.ini、README.md、AGENTS.md、LICENSE；include/HardwareConfig.h、AppConfig.h、Types.h、Version.h；src/ 各 Manager 及 main.cpp；lib/ 固定版本 FreeType 整合；data/web/、data/fonts/、data/config/default.json；partitions/partitions.csv；test/ 各模組；scripts/；assets/sample.webp；docs/SRS.md、SDD.md、TEST.md、API.md、BUILD.md、USER_GUIDE.md。先 PoC，後排版、按鍵、Help、輪播、網路、Web、儲存、整合與長測。建置命令預期 pio run、pio run -t buildfs、pio run -t upload、pio run -t uploadfs；實際 environment 與順序記錄於 BUILD.md。uploadfs 可能覆蓋設定，升級前備份並提供保留設定方案。
