# hpux11.mk - HP-UX 11.11, PA-RISC 2.0, 64-bit: gcc 4.6.1 for hppa64 in
# /usr/local/pa20_64, HP's OpenGL in /opt/graphics/OpenGL, X11R6 in /usr.
# HPOGL_SUPPRESS_FAST_API: gl.h leaves out glHpInt.h (HP cc's fast calls).
# ysgthreadcompat.h: std::thread and friends on pthreads (this libstdc++ has none).
# YSFLIGHT_DEFAULT_FAST_GRAPHICS: the first config is the fast mode plus the
# settings that cost almost nothing (the card limits the frame rate: detailed
# 9 fps, fast 33 fps in the demo at 960x720; see PERF.md).

G        = /usr/local/pa20_64/bin
CXX      = $(G)/g++
CC       = $(G)/gcc
LINK     = $(G)/g++
AR       = $(G)/ar
ARFLAGS  = rc
RANLIB   = $(G)/ranlib
OPT      = -O2
DEFS     = -D_HPUX_SOURCE -D_REENTRANT -DHPOGL_SUPPRESS_FAST_API \
           -DYSFLIGHT_DEFAULT_FAST_GRAPHICS
GLINC    = -isystem /opt/graphics/OpenGL/include
CXXFLAGS = -std=c++0x $(OPT) $(DEFS) $(GLINC) -include $(YS)/hpux/ysgthreadcompat.h
CFLAGS   = -std=gnu99 $(OPT) $(DEFS) $(GLINC)
LDFLAGS  =
SYSLIBS  = -L/opt/graphics/OpenGL/lib/pa20_64 -lGLU -lGL \
           -L/usr/lib/pa20_64 -lXext -lX11 -lpthread -ldl -lm

YS       = ..
YP       = ../../ysce_public
O        = obj
L        = lib
EXE      = ysflight64_gl1

# GL 3.0 framebuffer entry points HP's libGL lacks (never called by GL1)
# ysprof.o: CPU profiler, only with YSPROF set (see ysprof.c)
EXTRAOBJS = $(O)/hpglstubs.o $(O)/ysprof.o
$(O)/hpglstubs.o: hpglstubs.c
	$(CC) $(CFLAGS) -c hpglstubs.c -o $@
$(O)/ysprof.o: ysprof.c
	$(CC) $(CFLAGS) -c ysprof.c -o $@

