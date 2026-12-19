# 字型來源、容量與核准範圍

使用者於 2026-12-18 核准明確字元範圍子集，保留 TTF + FreeType、缺字拒絕。

評估：Google Fonts Noto Sans TC 700 完整檔 7,143,756 bytes／20,745 cmap entries，缺部分簡體字；上游完整 Noto Sans CJK TC variable 為36,143,328 bytes，700靜態檔21,637,196 bytes／44,810 cmap entries，無法放入16MiB板上Flash。兩者均未當作最終交付字型。

最終 `data/fonts/OfficeMottoCJK-Bold.ttf` 源自 Noto Sans CJK TC 2.004，commit `f8d157532fbfaeda587e826d4cd5b21a49186f7c`。fonttools 4.61.1 產生 wght=700 靜態 instance，再保留以下範圍內來源實際存在的所有 cmap 字元；沒有依範例文字挑字。保留繁體地區預設 glyph；移除未使用的 OpenType layout feature substitutions，應用採 codepoint、FreeType kerning 與灰階光柵化。

| 範圍 | 用途 |
|---|---|
| U+0020–007E | 英文、數字、ASCII標點 |
| U+00A0–024F | Latin及延伸 |
| U+2000–206F | 一般標點 |
| U+3000–303F | CJK符號與標點 |
| U+3100–312F、31A0–31BF | 注音及延伸 |
| U+3400–4DBF | CJK擴展A |
| U+4E00–9FFF | CJK統一漢字（繁簡） |
| U+FF00–FFEF | 全形及半形 |

產物為9,967,772 bytes，28,196個映射碼點；完整來源未提供的範圍內字元列表見 FONT_COVERAGE.json，這不是宣稱整個 Unicode 或所有罕字皆可顯示。擴展B以上、emoji、其他未映射字元拒絕設定；非法UTF-8、控制字元、空白行同樣拒絕。後續需要新字元應重新評估範圍與容量，不使用替代點陣字型。

授權原文於 data/fonts/OFL.txt；衍生 family 改名 Office Motto CJK，保留來源版權/授權欄位。製程見 scripts/fetch_dependencies.py、subset_font.py，雜湊見 dependencies.lock.json。建置可離線使用已附最終TTF，不需要重新下載大字型。

FreeType 2.13.3 採 FTL，原文與其他上游授權於 lib/FreeType/docs。This software is based in part on the work of the FreeType Team. https://www.freetype.org/
