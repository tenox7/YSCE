# YSFlight Community Edition (YSCE)

![YSCE on HP-UX 11.11, HP 9000/785](Documentation/Images/ysce_hpux11.png)

This repository is home to the YSFlight Community Edition fork of YSFlight. If you are interested in joining the project, please email Current Repository maintainer Nodoka Hanamura at nodo-at-kahanamura.com (temporary) or contact any of the current YSCEDC contributors on YSFlight Headquarters (https://www.ysfhq.com/).

# DISCLAIMER

This repository, nor the YSCEDC (YSFlight Community Edition Development Committee) is not supported, funded, endorsed or otherwise approved by Soji Yamakawa. YSCE Intends solely to be a modernization and revision of YSFlight whilst retaining its' ease of access (in regards to low end hardware) and ease of use (in regards to knowledge needed to play). YSCEDC is not administrated, maintained or otherwise under the authority of any community website, group or other organization. YSCE is intended to be a greater community project to revise the platform for the benefit of all members of the YSFlight community regardless of nationality or other status.

YSCEDC claims no responsibility or liability for use of this code and compiled software by the end user and is provided AS-IS WITH NO WARRANTY WHATSOEVER.

YSCEDC encourages all end users to report any bugs or issues to the YSCE Repository Issues section.

Please do not issue bug reports relating to YSCE to the main YSFlight repository unless you can replicate issues with the stock YSFlight version.

Current YSCEDC Contributors (Code, Design, Advisory):
* Violet 
* Decaff42
* Nodoka Hanamura
* Krux
* Ace Lord
* HawkbitAlpha
* Kubson
* Vertex
* Doomsday
* Indy
* Hornet
* Skipper
* pasutisu (Mofumofu)
* JOBBIN

To compile YSCE at this time, please follow the instructions below.

## Compile Instruction
Prequisites are:
* CMake
* Any CMake-compatible compiler
* The YSCE Public Libraries (Fork of YSFLIGHT Public Libraries)

Open your preferred terminal client and input the following commands in your build area:

```
git clone https://github.com/YSCEDC/ysce_public.git
git clone https://github.com/YSCEDC/YSCE.git
cd YSCE
mkdir build
cd build
cmake ../src
cmake --build . --config Release --parallel
```

CMake looks for a sibling directory named `ysce_public`.

## Optional: R36S handheld port (Linux only)

An SDL2 window/game-pad backend and a native EGL/GLES2 renderer for the R36S
handheld (Mali-G31, dArkOS/PortMaster), originally by therooftopprinz. Both
options are OFF by default. A default build is not changed by them.

* `-DYSFLIGHT_USE_SDL=ON`: SDL2 window and game-pad backend instead of X11/GLX,
  plus the handheld controls (pad menu cursor, quit hot key, auto-trim toggle,
  HUD/panel cycle on key 9, FPS toggle on key Y). Needs SDL2 development files.
* `-DYSFLIGHT_NATIVE_GLES2=ON`: native EGL/GLES2 renderer and the Mali
  performance path (per-vertex shading, opaque scenery shader, batched scenery,
  reduced shadow pass). Implies `YSFLIGHT_USE_SDL`. Needs EGL/GLESv2.

With either option the console server (`ysflight64_nownd`) is not built.

Build on (or cross-compile for) Linux aarch64, from the YSCE folder:

```sh
cmake -S src -B build-gles2 -DYSFLIGHT_NATIVE_GLES2=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-gles2 --target ysflight64_gl2 --parallel
```

Packaging: rename `ysflight64_gl2` to `ysflight64_gles2`, copy
`art/ctlassign.cfg` into the runtime `config/` folder, and use `port/YSCE.sh`
as the PortMaster launcher.

Run-time switches (handheld build): `YSGL_PERPIX=1` (per-pixel shading and
shadow maps), `YS_SHADOW_CASCADES`, `YS_SHADOW_MAP_SIZE`, `YSGL_OPAQUE_FAST=0`,
`YS_DNM_PREP_CACHE=0`, `YSFPSLOG=1`.
