# esp32-office_motto

在 **LILYGO T-Display-S3 無觸控版** 顯示辦公室標語。透過兩個實體按鍵切換標語、調整亮度或開啟輪播，也能用手機在區域網路編輯內容。管理頁可離線使用。

![Office Motto 工作真言開機畫面](docs/startup.png)

## 實機照片

| 開機畫面 | 第一組標語 |
|:---:|:---:|
| ![T-Display-S3 顯示 Office Motto 與工作真言](docs/previews/Photo1.jpg) | ![T-Display-S3 顯示 Don't Advise Me、意見接受、態度照舊](docs/previews/Photo2.jpg) |

## 標語預覽

以下八組取自 [docs/sample.json](docs/sample.json)，由裝置使用的 FreeType 排版與渲染程式在電腦上輸出。每張圖都是 320 × 170 像素，點選圖片可查看原圖。

| ![25 · Keep Your Temper in Check — 君子報仇三年不晚，貓咪報仇從早到晚](docs/previews/motto-25.png) | ![24 · Don't Give Up — 天下無難事，只要肯放棄](docs/previews/motto-24.png) |
|:---:|:---:|
| ![20 · Fat Cat — 十隻橘貓九隻胖，另一隻特別胖](docs/previews/motto-20.png) | ![17 · Go Crazy — 忍一時風平浪靜，退一步越想越氣](docs/previews/motto-17.png) |
| ![13 · No Abusing and Fighting — 禁止打罵，長得好看也不行](docs/previews/motto-13.png) | ![10 · You can you up — 再催，你自己做](docs/previews/motto-10.png) |
| ![8 · Awesome! I Love My Job. — 我以為是來上班，沒想到是來通靈](docs/previews/motto-8.png) | ![1 · Don't Advise Me — 意見接受，態度照舊](docs/previews/motto-1.png) |

## 第一次使用

1. 上電後會顯示「Office Motto／工作真言」三秒，全白一秒後播放標語。0.5.5 內建 [25 組標語](docs/sample.json)，預設亮度 90%、方向 0°，每五秒換一組。
2. 用手機加入免密碼熱點 `OfficeMotto-XXXX`，末四碼取自裝置的 STA MAC。也可以長按 B1 兩秒，再單點 B2 四次，到 Help 第 5 頁掃碼加入。
3. 開啟 [裝置管理頁](http://192.168.4.1/)，使用預設密碼 `admin` 登入。在「裝置與備份」修改管理密碼，新密碼長度為 12–63 bytes。
4. 在「標語管理」新增、排序或預覽標語。最多 50 組，每組 1–3 行，至少保留一組啟用。預覽使用裝置的 FreeType 引擎，不會切換實際畫面。

**請在可信環境使用。** 熱點開放連線，HTTP 沒有傳輸加密。若切換到 STA，請將手機連至同一區域網路，從 Help 第 5 頁查看 IP 或掃碼開啟管理頁。STA 連線逾時或斷線時，裝置會回到熱點模式。

## 按鍵

| 模式 | 按鍵 | 單點 | 雙擊 | 長按 2 秒 |
|---|---|---|---|---|
| Normal | B1 | 上一組 | 開啟或停止輪播 | 進入 Help |
| Normal | B2 | 下一組 | 旋轉 180° | 亮度 30% → 60% → 90% → 30% |
| Help | B1 | 上一頁 | 無動作 | 無動作 |
| Help | B2 | 下一頁 | 無動作 | 離開 Help |

按鍵在右側時，B1 為 GPIO14，B2 為 GPIO0（BOOT）。旋轉 180° 後兩鍵功能互換。雙擊判斷時間為 500 ms。標語可循環切換，會跳過停用組。Help 在首尾停止，閱讀期間暫停輪播。

## 取得原始碼

在 Windows PowerShell 下載專案。若已在現有工作目錄中，直接從建置步驟開始。

```powershell
git clone https://github.com/chiakai/esp32-office_motto.git
Set-Location esp32-office_motto
```

## 建置與燒錄

硬體為 ESP32-S3、16 MiB Flash、8 MiB PSRAM、320×170 ST7789。使用 PlatformIO、Arduino Framework、C++17 及 TTF + FreeType。儲存庫已包含 FreeType 原始碼及字型子集。第一次建置需連網下載 PlatformIO 平台及函式庫。

以下命令適用於 Windows PowerShell，在專案根目錄執行。

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements-dev.txt
.\.venv\Scripts\pio.exe run
.\.venv\Scripts\pio.exe run -t buildfs
.\.venv\Scripts\pio.exe device list
```

**先確認目標設備與連接埠。** 新板需要韌體與 LittleFS。下例的 COM5 請換成實際連接埠。已有資料的裝置請先從 Web 下載 JSON 備份，備份不含密碼。

```powershell
$port = "COM5"
.\.venv\Scripts\pio.exe run -t upload --upload-port $port
# 僅供新板或已備份且確認要覆蓋整個 LittleFS 的設備
.\.venv\Scripts\pio.exe run -t uploadfs --upload-port $port
```

一般升級只需 `upload`。**`uploadfs` 會覆蓋字型、網頁及使用者的設定檔。** 詳見 [建置說明](docs/BUILD.md)。

## 自訂出廠設定

編輯 [docs/sample.json](docs/sample.json) 後重新建置。PlatformIO 會自動同步至 `data/config/default.json`，並將同一份資料嵌入韌體。不要在樣本放入密碼。裝置初始化及恢復原廠會依自己的 MAC 產生熱點名稱。

- 已有有效設定的裝置在韌體升級後會繼續使用原有設定。
- 要立即套用樣本，可在 Web 匯入 JSON。直接匯入會套用檔案內的網路名稱，請先檢查 `network.ap.ssid`。
- 「恢復原廠」會取代現有設定，重啟後管理密碼回到 `admin`。

## 測試

建置後執行下列命令。主機測試使用 Zig 編譯正式 C++ 排版與設定程式碼。Web 測試使用模擬 API，需要 Node.js、Playwright 與已安裝的 Chrome。兩者都不需要接上開發板。

```powershell
.\.venv\Scripts\python.exe scripts/test_assets.py
.\.venv\Scripts\python.exe scripts/test_host.py
npm install --no-save --package-lock=false playwright
node scripts/test_web.cjs
```

修改標語後，先重新執行主機測試，再用 `.\.venv\Scripts\python.exe scripts/preview_png.py --samples` 更新上方八張預覽圖。

[測試計畫](docs/TEST.md)及[實測紀錄](docs/TEST_REPORT.md)區分主機、瀏覽器模擬與實機結果。產物可用 `python scripts/package_poc.py` 封裝至 `artifacts/版本號/`。Git 僅追蹤產物清單與雜湊。

## 專案目錄與清理

| 路徑 | 內容 |
|---|---|
| `src/`、`include/` | 韌體、硬體腳位與按鍵邏輯 |
| `data/` | LittleFS 的字型、離線網頁與出廠設定 |
| `lib/FreeType/`、`partitions/` | FreeType 原始碼與 Flash 分割表 |
| `test/`、`scripts/` | 測試程式、測試資料與建置工具 |
| `docs/test-evidence/` | 歷次測試報告引用的紀錄 |

韌體建置中間檔可用 `.\.venv\Scripts\pio.exe run -t clean` 清理。主機測試結束後可移除 `test/.build/`，下次執行時會重建。保留 `test/single_page.json`，設定匯入與 Web 測試會讀取這份單頁樣本。

提交前用 `git status --short` 和 `git diff --cached` 確認變更。請勿提交裝置匯出的私人設定、密碼或本機認證檔。

## 文件與授權

[操作指南](docs/USER_GUIDE.md) · [API](docs/API.md) · [需求規格](docs/SRS.md) · [設計規格](docs/SDD.md) · [硬體](docs/HARDWARE.md) · [字型範圍](docs/FONT.md)

本專案自有程式碼採用 [GNU General Public License 第 3 版](LICENSE)（`GPL-3.0-only`）。FreeType、Noto 衍生字型與 LILYGO 參考資料等第三方素材各依原授權使用，詳見[第三方授權與致謝](THIRD_PARTY_NOTICES.md)。

## 開發協作聲明

本專案由作者規劃，並在 OpenAI Codex 的協助下完成。作者決定硬體、操作方式與標語內容，並透過實機試用回報螢幕方向、配色及按鍵操作等問題。Codex 協助撰寫韌體與 Web 管理介面、建立自動化測試、分析裝置紀錄及整理文件。各項功能的驗證範圍與尚待實測的項目列於[測試報告](docs/TEST_REPORT.md)。
