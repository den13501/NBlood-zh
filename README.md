# NBlood / Rednukem / PCExhumed
Reverse-engineered ports of Build games using EDuke32 engine technology and development principles

> **繁體中文說明**：本 repo 是 NBlood 的非官方 fork，加入繁體中文介面與幾項可選功能，中文說明見下方〈[繁體中文版說明](#繁體中文版說明)〉。
> This fork adds a Traditional Chinese (zh-TW) UI and a few optional features to NBlood; see the Chinese section below. The original English README follows unchanged.

## 繁體中文版說明

這是 [NBlood](https://github.com/NBlood/NBlood)（以 EDuke32 為基礎的《Blood》移植版）的非官方 fork，工作分支為 `zh-tw`；`master` 保持與官方相同。

### 與官方版的差異

- **繁體中文介面**：主選單、所有設定選單、按鍵功能名稱、關卡名稱、章節、物品與遊戲訊息都已中文化，使用 [Cubic 11（俐方體 11 號）](https://github.com/ACh-K/Cubic-11) 像素字型，風格貼近原作。翻譯在畫字當下才套用，不更動遊戲邏輯，存檔、示範錄影（demo）與多人連線都與官方版相容。實作與翻譯表說明見 [`zh-tw/README.md`](zh-tw/README.md)。
  - 切換語言：主控台（`~` 鍵）輸入 `cl_language 0`（英文）或 `cl_language 1`（繁體中文，預設）。
- **加強功能（皆可選，預設關閉，維持原版行為）**：參考 [NotBlood](https://github.com/clipmove/NotBlood)（GPL-2.0）重新實作，集中在「選項 → 加強功能」。括號內為主控台指令。
  - **敵人子彈**（`cl_enemybulletprojectiles`）：拿機槍／霰彈槍的邪教徒、Tiny Caleb 與機槍陷阱射出的子彈變成看得見、有飛行時間的投射物，可以閃躲；原版是開槍當下就判定命中。0 瞬間命中（原版）、1 慢速、2 普通、3 快速、4 極快、5 光速。
  - **自動存檔**（`cl_autosave`）：1 每關開始時、2 每關開始與拿到鑰匙時。自動存檔有自己的兩格，不會蓋掉手動存檔，列在「讀取進度」最下方；F9 快速讀檔會讀最近的一次。
  - **武器選擇列**（`hud_showweaponselect`）：換武器時畫面滑出「上一把／目前／下一把」圖示，暫時不能用的武器會打叉。1 下方、2 上方。
  - **彈殼與血跡修正**（`cl_decalfixes`）：彈殼撞牆會反彈、水中下沉變慢；彈殼、血跡與彈孔會跟著移動平台和電梯走；地面血跡貼地並順著斜坡。
  - 敵人子彈、自動存檔、彈殼與血跡修正只在單人遊戲、非錄放 demo 時生效；敵人子彈、武器選擇列、彈殼與血跡修正在「嚴格原版模式」下停用。存檔格式不變，舊存檔照常可讀。

### 安裝

如果你已經從 Steam 或 GOG 安裝了數位版《Blood》，不需要額外安裝。否則：

1. 把 NBlood 解壓縮到新資料夾。
2. 從《Blood》1.21 複製以下檔案到 NBlood 資料夾：
   * BLOOD.INI
   * BLOOD.RFF
   * BLOOD000.DEM ～ BLOOD003.DEM（選用）
   * CP01.MAP ～ CP09.MAP（選用，資料片 Cryptic Passage）
   * CPART07.AR_、CPART15.AR_（選用，Cryptic Passage）
   * CPBB01.MAP ～ CPBB04.MAP（選用，Cryptic Passage）
   * CPSL.MAP、CRYPTIC.INI、CRYPTIC.SMK、CRYPTIC.WAV（選用，Cryptic Passage）
   * GUI.RFF
   * SOUNDS.RFF
   * SURFACE.DAT
   * TILES000.ART ～ TILES017.ART
   * VOXEL.DAT
3. 中文化：用 `zh-tw/tools/build_zh.py` 產生 `zh_tw.txt` 與 `zh_tw.fnt`（見 [`zh-tw/README.md`](zh-tw/README.md)），和 `nblood.exe` 放在同一個資料夾。
4. 選用：想用 CD 音軌取代 MIDI 音樂，請準備 FLAC/OGG 錄音，檔名為 `bloodXX.flac` 或 `bloodXX.ogg`（XX 為音軌編號），並在音效設定開啟「CD 音軌」。
5. 選用：想看過場動畫，且有原版光碟，請把光碟上的 `movie` 資料夾整個複製到 NBlood 資料夾。GOG 版的做法：
   * 把 `game.ins`（或 `game.inst`）複製一份並命名為 `game.cue`
   * 用虛擬光碟軟體（例如 `WinCDEmu`）掛載這個 `.cue`
   * 從掛載的光碟複製 `movie` 資料夾到 NBlood 資料夾
6. 執行 NBlood。要玩 Cryptic Passage，可在啟動視窗選擇，或加參數 `-ini CRYPTIC.INI`（Linux 必須用參數）。

註：NBlood 的設定檔已改為 `nblood_cvars.cfg`，不再使用 `settings.cfg`；若要沿用舊版設定，請把 `settings.cfg` 改名。

### 從原始碼編譯

與官方相同，請參考 [EDuke32 Wiki](https://wiki.eduke32.com/wiki/Main_Page)，例如 `make blood`。Windows 使用 MinGW-w64（UCRT）時，若連結 libFLAC 出錯，可加 `HAVE_FLAC=0`（只影響外掛的高音質音樂包）。

### 授權

- 程式碼：GPL-2.0，與 NBlood 相同。敵人子彈功能參考自 NotBlood（GPL-2.0），出處註明於提交訊息與原始碼。
- Cubic 11 字型：SIL Open Font License 1.1，見 `zh-tw/fonts/OFL.txt`。
- 遊戲本體資料（`.ART`、`.RFF`、`.MAP` 等）有版權，不包含在此 repo，請使用自己合法持有的《Blood》檔案。

---

## NBlood
Blood port based on EDuke32.

<img width="320" height="240" alt="screenshot" src="https://github.com/user-attachments/assets/f517d412-ac7f-4002-ab47-35e41bab9f26" />

### Installing
If you have a digital copy of Blood installed, such as from Steam or GOG, no installation is necessary! Otherwise:

1. Extract NBlood to a new directory
2. Copy the following files from Blood 1.21 to NBlood folder:
   * BLOOD.INI
   * BLOOD.RFF
   * BLOOD000.DEM, ..., BLOOD003.DEM (optional)
   * CP01.MAP, ..., CP09.MAP (optional, Cryptic Passage)
   * CPART07.AR_ (optional, Cryptic Passage)
   * CPART15.AR_ (optional, Cryptic Passage)
   * CPBB01.MAP, ..., CPBB04.MAP (optional, Cryptic Passage)
   * CPSL.MAP (optional, Cryptic Passage)
   * CRYPTIC.INI (optional, Cryptic Passage)
   * CRYPTIC.SMK (optional, Cryptic Passage)
   * CRYPTIC.WAV (optional, Cryptic Passage)
   * GUI.RFF
   * SOUNDS.RFF
   * SURFACE.DAT
   * TILES000.ART, ..., TILES017.ART
   * VOXEL.DAT

3. Optionally, if you want to use CD audio tracks instead of MIDI, provide FLAC/OGG recordings in following format: bloodXX.flac/ogg, where XX is track number. Make sure to enable Redbook audio option in sound menu.
4. Optionally, if you want cutscenes and you have the original CD, copy the `movie` folder into NBlood's folder (the folder itself too).
If you have the GOG version of the game, do the following:
   * make a copy of `game.ins` (or `game.inst`) named `game.cue`
   * mount the `.cue` as a virtual CD (for example with `WinCDEmu`)
   * copy the `movie` folder from the mounted CD into NBlood's folder
5. Launch NBlood (on Linux, to play Cryptic Passage, launch with the `-ini CRYPTIC.INI` parameter)

### Notes
NBlood now uses nblood_cvars.cfg instead of settings.cfg. Please rename your settings.cfg if you need to retain settings from a previous version.

## PCExhumed
A port of the PC version of Exhumed based on EDuke32.

<img width="320" height="240" alt="screenshot" src="https://github.com/user-attachments/assets/43ec8959-a6e6-4d8c-a4a9-3d3f9f08d65a" />

### Installing
If you have a digital copy of PowerSlave (DOS Classic Edition) installed, such as from Steam or GOG, no installation is necessary! Otherwise:

1. Extract PCExhumed to a new directory.
2. Copy the following files from the PC retail version of Exhumed or Powerslave (Exhumed preferred), or the Powerslave demo available at http://www.jonof.id.au/build.games/ps. Beta, pre-release or other demo versions not supported.

   * STUFF.DAT
   * DEMO.VCR
   * BOOK.MOV

3. Recommended (but optional) - Add the games CD audio tracks as OGG files in the format exhumedXX.ogg or trackXX.ogg (where XX is the track number) to the same folder as
   pcexhumed.exe. The game includes tracks 02 to 19.
   These will provide the game with its music soundtrack and add storyline narration by the King Ramses NPC.

4. Launch PCExhumed.

### Notes
Demo playback is not yet working.

### Adjusting settings
We are currently working on fancy new menus for the game. In the meantime, you can edit the settings.cfg file in the game directory that's created on first run.

To invert the mouse, add the line 'in_mouseflip 0' to settings.cfg.
To change the FOV, add a new line to settings.cfg, e.g. 'fov "120"' where 120 is the desired FOV value between 60 and 140.

## Rednukem
A port of several BUILD Engine games derived from the Duke Nukem 3D codebase, based on EDuke32.

<img width="320" height="240" alt="screenshot" src="https://github.com/user-attachments/assets/e7650c88-3907-47c3-81eb-2fb012435ca2" />

### Supported games

* Duke Nukem 3D: Atomic Edition
* Redneck Rampage
* Redneck Rampage: Rides Again
* Duke Nukem 64
* NAM/NAPALM
* World War II GI

### Installing
1. Extract Rednukem to a new directory.
2. Copy game data files:
    * Duke Nukem 3D: DUKE3D.GRP, DUKE.RTS
    * Redneck Rampage: REDNECK.GRP, REDNECK.RTS, optionally CD audio tracks as OGG file in the format trackXX.ogg (where XX is the track number)
    * Duke Nukem 64: Duke 64 cartridge ROM dump, optionally MIDI tracks extracted from DUKE3D.GRP
    * NAM: NAM.GRP, NAM.RTS, CON files
    * World War II GI: WW2GI.GRP, WW2GI.RTS, CON files
3. Launch Rednukem

## Building from source
See: https://wiki.eduke32.com/wiki/Main_Page

## Acknowledgments
  See AUTHORS.md

