# YSCE Ultimate

All-inclusive build of YSFlight Community Edition. Base: `YSCEDC/YSCE` master, plus
unmerged pull requests, upstream development branches and community fork work.

Library repo: `ysce_public`, branch `ultimate` (must sit next to this repo, or inside it as `ysce_public/`).

## Build (macOS)

```
brew install cmake ninja nlohmann-json
cmake -B build -S src -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build              # universal (arm64 + x86_64), macOS 11+
cmake --build build --target dmg # build/main/YSFlightCE.dmg
```

Signing and notarization (optional):

```
export MACOS_SIGN_IDENTITY="Developer ID Application: NAME (TEAMID)"
xcrun notarytool store-credentials ysce-notary --apple-id ... --team-id ... --password ...
export MACOS_NOTARY_PROFILE=ysce-notary
cmake --build build --target dmg
```

Without `MACOS_SIGN_IDENTITY` the DMG is ad-hoc signed. CI uses secrets
`MACOS_CERT_P12`, `MACOS_CERT_PASSWORD`, `APPLE_ID`, `APPLE_TEAM_ID`, `APPLE_APP_PASSWORD`.

## Included (YSCE)

| Source | What |
|---|---|
| tenox7 PR #109 | macOS build fix, DMG target, universal binary |
| tenox7 PR #110 | Fix crash on close |
| tenox7 PR #111 | Live map overlay (D toggle, E / Shift+E zoom) |
| tenox7 PR #112 | Menu responsiveness, faster frustum culling |
| tenox7 fork | Merge of Big-bugfix-bundle, hardened-runtime plugin loading |
| upstream `Big-bugfix-bundle` | Large bugfix set (version 20260114) |
| upstream `Quality-of-Life-updates` | 3-axis ghost view, key-assign lists only present joysticks |
| upstream `Code-cleanup` | Weapon cleanup, game folder reorg, [SOJI] stock prefix, more fixes |
| upstream `add-clock-impl` | YsClock / FsTime world clock (ported from Win32 GetTickCount to std::chrono) |
| Skipper PR #77 day/night cycle | Opt-in (`DAYLENG` min, `DAYTIME` rad; config dialog). Moon commit and global sky/cloud rewrites left out |
| therooftopprinz R36S port | SDL2 + GLES2 handheld build, opt-in, Linux only: `-DYSFLIGHT_NATIVE_GLES2=ON` (or `-DYSFLIGHT_USE_SDL=ON`). See readme.md |
| upstream `radar-altimiter` | Radar altimeter |
| upstream `hud-colours` | HUD colour option (finished: config, dialog, 2D + 3D HUD) |
| upstream `update-gitignore`, `camera-zoom-stick-fix` | (camera fix already superseded upstream) |
| WickedSmoke PR #107 | std::string incomplete-type fix (Fedora 41) |
| Skipper PR #54 | Accept 2015+ client versions |
| Skipper `high-g-sound-effects` | Over-G breathing alarm (+ macOS / Linux mapping, precedence fix) |
| iateacake PR #113, `implement-artifact-upload` | CI: Windows build + artifacts (now also Linux, macOS DMG, tag releases) |
| adyoull/riscos-ysflight | Missing includes, unaligned network floats (ARM), quiet formation AP, optional server list `-DYS_NO_SERVER_LIST=ON` |
| this branch | Xcode 26 / CMake 4 fixes, python3, system curl fallback, signing + notarization script |
| this branch | Fix carrier/aircraft .dat paths uppercased (failed on case-sensitive disks); fix live map flicker on GL2 |

## Included (ysce_public)

| Source | What |
|---|---|
| tenox7 PR #12 | Fix crash on exit |
| WickedSmoke PR #11 | Incompatible-pointer-type fixes |
| upstream `Little-bugfix-branch` | DNM loading fixes, sign function |
| upstream `renderer-improvements` | Threaded polygon-buffer rebuild (clang fix added) |
| upstream `public---joystick-no-lines` | PR #10 |
| therooftopprinz R36S port | SDL2 window backend, GLES2 renderer (guarded), GL state cache |
| Skipper fork | nownd sub-second timer |
| adyoull/riscos-ysflight | Binary STL unaligned float fix |
| this branch | CMake 3.5 minimum, clang 17 fixes |

## Not included

| Source | Why |
|---|---|
| upstream `flare-rebalance` (2023) | Clashes with 2026 weapon rewrite; port of missile seeker/guidance part stopped by a safety check. Merge by hand if wanted |
| upstream `file-reorganize`, `function-reorganize` | Pure source move + WIP refactor; author notes "OGL2 startup broke" |
| ysce_public `ysarray-vector-port` | WIP, does not compile |
| Skipper `Contrails` | Prototype: draws only with smoke on, prints every frame |
| Skipper `Sound-testing` | Windows-only stereo panning WIP |
| Skipper `my-main`, `YSRP` | Private server mod; any client can switch server mode |
| Skipper 2023 cloud-layer netcode (b4e183f) | WIP, loop bug; upstream has legacyNetcode detection |
| PR #18 ghost shadow | Already in master |
| PR #21 GUI/logo | Closed by author, personal branding |
| PR #73 ysflight.org links | Rejected by maintainers |
| Hackthic/YSCE | Unrelated website project |
