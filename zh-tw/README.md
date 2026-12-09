# NBlood 繁體中文化（zh-TW）

讓 NBlood 的選單與遊戲內文字顯示繁體中文，使用 [Cubic 11（俐方體 11 號）](https://github.com/ACh-K/Cubic-11) 像素字型，風格貼近原作。

## 運作方式

- 引擎在畫字時（`viewDrawText` / `viewGetFontInfo`）把整句英文拿去查 `zh_tw.txt`，找到就換成中文；找不到就照原樣顯示。
- 中文字以 UTF-8 解碼，從 `zh_tw.fnt` 取字形，第一次用到時才產生 tile（編號 26000 起）。
- 顏色取自原字型每一列最常見的顏色，所以中文字的漸層、選中變亮、陰影都跟原字型一致。
- 中文字比原字型高很多時（例如選單小字型只有 9px），會自動等比例縮小避免行與行重疊。
- 按鍵設定列表原本行距只有 9px，中文模式時每列加高 3px（同一區域顯示 12 列而非 16 列）；英文模式不變。
- 英文、數字、半形標點仍用遊戲原本的字型。

程式碼在 `source/blood/src/i18n.cpp`、`i18n.h`，以及 `view.cpp` 的兩個畫字函式。

## 目錄

| 路徑 | 說明 |
|---|---|
| `text/zh_tw.txt` | 翻譯表（`英文原文 = 中文譯文`，英文比對不分大小寫） |
| `tools/build_zh.py` | 產生執行用資料（需要 Pillow） |
| `fonts/Cubic_11.ttf`, `fonts/OFL.txt` | 字型與授權（SIL OFL 1.1） |
| `dist/` | 產生結果，不納入版控 |

## 使用

```
python zh-tw/tools/build_zh.py            # 產生 dist/zh_tw.txt 與 dist/zh_tw.fnt
```

把 `dist/zh_tw.txt`、`dist/zh_tw.fnt` 和 `nblood.exe` 一起放進遊戲資料夾即可。

切換語言：在主控台（`~` 鍵）輸入 `cl_language 0`（英文）或 `cl_language 1`（繁體中文，預設），設定會自動儲存。

## 授權

- 程式碼：GPL-2.0（與 NBlood 相同）。
- Cubic 11 字型：SIL Open Font License 1.1，見 `fonts/OFL.txt`。
- 遊戲本體資料（`.ART`、`.RFF`、`.MAP` 等）有版權，不包含在此 repo，請使用自己合法持有的 Blood 1.21 檔案。
