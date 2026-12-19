# Phase 5 管理 API

0.5.1 起 AP 只接受 ssid，提供 network.ap.password 回傳 422。STA 密碼與管理登入維持原規則。

同來源 HTTP 80，僅限可信網路。首頁 GET / 可公開讀取。其餘路徑以 /api 為前綴。請求有內容時指定 Content-Type 為 application/json，限 65536 bytes。錯誤物件含 error.code、field、message，目前指向整筆 request。驗證錯誤為 400 或 422，未登入 401、CSRF 403、不存在 404、切換中 409、過大 413、限流 429、儲存錯誤 507。

POST /login 提交 {"password":"…"}。成功後保留 HttpOnly、SameSite=Strict 的 sid Cookie，所有修改附回 X-CSRF，值來自回傳的 csrf。一次僅允許一組 session，閒置 30 分鐘到期，連錯五次暫停一分鐘。PUT /password 同格式，12–63 bytes，成功更新 Cookie 與 csrf。POST /logout 登出。管理密碼以 NVS salt 與 PBKDF2-HMAC-SHA256 雜湊保存。預設登入密碼 admin，修改時新密碼仍須 12–63 bytes。

| 方法 | 路徑 | 輸入或結果 |
|---|---|---|
| GET | /status | 見 SDD §6，network.IP 為 IPv4 或空字串，RSSI 只在 STA 有效 |
| GET、PUT | /config | 脫敏設定、完整設定，格式見 SRS |
| GET、POST | /config/export、/config/import | 分別下載 JSON、上傳原始 JSON，非 multipart |
| GET、POST | /pages | 列出陣列、新增完整頁面物件，最多 50 組 |
| PUT、DELETE | /pages/{id} | 完整頁面，ID 必須一致、刪除免 body |
| PUT | /pages/order | 完整 ID 陣列 |
| POST | /display/page/{id}、/display/next | 選擇啟用頁、顯示下一組已啟用標語，免 body |
| PUT | /display/brightness、/display/rotation | 單欄物件 brightness 或 rotation |
| PUT | /slideshow、/network | 對應完整子物件，STA 密碼可省略 |
| POST | /display/preview | 完整頁面，回傳由左至右、由上至下 320×170 little-endian RGB565，間隔至少 500 ms |
| POST | /system/reboot、/system/reset | 重啟免 body，原廠重設須 {"confirm":"RESET"} |

新增 201，其餘成功 200。設定先提交再套用，網路變更回傳 reconnecting 並延後重新連線。未填STA 密碼沿用原值。預覽不寫入、不改變 LCD。原廠重設更新預設設定並移除管理憑證，舊槽仍供故障回復，無安全抹除保證。
