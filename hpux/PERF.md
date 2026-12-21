# HP-UX speed notes (2026-12-20)

Reference for agents working on YSCE on HP-UX, and on other OpenGL programs
on the same HP (etchdown, drive).

Machine: HP 9000/785, 2 CPUs, HP-UX 11.11, VISUALIZE FX card (PCI 103c:1008).
HP OpenGL 1.1 Revision 1.48, renderer string `lib35acda30`. Visual 0x26:
TrueColor, 24 bits, 24-bit depth, double buffered, direct rendering.

## Results

Demo (`-demoforever`), window 960x720, fps (mean of 5 s values, load left out).
The demo picks random scenes: runs differ by about 30%.

| Settings | fps |
|---|---|
| Detailed (the default before) | 8.8 |
| Detailed, no anti-aliasing | 11.3 |
| Detailed, flat clouds | 18.2 |
| Fast mode | 32.6 |
| Fast mode, now the default (no flight.cfg) | 31.5 |
| Fast mode, window 480x360 | 58.3 |

Menu: CPU use about 30% before, 8% after (title picture cache).

## Settings benchmark (2026-12-20)

`hpux/tools/bench.sh` with fixed scenes, fps = mean of 30 s after the start:
- runway: `-freeflight F-18E_SUPERHORNET AOMORI MISAWA_RW10`, cockpit view.
  Runs repeat to 0.1 fps.
- air: `-freeflight F-18E_SUPERHORNET AOMORI NORTH10000_01`, outside view (F2),
  pointer in the middle (mouse = stick). Runs repeat to 0.3 fps.

Each setting alone, on top of fast mode (the default), window 960x720:

| Setting (flight.cfg) | Runway | Air |
|---|---|---|
| Fast mode (no flight.cfg) | 17.6 | 42.5 |
| Ground texture `GDTEXTURE TRUE` | -1% | -3% |
| Runway light texture `RLTEXTURE TRUE` | 0 | 0 |
| Solid clouds `CLOUDTYPE SOLID` | -1% | -2% |
| No clouds `DRAWCLOUD FALSE` | 0 | 0 |
| Particle clouds `CLOUDTYPE PARTICLE` | -48% | -37% |
| Transparency `TRANSPARE TRUE` | 0 | 0 |
| Aircraft always detailed `AIRLVODTL 1` (or 0, auto) | -1% | -4% |
| Weapons on aircraft `DRAWORDIN TRUE` | -3% | -3% |
| Horizon gradient `HRIZNGRAD TRUE` | -4% | -10% |
| Shadows `DRWSHADOW TRUE` | -11% | -10% |
| Fog `DRAWFOG__ TRUE` (5 km or 20 km visibility: same) | -10% | -14% |
| Z-buffer quality 2 `ZBUFFQUAL 2` | -16% | -20% |
| Simple HUD `SIMPLEHUD TRUE` | +7% | +1% |
| Ground objects coarse `GNDLVODTL 2` | 0 | 0 |
| No instrument panel `NOINSTPNL TRUE` | 0 | 0 |
| No display lists `OGLSTCLUD/OGLSTEXPL/OGLSTWEPN FALSE` | 0 | 0 |
| Anti-aliasing `ANTIALIAS TRUE` (no multisample visual on HP) | 0 | 0 |
| Window 640x480 | +30% | +35% |
| Window 800x600 | +16% | +18% |
| Window 1024x768 | -5% | -5% |
| Window 1200x900 | -19% | -18% |

Sets of settings:

| Set | Runway | Air |
|---|---|---|
| Fast mode | 17.6 | 42.5 |
| Recommended: fast + GDTEXTURE, RLTEXTURE, CLOUDTYPE SOLID, TRANSPARE | 17.2 | 40.7 |
| Recommended, window 800x600 | 20.0 | 46.9 |
| Fastest: fast + SIMPLEHUD, DRAWCLOUD FALSE | 18.8 | 42.9 |
| Balanced: recommended + AIRLVODTL 1, DRAWORDIN | 16.9 | 37.5 |
| Pretty: balanced + HRIZNGRAD, DRWSHADOW | 15.0 | 31.7 |
| The user's flight.cfg (fast + fog, horizon gradient, ground texture) | 15.7 | 35.4 |
| Detailed mode (`SetDetailedMode`) | 5.1 | 9.5 |

