# Fight Night Champion for Windows x64

An experimental, unofficial port using [Xbox360XEXRecomp](https://github.com/TGP482/Xbox360XEXRecomp). The game is recompiled locally. **Bring your own complete Xbox 360 dump.** No game assets, disc image, compiled game, or generated game code are included.

Offline **Fight Now** was tested with Tyson vs. Ali at Boardwalk Hall. Read [known issues](KNOWN_ISSUES.md) before starting a career. Saving is unverified.

## 1. Prepare Windows

Use Windows x64 with DirectX 12. Install Git for Windows, Node.js 24, Visual Studio 2022 with **Desktop development with C++** and a Windows SDK, LLVM 20.1.8 for Windows including LLD, CMake 3.31.x and Ninja. Add Git, Node, LLVM's bin folder, CMake and Ninja to PATH. Internet access is needed for the first build.

Open **x64 Native Tools Command Prompt for VS 2022**. The examples use a writable folder at C:\Games. Change it if needed.

```bat
mkdir C:\Games
cd /d C:\Games
git clone https://github.com/Hydelix/FNC-Recomp.git
cd FNC-Recomp
```

While this repository is private you need collaborator access. Alternatively, extract GitHub's source ZIP and open the folder containing build.cmd. All paths below are relative to that folder.

## 2. Supply the game using ONE method

### A. Extracted Xbox 360 disc folder

Create **C:\Games\FNC-Recomp\assets**. Copy the **contents** of your game folder into it, keeping every subdirectory intact. The tested layout includes these entries.

```text
C:\Games\FNC-Recomp\
  build.cmd
  play.cmd
  assets\
    default.xex
    options.viv
    data\
    databigs\
    nxeart\
    $SystemUpdate\
```

The correct path is `assets\default.xex`. If you have `assets\Fight Night Champion\default.xex`, move everything inside that inner folder up one level. A lone XEX is insufficient. No console system update needs to be installed.

### B. Compressed ZArchive

Create **C:\Games\FNC-Recomp\input**. Put exactly one **.zar** file there. The filename can vary. Leave the assets folder absent.

```text
C:\Games\FNC-Recomp\
  build.cmd
  play.cmd
  input\
    Fight Night Champion.zar
```

Use a trusted ZArchive v1 dump with default.xex at its root. The first build extracts it into assets, using about 5.7 GB plus space for build tools and output. Once extraction succeeds, you can move the archive elsewhere. Keep assets in place. An existing assets folder always takes priority, even if empty. If extraction fails, check your archive and move any partial .extract-* folder aside.

The importer does not accept ISO, ZIP, RAR, GoD, PS3 or loose executable files as archive inputs. Renaming an archive does not convert it. Use method A if you already have the extracted Xbox 360 files.

Only the tested executable revision is accepted. Title ID **45410915**, default.xex SHA-256 **90a698c71aa714e383ce092750ce767e07145f1ca38d8a9c9b3bd8005ea29ff6**. The importer checks the executable and key data paths. It cannot verify every asset in your copy.

## 3. Build and play

In the same x64 Native Tools prompt run these commands, one at a time.

```bat
cd /d C:\Games\FNC-Recomp
build.cmd
play.cmd
```

Wait for **Ready** before launching. The build downloads the pinned SDK and dependencies, applies the runtime patches, generates local C++ and compiles the Windows host and game DLL with four parallel jobs. This can take several minutes. For later launches double-click **play.cmd**. Keep the project folder together. Rebuild on a different CPU because the game DLL uses native CPU instructions.

- Press **Enter** at the title screen. Confirm notices with **K**. At the profile name overlay during the EA connection attempt, press **Esc**, then **K** to dismiss the Xbox Live notice.
- Select **Fight Now**. Use **K** to choose a side, confirm both boxers and the venue, and skip entrances. **Enter** pauses.
- Press **F10** for PC settings. The initial profile uses windowed Direct3D 12 at 1280 × 720, VSync and asynchronous shaders. Existing settings are preserved.

| Xbox input | Keyboard |
| --- | --- |
| Start / Back | Enter / Backspace |
| A / B / X / Y | K / L / J / I |
| D-pad | Arrow keys |
| Left stick | WASD |
| Right stick | Numpad 8, 4, 2, 6 with Num Lock |
| LB / RB | Q / E |
| LT / RT | Shift / Space |
| Stick clicks | C / V |

## Troubleshooting and development

- If a command is missing, run `where node git clang clang++ lld-link cmake ninja cl` in the x64 prompt. Check that clang, clang++ and lld-link are together in the LLVM bin folder.
- Run `node prepare.cjs` to test the input alone. Run `tests\run.cmd` in the x64 prompt to test vector packing and kernel object lifetimes without game files.
- Settings, local storage and the latest log are in `out\build\release\settings.toml`, `hdd\` and `logs\FIGHTNIGHTCHAMPION.log` respectively. Back up settings and storage before moving the build directory. The log is overwritten at startup.
- The SDK checkout is ignored. Preserve local SDK edits as reviewed patches under config. If an older SDK conflicts, back up and move sdk and out aside before rebuilding. Keep the reviewed addresses in config/game.toml.
- Share reproduction steps and short, redacted error excerpts. Never commit game files, generated code, builds, saves, captures or crash dumps.

The SDK and its template are credited under [TGP482's MIT license](SDK-LICENSE). See the downloaded sdk/THIRD_PARTY.txt for dependency notices. This project is unaffiliated with EA or Xbox.
