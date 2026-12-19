# 開發計畫與審查（2026-12-18）

已完整閱讀 AGENTS、SRS/SDD/TEST v1.2.0；原檔保留。起始目錄只有規格與 sample.jpg，並非 Git repository，無既有程式可覆蓋。本次範圍為 Phase 0、Phase 1；階段編號為本文件新增，原 SDD 僅指定實作順序。

| 階段 | 模組與產物 | 測試及通過門檻 |
|---|---|---|
| 0 | 官方資料核對、固定依賴、partition、PlatformIO、host 測試工具 | TC-P00：位址對齊、容量、資源雜湊；交叉編譯 |
| 1 | DisplayManager、BacklightManager、FontManager、TextLayoutEngine PoC、SystemManager 初始化與診斷 | TC-001/005–013 的可執行 host 部分；firmware/buildfs；實機部分待設備 |
| 2 | 排版完整性與效能、有限 glyph cache、渲染 worker、有界請求佇列 | TC-005–013/059/062；代表性字串與實機 500ms |
| 3 | ButtonManager/Mapper、PageManager、HelpManager、SlideshowManager | TC-003/004/014–033/055–058/063/065/066/068；fake clock 邊界與互斥 |
| 4 | ConfigurationManager、StorageManager；共用驗證及 generation 交易 | TC-035–042/059/060/064/067；注入失敗、重啟、實機斷電 |
| 5 | WiFiManager、WebServerManager；認證、CSRF、離線頁面與說明、Help 5/5 文字 IP 和管理網址 QR Code | TC-P50–053、TC-034–046/048–054/059–062/064/066；無外部資源與 XSS |
| 6 | 完整整合、文件、發布產物及長測 | 全 TEST，十次冷啟動、168h；實機未測不通過正式驗收 |

每模組先做 host 測試，再整合與建置。Phase 1 不冒充完整產品，不提供未授權 API，也不以診斷按鍵取代 SRS 的操作定義。

## 規格審查結論

- 無阻擋 Phase 0/1 的需求衝突。0.5.3 依最新指示提高到 50 組，至少一組啟用。
- SRS「輪播不寫 Flash」指執行索引，enabled/interval 設定依 SDD 持久化。
- 單行小字以 FreeType pixel size 50 為上限；並非墨跡高度 50。
- 雙擊 ≤500ms 的邊界先處理有效釋放；長按第二次按壓取消待決單點。後續實作不得改成 press-to-press。
- 初次秘密僅在設備 USB Serial provisioning 提供；禁止一般 log 重印。
- SDD 的 16MB 預算須轉成對齊 partition，不直接照抄；PoC 不設 OTA。

## 技術選型

PlatformIO espressif32 6.5.0 / Arduino-ESP32 2.0.14 與官方基線一致；TFT_eSPI 2.5.43 作為候選，通過交叉編譯後仍需實機確認。FreeType 2.13.3 本地來源整合，註冊 TrueType、SFNT、psnames、smooth rasterizer，關閉壓縮與外部圖形依賴。TTF 依使用者核准由完整 Noto Sans CJK TC 產生700靜態字型及明確範圍子集，附OFL；實測容量與涵蓋率見 FONT.md。FreeType 使用 FTL 並附原授權。

LittleFS/LEDC/Preferences/WebServer 採固定 Arduino framework 內建版本；ArduinoJson 留至設定模組引入並固定版本，不加入尚未使用依賴。不引入雲端、CDN、觸控或替代字型技術。

## 尚待驗證與應對

官方有兩種 LCD 模組初始化；提供 build-time 選項，不能從軟體讀取推定實際模組。rotation 3/1 作為候選，確認按鍵在右後才通過。GPIO 極性、電池供電 GPIO15、PWM 頻率、色序均需實測。若完整字型超出預算，先提出容量與分割區調整方案，不靜默刪字。PoC 不建立 glyph cache（使用量 0，上限 512KiB 留待效能證據）；使用單一 108800-byte PSRAM framebuffer、單一 FreeType face 擁有者。