Smoke (demo, 3 runs each, random scenes): too noisy to rank. Means: no smoke
46.9, circle 52.1, towel (fast default) 36.3, particle 35.8, solid 34.6,
noodle 27.3 fps. Only noodle is clearly slow. A fixed smoke test needs a key
for `FSBTF_SMOKE` (no default key; it is held down).

Why the runway is slower than the air: per frame 429 glCallList (16 ms) and
45% of CPU in the driver's word copies (`L$0copy_eight_words`): vertex data to
the card. Vertex arrays in place of display lists in
`ysglbuffermanager_gl1.cpp` were tried: no change (17.9 / 42.7). Reverted.

## Changes made (commit 6b73882)

1. `YSFLIGHT_DEFAULT_FAST_GRAPHICS` (set in `hpux11.mk`): `FsFlightConfig::SetDefault()`
   calls `SetFastMode()`, then turns on ground texture, runway light texture,
   solid clouds and transparency (the recommended set of the settings benchmark:
   17.1 fps on the runway, 40.2 in the air), and shows the frame rate.
   `fswindow.cpp`: the first window is 800x600, not 960x720 (+16%).
   With both: 20.0 fps on the runway, 46.9 in the air. A saved flight.cfg
   and prevwindowsize.cfg still win.
   Config dialog can select detailed.
2. GL1 `FsDrawTitleBmp` (`src/graphics/gl/fsopengl.cpp`) keeps the scaled title
   picture. Before, each menu redraw scaled it again with `YsBitmap::ScaleCopy`
   (bilinear, double math for each pixel, integer division): about 0.3 s a redraw.
   The cache key: pixel pointer, sizes, and a sum of 512 bytes of the picture.
3. `hpux/ysprof.c`: profiler and fps counter, see "How to measure".
4. Later (ysce_public 83aa91f): with `ANTIALIAS TRUE` (detailed mode sets it)
   the game asked only for a multisample visual; HP's GLX has none, so the
   game quit after "Chose visual.". Now it falls back to a plain visual.

## What costs (found with the profiler)

Detailed mode:
- 60% of CPU in the driver `lib35acda30.2`: `glTexCoord2fvGotPacket` 14%,
  `glVertex3fvGotPacketPrefetch` 12%, `glColor4fvGotPacket_noLM2` 7%.
- That is `FsParticleStore::Draw` (`src/graphics/gl/fsparticlegl.cpp`): particle
  clouds and smoke, textured blended triangles in immediate mode.
- The card is limited by pixel fill: a window of 1/4 the area gives about 1.8x fps.

Fast mode:
- Driver 59%, game 36%, division millicode 5.5% of CPU.
- GL calls a frame (YSFPS=2): Clear 5 (0.05 ms in all), CallList 90 to 260
  (1 to 8 ms), Begin 50 to 340, GetIntegerv 20 to 50, RasterPos 3, Flush 6.
- Clears: 1 full in `FsClearScreenAndZBuffer`, 4 depth clears in
  `FsSetCameraPosition(...,YSTRUE)` for the depth-range passes of `fssimulation.cpp`.
- `glXSwapBuffers`: about 0% of the time. No wait at the swap.
- The profiler gets about 50 samples a second of a possible 100: the process
  waits about half the time. Probably in the driver, for the card. Not proven.
- Game side: `YsCheckShellCollisionEx` 4.5%, `YsGetLargestTriangleFromPolygon3` 2%.

