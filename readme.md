# YSFlight Community Edition (YSCE)

This repository is **therooftopprinz's** copy of [YSCEDC/YSCE](https://github.com/YSCEDC/YSCE) with an R36S-oriented SDL2 / native GLES2 port. It is not the official YSCEDC tree.

**Companion libraries:** [therooftopprinz/ysce_public](https://github.com/therooftopprinz/ysce_public) (SDL2 window backend, GLES2 shaders, GL state cache).

Working branch: `r36s-sdl-port`.

---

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
git clone https://github.com/therooftopprinz/ysce_public.git
git clone https://github.com/therooftopprinz/YSCE.git
cd YSCE
git checkout r36s-sdl-port
mkdir build
cd build
cmake ../src
cmake --build . --config Release --parallel
```

CMake looks for a sibling directory named `ysce_public`.

## Build (SDL + desktop GL1)

```sh
git clone -b r36s-sdl-port https://github.com/therooftopprinz/ysce_public.git
git clone -b r36s-sdl-port https://github.com/therooftopprinz/YSCE.git
cd YSCE
mkdir -p build-sdl && cd build-sdl
cmake -S ../src -B . -DYSFLIGHT_USE_SDL=ON -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel
```

Binary: `build-sdl/main/ysflight64_gl1`

## Build (native GLES2 / R36S-style)

```sh
cmake -S ../src -B build-gles2 \
  -DYSFLIGHT_NATIVE_GLES2=ON \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-gles2 --target ysflight64_gl2 --parallel
```

Copy `art/ctlassign.cfg` into the runtime `config/` next to the binary before flying on a handheld. Use `port/YSCE.sh` as the PortMaster launcher.
