# AGENTS.md — esp32-office_motto

## 規格權威
先讀 SRS.md、SDD.md、TEST.md（若已移入 docs/ 則讀該處）。SRS 定義需求，SDD 定義實作，TEST 定義驗收。衝突時停止相關修改並提出差異，不自行降低需求。使用者最新明確指示優先。文件與程式同步更新。

## 不可變更的核心需求
- 僅 T-Display-S3 無觸控版；0° 按鍵在右，GPIO14=B1、GPIO0=B2；180° 全功能對換。
- 使用硬體：T-Display-S3 (https://github.com/Xinyuan-LilyGO/T-Display-S3)
- TTF + FreeType 必須保留；UTF-8、實際 glyph metrics、自動最大字體、首行 40%、單行小字 50px 上限。
- 10 頁、每頁 1–3 行、白底、藍 #063F98 / 紅 #810D24。
- Normal/Help 按鍵表依 SRS；500ms 雙擊、2000ms 長按、互斥事件；Help 首尾停止、暫停輪播。
- Web 必須有完整按鍵說明及目前方向映射；STA/AP 離線管理；JSON 下載、上傳驗證及非揮發保存。
- 不引入雲端、CDN、觸控或未經批准的主要技術替代方案。

## 工作流程
1. 檢查 repository、硬體版本、既有程式與依賴，不覆蓋使用者未提交修改。
2. 先驗證官方 GPIO、LCD、PWM、Flash/PSRAM，再做 FreeType PoC；記錄實際版本、字型授權、容量、效能。未確認事項標示待驗證。
3. 依 SDD 分階段實作；每階段先完成單元測試再整合。依賴固定版本，禁止未經說明的大規模重構。
4. 使用集中常數、RAII 或明確資源生命週期、有界 buffer/cache、非阻塞狀態機。禁止在 loop 使用長 delay；禁止無限制字串、佇列或 cache。
5. 所有設定入口共用驗證及交易流程；禁止部分提交、靜默截斷、明文秘密 log、未授權 API。不得提交真實密碼或私密設定。
6. Web 與 Help 說明使用一致的操作定義；變更按鍵行為必須同步 SRS/SDD/TEST、Web 及 USER_GUIDE。
7. 執行可用的 host unit tests、pio run、buildfs；只有明確指定設備且允許燒錄時才執行 upload/uploadfs。不得假設實機存在。uploadfs 前提醒設定覆蓋風險。
8. 最終報告列出變更檔案、建置命令與結果、測試通過/失敗/未執行、硬體待驗證、已知限制與後續事項。不得捏造測試結果。

## 測試與交付門檻
新增功能必須有對應 TEST ID；按鍵使用 fake clock 驗證 499/500/501ms、1999/2000ms、bounce、旋轉與 Help；儲存測試含錯誤輸入、斷電與重啟；Web 測試含授權、XSS、離線資源及說明一致性。實機未測不得稱完成驗收。交付項目依 SRS，包含 firmware、LittleFS image、字型授權、partition、API/BUILD/USER_GUIDE 與測試報告。