Driver function names past the exported ones can be wrong: a static function
without a symbol gets the name of the symbol before it. Example: `legoClear`
showed 12% of CPU, but `glClear` takes 0.05 ms a frame.

## The card (hpux/tools/glinfo.c, 800x600)

20000 small 2D triangles, a color for each vertex:

| Way | triangles a second |
|---|---|
| Immediate mode (glBegin/glVertex) | 1.23 M |
| Vertex arrays (glDrawArrays) | 1.29 M |
| Display list (glCallList) | 0.83 M |

- Display lists are the slowest here. Not tested with lighting or textures.
- Blended full-window quads: 180 Mpixels a second.
- Clear (color and depth) and swap: 0.35 ms.
- Extensions: GL_EXT_vertex_array, GL_EXT_polygon_offset, GL_EXT_texture_object,
  GL_EXT_subtexture, GL_EXT_copy_texture, GL_EXT_texture_edge_clamp,
  GL_EXT_generate_mipmap, GL_EXT_rescale_normal, GL_EXT_texture3D, GL_EXT_shadow,
  GL_EXT_depth_texture, GL_HP_occlusion_test, GL_HP_visibility_test,
  GL_HP_draw_array_set, GL_HP_texture_lighting, GL_HP_color_table.

PA-RISC has no integer divide instruction. `/` and `%` on integers call HP
millicode (`$$divU`, `$$divI`, `$$remU`; labels `normal`, `regular_seq`,
`neg_denom`, `pow2`) or libgcc `__divdi3`/`__moddi3` for 64 bits. Keep them out
of loops that run for each pixel or vertex.

## Not done, best first

1. GL2 `FsDrawTitleBmp` (`src/graphics/gl2.0/fsopengl2.0.cpp`, Mac/Windows/Linux):
   it scales again only when the window size changes, so a new title picture
   (one each 8 s) probably does not show. Use the GL1 cache key there.
2. Particles in detailed mode: fewer or smaller sprites (fill is the limit).
3. `ysce_public/src/ysglcpp/src/gl1/ysglbuffermanager_gl1.cpp` puts all shells in
   display lists. Vertex arrays were tried in the game: no change (see the
   settings benchmark). glinfo's numbers do not hold for the game's load.
4. Compiler: `-O2` now. `-O3` or `-mschedule=8000` not tried (driver-bound;
   a full build takes about 40 minutes).
5. PNG decode, byte by byte: about 0.3 s a title picture (`yspng.cpp`).
6. Where the process waits half the time: not found. gdb sampling or wall-clock
   samples (ITIMER_REAL, sent on to the main thread) could tell.

## For other projects

- etchdown `src/render/r_ogl.c` uses display lists, and drive has display list
  calls (`HW/Inc/hw_gl.h`):
  test immediate mode and vertex arrays on this card.
- etchdown `r_soft.c` (CPU renderer): integer division in a loop is slow here.
- `ysprof.c` profiles any HP-UX 64-bit program: link it in, no `-pg` needed.
- The GL wrappers in `ysprof.c` (fps, GL calls a frame) should work on any
  X11 Unix with `dlsym(RTLD_NEXT)`. Tested on HP-UX only.

## How to measure

The HP build links `hpux/ysprof.c`. Nothing runs without the variables.

CPU profile:
```
cd /home/ysce/YSCE/runtime
DISPLAY=:0 HOME=/ YSPROF=/tmp/prof.txt ./ysflight64_gl1 -demoforever &
kill -USR1 <pid>; cp /tmp/prof.txt /mnt/ysce-hp/prof1.txt   # after the load
sleep 60; kill -USR1 <pid>; cp /tmp/prof.txt /mnt/ysce-hp/prof2.txt
/usr/local/pa20_64/bin/nm -n --defined-only ysflight64_gl1 > /mnt/ysce-hp/nm.txt
/usr/local/pa20_64/bin/nm -n /opt/graphics/OpenGL/lib/pa20_64/lib35acda30.2 > /mnt/ysce-hp/nm_drv.txt
```
On the Mac:
```
hpux/tools/ysprof.py -b prof1.txt prof2.txt nm.txt lib35acda30.2=nm_drv.txt
```
Each dump has all samples since the start, so `-b` takes the later part.

