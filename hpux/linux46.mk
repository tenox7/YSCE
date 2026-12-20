# linux46.mk - test build on Linux with gcc 4.6 (Ubuntu 12.04 container), the
# same compiler generation as HP-UX. Not for use.

CXX      = g++
CC       = gcc
LINK     = g++
AR       = ar
ARFLAGS  = rc
RANLIB   = ranlib
OPT      = -O0
DEFS     = -D_REENTRANT
CXXFLAGS = -std=c++0x $(OPT) $(DEFS) -include $(YS)/hpux/ysgthreadcompat.h
CFLAGS   = -std=gnu99 $(OPT) $(DEFS)
LDFLAGS  =
SYSLIBS  = -lGLU -lGL -lX11 -lpthread -ldl -lm

YS       = ..
YP       = ../../ysce_public
O        = obj
L        = lib
EXE      = ysflight64_gl1
EXTRAOBJS =

