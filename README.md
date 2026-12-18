# World of Padman: Console Ports

![Language](https://img.shields.io/badge/Language-C-555555?style=flat-square)
![License](https://img.shields.io/badge/License-GPLv2-orange?style=flat-square)
![Status](https://img.shields.io/badge/Status-Work%20in%20Progress-yellow?style=flat-square)

<p align="center">
  <img src="https://worldofpadman.net/wp-content/uploads/news_wop170-widescreenhud01-728x409.jpg" alt="World of Padman gameplay" width="600" />
</p>

Unofficial ports of [World of Padman](https://worldofpadman.net) (WoP) `v1.7.0` for jailbroken **Nintendo Wii U**, **Sony PlayStation 4**, and **Sony PlayStation 5**.

World of Padman is a freeware cartoon-style first-person shooter (see [YouTube](https://www.youtube.com/watch?v=To_WC53CpDc)) built on a modified [ioquake3](https://ioquake3.org) engine. Instead of fighting in dark sci-fi corridors, players battle as miniature action figures in giant everyday environments like kitchens, gardens, airplanes, and bedrooms across game modes such as Free For All, Last Pad Standing, Capture the Lolly, Spray Your Color, and Big Balloon.

**Community Meet-Ups:** For multiplayer sessions and community news, join the official [World of Padman Discord Server](http://discord.worldofpadman.net).

## Table of Contents

- [Platform Status & Supported Features](#platform-status--supported-features)
- [Installation & Data Files](#installation--data-files)
- [Controls](#controls)
- [Known Limitations](#known-limitations)
- [Building from Source](#building-from-source)
- [AI-Assisted Development Setup](#ai-assisted-development-setup)
- [Credits](#credits)
- [Legal](#legal)


## Platform Status & Supported Features

| Feature | Wii U | PS4 | PS5 |
| :--- | :---: | :---: | :---: |
| **Single Player against bots** | Working | Working | Working |
| **Multiplayer (LAN & Online)** | Working | Working | Working |
| **Map Download from Servers** | Working | Working | Working |
| **Optional Aim Assist & 180° Turn** | Working | Working | Working |
| **On-Screen Keyboard (OSK)** | Working | Working | Working |
| **External USB/BT Keyboard** | Working | Working | Working |
| **External USB/BT Mouse** | Not supported | Working | Working |
| **GamePad Touchscreen** | Working | N/A | N/A |
| **VoIP** | Experimental | Planned | Experimental |

Tested on retail hardware:
- **Nintendo Wii U:** FW `5.5.5E` running Aroma CFW
- **Sony PlayStation 4 Pro:** FW `9.00` running GoldHEN
- **Sony PlayStation 5 Slim:** FW `7.61` running kstuff-ng and ShadowMountPlus

## Installation & Data Files

### 1. Prerequisite: Jailbroken Console
- **Nintendo Wii U:** Install [Aroma CFW](https://aroma.foryour.cafe) following the [Wii U Hacks Guide](https://wiiu.hacks.guide). For troubleshooting, see the [GBAtemp Wii U Forum](https://gbatemp.net/forums/nintendo-wii-u.245).
- **Sony PS4 & PS5:** [GoldHEN](https://ko-fi.com/s/3aa1f4d1f0) on PS4; [kstuff-ng](https://github.com/EchoStretch/kstuff-ng/releases) and [ShadowMountPlus](https://github.com/drakmor/ShadowMountPlus/releases) on PS5. Check current jailbreak compatibility of your firmware and installation guides on [Modded Warfare's YouTube channel](https://www.youtube.com/MODDEDWARFARE).

### 2. Game Assets Setup
Original World of Padman game data is **not** included in this repository.

1. Download the free **World of Padman 1.7.0 Unified Zip** from [worldofpadman.net/download](https://worldofpadman.net).
2. Extract all official `.pk3` archives **and** `.cfg` config files into your console's WoP data directory:
   - **Wii U:** `sd:/wop/wop/`; `wop.wuhb` goes to `sd:/wiiu/apps/wop/`
   - **PS4:** `/data/wop/wop/` (install `CUSA99517.pkg` via GoldHEN Package Installer)
   - **PS5:** `/data/homebrew/PPSA99517/wop/` (copy `sce_module/`, `sce_sys/` and `eboot.bin` to `/data/homebrew/PPSA99517/`)
3. *Optional:* Custom maps or mods (e.g. from [ModDB](https://www.moddb.com/games/world-of-padman)) can be placed in separate subdirectories alongside `wop/` (such as `wop/<modname>/`) and loaded via the in-game **Mods** menu.

Expected directory layout:
```text
<basepath>/                  # sd:/wop (Wii U) | /data/wop (PS4) | /data/homebrew/PPSA99517 (PS5)
├── wop/
│   ├── autoexec.cfg         # Optional user overrides
│   ├── default.cfg
│   ├── wop_001_1.7.0.pk3
│   ├── wop_botfiles_1.7.0.pk3
│   ├── ...
│   └── wop_vm_1.7.0.pk3
└── <custom-mod>/            # Optional mod folder
    └── custom.pk3
```

#### Console Default Settings (`autoexec.cfg`)
Even without a custom `autoexec.cfg`, the builds boot with pre-configured defaults tailored for TV play:

- **Player & Server Identity:** `name` uses your console profile name (fallback `Wii-U-Player`, `PS4-Player`, or `PS5-Player`), and `sv_hostname` defaults to `Wii-U-Server`, `PS4-Server`, or `PS5-Server`.
- **Bots & Match Flow:** `bot_minplayers "5"` (`"0"` = off), `g_spSkill "2"` (normal difficulty), and `bot_nochat "0"` (`"1"` = muted).
- **Online & Compatibility:** `cl_allowDownload "1"` (`"0"` = off) and `sv_pure "0"` (`"1"` = pure server).
- **Voice Chat (Wii U & PS5):** `cl_voip "1"` (`"0"` = off), `cl_voipUseVAD "0"` (`"0"` = push-to-talk, `"1"` = hands-free voice activation), `cl_voipShowMeter "1"`, `cl_voipVADThreshold "0.18"`, `cl_voipCaptureMult "2.0"`, and `cl_voipGainDuringCapture "0.18"` (PS5).
- **On-Screen Readability:** `con_scale "2"` on Wii U & PS4 and `con_scale "4"` on PS5 (4K).
- **Controller & Aim Assist:** Enabled by default (`cl_aimAssist "1"`; see [Controls](#controls) for detailed tuning options).

To override any setting permanently, create `<basepath>/wop/autoexec.cfg` using `seta <cvar> "<value>"` (or change values temporarily via the in-game console / On-Screen Keyboard):

```cfg
// Player identity shown in scoreboard and multiplayer
seta name "MyUserName"

// Game defaults
seta sv_hostname "MyServerName"
seta bot_minplayers "5"          // Minimum players per match ("0" = off)
seta g_spSkill "2"               // Bot skill (1 = easy, 2 = medium, 3 = hard, 4 = nightmare)
seta bot_nochat "0"              // Bot chat messages ("0" = on, "1" = muted)

// Online & downloads
seta cl_allowDownload "1"        // Automatic custom map/pk3 downloads ("0" = off, "1" = on)
seta sv_pure "0"                 // Non-pure server required for aim assist ("0" = off, "1" = on)

// Voice chat (Wii U & PS5)
seta cl_voip "1"                 // Voice chat ("0" = off, "1" = on)
seta cl_voipUseVAD "0"           // "0" = push-to-talk, "1" = hands-free voice activation
seta cl_voipShowMeter "1"        // On-screen microphone volume meter ("0" = off, "1" = on)
seta cl_voipVADThreshold "0.18"  // Speech activation threshold (0.0-1.0)
seta cl_voipCaptureMult "2.0"    // Microphone capture volume multiplier
//seta cl_voipSendTarget "all"   // Target: "all", "team", "crosshair", "attacker", "spatial", or "none"

// Console and chat text scale ("2" for 1080p, "4" for 4K)
seta con_scale "2"
```


## Controls

**Notes:**
- All consoles support a built-in **On-Screen Keyboard (OSK)** for console commands, chat, and text input fields.
- **PS4** and **PS5** also support USB/Bluetooth **mouse and keyboard** input simultaneously alongside the controller.
- **Wii U** supports USB **keyboard** input. USB mouse input is not implemented because Cafe OS lacks a standard OS-level HID mouse API.

| Wii U | PS4 / PS5 | In-Game Action | Menu / UI Action |
| :--- | :--- | :--- | :--- |
| **Left Stick** | **Left Stick** | Move / Strafe | Move Cursor |
| **Right Stick** | **Right Stick** | Look / Aim | — |
| **L** | **L1** | Zoom (`+zoom`) | — |
| **ZL** | **L2** | Jump (`+moveup`) | — |
| **R** | **R1** | Use Holdable Item (`+button2`) | — |
| **ZR** | **R2** | Fire Weapon (`+attack`) | — |
| **A** | **`✕`** | Jump (`+moveup`) | Select / Confirm / Open OSK (on text fields) |
| **B** | **`◯`** | Crouch (`+movedown`) | Back / Cancel |
| **Y** | **`△`** | Next Weapon (`weapnext`) | Toggle Console (Wii U) |
| **X** | **`□`** | Previous Weapon (`weapprev`) | — |
| ⬆️ | ⬆️ | Push-to-Talk (`+voiprecord`) | Navigate Up |
| ⬇️ | ⬇️ | Music Player (`wop_music`) | Navigate Down |
| ⬅️ | ⬅️ | Item Help (`ui_help item`) | Navigate Left |
| ➡️ | ➡️ | Gametype Help (`ui_help gametype`) | Navigate Right |
| **L3** | **L3** | Scoreboard (`+scores`) | — |
| **R3** | **R3** | Hold: Scoreboard (`+scores`) / Tap: 180° Quick-Turn (`turn180`) | — |
| **`−`** | **Touchpad Click** | Scoreboard (`+scores`) | — |
| **`+`** | **Options** | In-Game Menu / Escape | Close Menu |
| **L + R** | **L1 + R1** | Toggle Console Aim Assist | — |
| **L3 + Y** | **L3 + `△`** | Toggle Developer Console | Toggle Developer Console |
| **L3 + B** | **L3 + `◯`** | Toggle On-Screen Keyboard (OSK) | Toggle On-Screen Keyboard (OSK) |

### Aim Assist & Controller Tuning (`autoexec.cfg`)
- Optional console **Aim Assist** and **180° Quick-Turn** work only on non-pure servers (`sv_pure 0`, including local bot matches and LAN games).
- Fine-tune Aim Assist and analog stick/trigger dead zones in `<basepath>/wop/autoexec.cfg` or via the in-game console (`0.0` to `0.95` for dead zones, saved automatically):

| Cvar | Default | Description |
| :--- | :--- | :--- |
| `cl_aimAssist` | `1` | Aim assist mode (`"0"` = off, `"1"` = always on, `"2"` = only when zoomed/ADS) |
| `cl_aimAssistAngle` | `10` | Detection cone in degrees around crosshair (`1`–`45`) |
| `cl_aimAssistStrength` | `1.0` | Magnetic pull strength (`0.0`–`3.0`) |
| `cl_aimAssistMaxRate` | `180` | Maximum tracking speed in degrees per second (`10`–`1080`) |
| `stick_move_deadzone` | `0.15` | Inner dead zone for left movement stick (`0.0`–`0.95`) |
| `stick_look_deadzone` | `0.15` | Inner dead zone for right camera/aim stick (`0.0`–`0.95`) |
| `trigger_deadzone` | `0.25` | Only for PS4 / PS5: Activation threshold for analog L2/R2 triggers (`0.0`–`0.95`, *Wii U ZL/ZR are digital*) |

```cfg
// Example controller & aim assist tuning in <basepath>/wop/autoexec.cfg
seta sv_pure "0"
seta cl_aimAssist "1"            // "0" = off, "1" = always on, "2" = only when zoomed/ADS
seta cl_aimAssistAngle "10"      // Detection cone in degrees around crosshair (default "10", max "45")
seta cl_aimAssistStrength "1.0"  // Pull strength (0.0 to 3.0, default "1.0")
seta cl_aimAssistMaxRate "180"   // Maximum tracking speed in deg/s (10 to 1080, default "180")

// Stick & trigger dead zones (0.0 to 0.95)
seta stick_move_deadzone "0.15"
seta stick_look_deadzone "0.15"
seta trigger_deadzone "0.25"     // PS4/PS5 analog L2/R2 triggers
```


## Known Limitations

**Wii U:**
- Booting into the main menu takes around 30 seconds due to the Wii U's SD card read bandwidth when indexing and decompressing the `.pk3` archives (with a brief black transition screen between the Cafe OS splash screen and the GX2 renderer initialization).
- **First startup and first load of maps take longer** while `texcache.bin` is generated on the SD card; subsequent map switches are faster.
- Framerate is mostly between 30 and 60 fps but may drop to 20 fps in large, wide-open maps.
- World textures are downscaled to `256x256` (skyboxes to `512x512`, GUI wallpapers up to `1024px`) to fit Cafe OS memory constraints and improve loading times and framerate.
- No external mouse support.
- Wii Remote + Nunchuk untested.
- VoIP via GamePad microphone is experimental.

**PS4:**
- Framerate is usually 60 fps but may drop in large, wide-open maps.
- VoIP via external mic is not implemented yet.
- Opening **Setup** and subsequent submenus from the in-game pause menu on very large maps such as *Trashmap* can cause menu icons/images to go missing due to texture memory limits; configure settings from the main menu before starting a match as a workaround.

**PS5:**
- VoIP via DualSense is experimental.


## Building from Source

Host build environment tested on **Debian 13 (trixie)** with `cmake`, `ninja-build`, `glslang-tools` (`glslangValidator` for Vulkan SPIR-V shaders), and a host C compiler (`gcc` or `clang`) for build-time tools (`bintoc`, `stringify`, `shadertool`).

### Wii U (`devkitPro` / `wut`)
Requires [devkitPro](https://devkitpro.org) with `devkitPPC`, `wut`, and Wii U portlibs (`ppc-zlib`, `ppc-libvorbisidec`, `ppc-libogg`, `ppc-libopenal`, `ppc-sdl2`, `ppc-libopus`).

```bash
export DEVKITPRO=/opt/devkitpro
export DEVKITPPC=${DEVKITPRO}/devkitPPC
export WUT_ROOT=${DEVKITPRO}/wut
export PATH=${DEVKITPPC}/bin:${DEVKITPRO}/tools/bin:${PATH}

cmake -S . -B build-wiiu -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/wiiu.cmake
cmake --build build-wiiu -j$(nproc)
```
Produces `build-wiiu/wop.rpx` and `build-wiiu/wop.wuhb`.



### PS4 (`OpenOrbis PS4 Toolchain`)

```bash
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
export OO_PS4_TOOLCHAIN=/path/to/OpenOrbis-PS4-Toolchain
export PATH=${OO_PS4_TOOLCHAIN}/bin/linux:${PATH}

cmake -S . -B build-ps4 -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/ps4.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-ps4 -j$(nproc)
```
Produces `build-ps4/CUSA99517.pkg` automatically via `code/ps4/package-pkg.sh`.


### PS5 (`PS5 Payload SDK` + Vulkan)
Requires [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) and [PS5_Vulkan](https://github.com/mihawk-99/PS5_Vulkan) (for Vulkan headers and static `libopus`).

```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
export PS5_VULKAN_DIR=/path/to/PS5_Vulkan

cmake -S . -B build-ps5 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchains/ps5.cmake \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-ps5
```
Produces the ready-to-deploy title directory `build-ps5/PPSA99517/` (`eboot.bin` and `sce_sys/`).


## AI-Assisted Development Setup

These ports started from the question: *Can an LLM running locally on a jailbroken PlayStation 5 assist in porting World of Padman to the Nintendo Wii U?*

- **Local Inference Server:** Jailbroken PS5 running [PS5LM](https://github.com/cobanov/PS5LM) (`llama.cpp` Vulkan backend, ~11.4 GB available VRAM) hosting quantized open-weight coding models (`Ternary-Bonsai-2.5-27B-Q2_0.gguf` and `Qwen3.5-9B-Coder-Q5_K_M.gguf`).
- **IDE & Agent:** VS Code on Debian 13 with *Cline* connected to the local PS5 endpoint for repository edits, builds, and console deployment.
- **Architectural Co-Pilot:** Cloud LLM used for compiler/linker diagnostics, memory-budget analysis, and structuring small, hardware-verifiable patches.

> **Key Takeaway:** Running a quantized coding model on a PS5 is no "one-shot vibe coding" magic. It is slower and more limited than large cloud agents, so vague prompts quickly lead to loops. Disciplined context and token management make all the difference: strict `.clinerules`, modular `SKILL.md`s, and small tasks with tight build-and-hardware feedback loops keep local inference productive. Don't do it! It's not fun.


## Credits

**General**:
- [World of Padman](https://worldofpadman.net) & [PadWorld Entertainment](https://worldofpadman.net/about/team/)
- [mgerhardy](https://github.com/mgerhardy) for long-term maintenance of the engine on [github](https://github.com/PadWorld-Entertainment/worldofpadman)
- id Software & the [ioquake3](https://ioquake3.org) team for the underlying engine
- [Covid-19 pandemic](https://en.wikipedia.org/wiki/COVID-19_pandemic) for making me buy a Wii U as the first gaming console I ever owned
- [GBAtemp.net](https://gbatemp.net) for helping me modding it
- [Stray](https://annapurnainteractive.com/games/stray): the only reason I bought a PS4 in the first place
- [PS5LM](https://github.com/cobanov/PS5LM) for finally having a reason to put my PS5 to use
- [Drum and Bass](https://www.youtube.com/watch?v=-rULmvm48_o) and [Hard Rock](https://www.youtube.com/watch?v=GRBOrXvRiSc)

**Wii U**:
- [ioQuake3-U](https://github.com/Mayo1970/ioQuake3-U) by Mayo1970
- [devkitPro](https://devkitpro.org) & the [wut](https://github.com/devkitPro/wut) contributors for the Wii U toolchain
- [Maschell](https://github.com/maschell) (Aroma), [GaryOderNichts](https://github.com/GaryOderNichts), [FIX94](https://github.com/fix94)

**PS4**:
- [ioQuake3-PS4](https://github.com/Mayo1970/ioQuake3-PS4) by Mayo1970
- [OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) team for the PS4 toolchain & psbc for shader compilation
- [SiSTR0](https://github.com/SiSTR0) (GoldHEN), [LightningMods](https://github.com/LightningMods), [theflow0](https://github.com/theofficialflow), [SpecterDev](https://github.com/specterdev) & [sleirsgoevy](https://github.com/sleirsgoevy)
- [Modded Warfare](https://www.youtube.com/MODDEDWARFARE)

**PS5**:
- [PS5_Quake3e](https://github.com/griches/PS5_Quake3e) by Gary Riches
- [John Törnblom](https://github.com/john-tornblom) for the PS5 Payload SDK & loaders
- [LightningMods](https://github.com/LightningMods) (etaHEN), [EchoStretch](https://github.com/EchoStretch) (kstuff-ng), [drakmor](https://github.com/drakmor) (ShadowMountPlus), [sleirsgoevy](https://github.com/sleirsgoevy) & [theflow0](https://github.com/theofficialflow)
- [Modded Warfare](https://www.youtube.com/MODDEDWARFARE)


## Legal

- **Source Code:** Derived from [ioquake3](https://ioquake3.org), [ioQuake3-U](https://github.com/Mayo1970/ioQuake3-U), [ioQuake3-PS4](https://github.com/Mayo1970/ioQuake3-PS4), [PS5_Quake3e](https://github.com/griches/PS5_Quake3e), and [World of Padman](https://github.com/PadWorld-Entertainment/worldofpadman), distributed under the **GNU General Public License v2.0 (GPLv2)**. See `COPYING.txt` for full license terms.
- **Game Assets:** All World of Padman maps, models, textures, sounds, and `.pk3` files remain the intellectual property of their respective creators and are **not** licensed under the GPLv2. They are excluded from this repository and must be supplied separately by the user.

---
---

# World of PADMAN Readme

[![GitHub tag](https://img.shields.io/github/v/tag/padworld-entertainment/worldofpadman?logo=github)](https://github.com/PadWorld-Entertainment/worldofpadman/tags)
[![GitHub release](https://img.shields.io/github/v/release/padworld-entertainment/worldofpadman?logo=github)](https://github.com/PadWorld-Entertainment/worldofpadman/releases/latest)
[![GitHub workflow](https://github.com/padworld-entertainment/worldofpadman/actions/workflows/build.yml/badge.svg)](https://github.com/PadWorld-Entertainment/worldofpadman/actions)
[![GitHub milestone](https://img.shields.io/github/milestones/progress-percent/padworld-entertainment/worldofpadman/5?logo=github)](https://github.com/PadWorld-Entertainment/worldofpadman/milestone/5)

[![Discord online](https://img.shields.io/discord/590829990514262038?label=join&logo=discord&style=social)](http://discord.worldofpadman.net)
[![Twitter follower](https://img.shields.io/twitter/follow/worldofpadman?label=follow&style=social)](https://twitter.com/world_of_padman)
[![Subreddit subscriber](https://img.shields.io/reddit/subreddit-subscribers/worldofpadmanreloaded?label=subscribe&style=social)](https://www.reddit.com/r/worldofpadmanreloaded/)
[![YouTube subscriber](https://img.shields.io/youtube/channel/subscribers/UC5lcgR3xEVPwC6E1sKk2rBQ?label=subscribe&style=social)](https://www.youtube.com/channel/UC5lcgR3xEVPwC6E1sKk2rBQ)

[![image](https://worldofpadman.net/wp-content/uploads/wop_header01.png)](https://worldofpadman.net)


World of PADMAN is an incredibly carefully designed and colorful freeware fun shooter for young and young-at-heart people, created by cartoonist and illustrator ENTE and the WoP team, aka. [PadWorld Entertainment](https://worldofpadman.net/about/team/). For more information about the game please visit the official [World of PADMAN website](https://worldofpadman.net). All notable changes to this game are documented in [CHANGELOG.md](CHANGELOG.md).

## License

The WoP Team (PadWorld Entertainment) agrees that any commercial use of World of PADMAN and its individual works of art created by PadWorld Entertainment is prohibited without express consent and permission in written form. Further information and regulation is provided in [COPYING.md](COPYING.md).

The source code of World of PADMAN is published under the [GNU General Public License (Version 2, June 1991)](GPL-2.0.md) and the corresponding rules apply. This does not apply to World of PADMAN's individual works of art such as maps, textures, models, sounds, etc. These assets are the property of their respective authors and are protected by copyright.

Some parts of World of PADMAN were created with contents acquired by PadWorld Entertainment from various sources, with licenses that allow its use and modification. For more information about third-party content used in World of PADMAN and related licenses, please refer to [LICENSES.md](LICENSES.md).

## MapPack

[MAPPACK.md](MAPPACK.md) lists all the maps included in the Community Map Pack, as well as the licenses and terms of use chosen by the original authors. This allows PadWorld Entertainment to bundle and release these maps with the World of PADMAN game, and to make changes if necessary. If you would like to include your map, please contact us. A license that allows us to make necessary adjustments to the current WoP development status, such as [CC-BY-NC](https://creativecommons.org/licenses/by-nc/4.0/), is a basic requirement. Additionally, the changelog section documents all notable changes to this map pack.

## Security

**Please do not report security vulnerabilities through public GitHub issues.** If you believe you have found a security vulnerability in any of our repositories please follow instructions provided in [SECURITY.md](SECURITY.md).

## Contributing

If you want to contribute to the further development of World of PADMAN by creating issues or pull requests, please see the information in [CONTRIBUTING.md](CONTRIBUTING.md). PadWorld Entertainment follows and applies the Code of Conduct as described in [Contributor Covenant,
version 2.1](https://www.contributor-covenant.org/version/2/1/code_of_conduct).

## Credits

World of PADMAN is powered by a modified id Tech 3 graphics engine based on [ioquake3](https://ioquake3.org/) and has all the associated features. We would like to thank everyone who contributed to the [ioq3 project](https://github.com/ioquake/ioq3). Since 2001, various programmers have contributed to the source code of World of PADMAN.

* Stefan Langer
* [Uwe Koch](https://github.com/seldomU)
* [Martin Gerhardy](https://github.com/mgerhardy)
* [Thilo Schulz](https://github.com/thiloschulz)
* Herby
* [Niklas Link](https://github.com/robo9k)
* Paul Rabe
* [Kai Bergmann](https://github.com/kai-li-wop)

## Building from source

Make sure that you've cloned the repository with [git-lfs](https://git-lfs.com/) installed.

The dependencies for World of PADMAN are bundled in this repository. Usually you don't have to install any other dependency - just the compiler and [cmake](https://cmake.org/).

If you are using an IDE with direct cmake support (e.g. [vscode](https://code.visualstudio.com/)), you don't have to run cmake from the command line. For everyone else:

```sh
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=install
cmake --build .
cmake --install .
```

There is a more detailed guide available at [worldofpadman.net](https://worldofpadman.net/en/tutorials/compiling-wop-with-cmake-in-vs-code/).