fps: `YSFPS=1` writes "YSFPS n fps, n% in swap" to stderr each 5 s.
`YSFPS=2` also writes the count and time of some GL calls a frame.
`hpux/tools/bench.sh LIST RESULTS` runs a list of settings in fixed scenes
(runway, air) or the demo, and keeps the user's config (see the file). It needs
`hpux/tools/xkey.c` (sends the start key to the game window) in /tmp.
`hpux/tools/runfps.sh CFG SECONDS [WID HEI]` runs the demo with a test
flight.cfg (keys as `FsFlightConfig::Save` writes them) and prints the mean.

Card test: build `hpux/tools/glinfo.c` (command in the file).

## HP-UX facts found on the way

- `__uc_get_ip` is not in 11.11 libc. In a SIGPROF handler the PC is
  `((ucontext_t *)ctx)->uc_mcontext.ss_wide.ss_64.ss_pcoq_head`;
  rp is `ss_rp`, the millicode return is `ss_gr31`.
- `shl_get()` (dl.h) gives the text range of each loaded library. Library text
  starts at 0x4000000000000000 in the file (readelf -l).
- HP's OpenGL libraries in `/opt/graphics/OpenGL/lib/pa20_64` keep local symbols:
  GNU nm names driver functions.
- A function in the binary with the name of a libGL function (glXSwapBuffers,
  glClear) wins; `dlsym(RTLD_NEXT, ...)` finds the real one.
- `/opt/langtools/bin/gdb64` can attach to the game (`gdb64 -batch -x cmds exe pid`;
  no `-ex` or `-p`). One attach worked; 30 attaches in a row killed the game.
  GNU gdb in `/usr/local/pa20_64/bin` needs `SHLIB_PATH=/usr/local/pa20_64/lib`.
- `xwininfo` is not in PATH. HP grep has no `-A`/`-B`. HP `tar` needs ustar
  paths of 99 characters or less. gzip is `/usr/contrib/bin/gzip`.
- Config of the game with `HOME=/`: `/Documents/YSFlightCE/utility/config/flight.cfg`;
  window size in `prevwindowsize.cfg` (`M x0 y0 wid hei`).
- Fonts: `XCreateFontSet` with an open pattern (`-*-*-*-*-*-*-16-...`) gave
  Courier bold oblique for most sizes, and the result changes with `LANG`
  (rsh has none, CDE sets one). `yssystemfont/src/linux/ysunixsystemfont.cpp`
  now asks for Helvetica medium upright first (ysce_public 4b0b88c).
- Mirrored text: the X image was read with the lowest bit as the leftmost
  pixel. HP's X server is MSBFirst (bit and byte order, unit 32), so each
  8 pixels were mirrored. Now `XGetPixel` on a ZPixmap (ysce_public 9e3e067).
  Test: `/Volumes/tmp/ysce-hp/t/textbits.c` prints the text both ways.
  Look for the same bug in other code that reads XImage data by hand.
  Test: `/Volumes/tmp/ysce-hp/t/fontset.c`.
- GL_HP_visibility_test works for occlusion culling (example:
  /opt/graphics/OpenGL/demos/occlusion_cull/ocComplex.c). The ClassiCube
  port on this HP hid 137 of 270 chunks: 10 -> 15 fps; the test cost about
  13 ms a frame for ~200 boxes. Not tried in YSFlight.
- OpenGL 1.1 here has only power-of-two textures: glTexImage2D with another
  size fails. The live map cache (GL1 `FsCopyWindowRectToTexture`) blinked
  for this; it now uses the next power of two (6aba1de).
- The user uses the HP console: do not kill or start the game there without asking.
- Do not run `find /` on the HP: it is slow, and the user does not want it.
