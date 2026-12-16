#!/bin/bash
# PORTMASTER: ysce.zip, YSCE.sh
# YSFlight SDL2 + native EGL/GLES2 (Mali blob, no gl4es) for R36S / dArkOS

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}
if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi

source "$controlfolder/control.txt"
[ -f "${controlfolder}/device_info.txt" ] && source "${controlfolder}/device_info.txt"
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
get_controls

GAMEDIR="/$directory/ports/ysce"
cd "$GAMEDIR" || exit 1
> "$GAMEDIR/log.txt" && exec > >(tee "$GAMEDIR/log.txt") 2>&1

$ESUDO chmod 666 /dev/tty0 /dev/dri/card0 /dev/dri/renderD128 /dev/mali0 2>/dev/null
printf "\033c" > /dev/tty0
echo "Loading YSCE (native GLES2)..." > /dev/tty0

# The governor has to go back to whatever the firmware was using, otherwise the
# handheld keeps burning battery at full clock after the game exits.
PREV_GOVERNOR=$(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null)
restore_governor() {
  [ -n "$PREV_GOVERNOR" ] || return 0
  for gov in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
    [ -f "$gov" ] && echo "$PREV_GOVERNOR" | $ESUDO tee "$gov" > /dev/null 2>&1
  done
}
trap restore_governor EXIT INT TERM

for gov in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
  [ -f "$gov" ] && echo performance | $ESUDO tee "$gov" > /dev/null 2>&1
done

# This binary is linked against EGL/GLESv2 directly, so gl4es must stay off
# LD_LIBRARY_PATH: its libGL.so.1 would otherwise shadow the Mali driver.
export SDL_VIDEODRIVER=kmsdrm
export SDL_VIDEO_GL_DRIVER=libGLESv2.so
export SDL_VIDEO_EGL_DRIVER=libEGL.so
unset LIBGL_ES LIBGL_GL LIBGL_FB
unset DISPLAY

# Select and Start only exist in the pad mapping that ships with PortMaster.
# Without it SDL derives a mapping that has neither, which would leave the
# player unable to switch between cursor and flight controls.
if [ -z "$SDL_GAMECONTROLLERCONFIG" ] && [ ! -f "$SDL_GAMECONTROLLERCONFIG_FILE" ]; then
  if [ -f "$controlfolder/gamecontrollerdb.txt" ]; then
    export SDL_GAMECONTROLLERCONFIG_FILE="$controlfolder/gamecontrollerdb.txt"
  else
    export SDL_GAMECONTROLLERCONFIG="190000004b4800000011000000010000,GO-Super Gamepad,a:b1,b:b0,back:b12,dpdown:b9,dpleft:b10,dpright:b11,dpup:b8,guide:b16,leftshoulder:b4,leftstick:b14,lefttrigger:b6,leftx:a0,lefty:a1,rightshoulder:b5,rightstick:b15,righttrigger:b7,rightx:a2,righty:a3,start:b13,x:b2,y:b3,platform:Linux,"
  fi
fi

# Without -configdir the game keeps its configuration under
# $HOME/Documents/YSFLIGHT.COM/YSFLIGHT/config, which is not where this port
# installs it: the pad mapping in $GAMEDIR/config would never be read and the
# game would silently fall back to its built-in assignment, which puts an
# absolute throttle on the right stick.  Keep everything inside the port folder.
YSCONFIGDIR="$GAMEDIR/config"
mkdir -p "$YSCONFIGDIR"

# Drop a file named DEBUG in this folder to get a backtrace in log.txt on a crash.
if [ -f "$GAMEDIR/DEBUG" ] && [ -f "$GAMEDIR/libsegvbt.so" ]; then
  export LD_PRELOAD="$GAMEDIR/libsegvbt.so"
fi

# Shade per pixel instead of per vertex.  Prettier specular highlights, and
# roughly half the frame rate on this GPU.
if [ -f "$GAMEDIR/PERPIXEL" ]; then
  export YSGL_PERPIX=1
fi

# QUICKFLIGHT holds "Airplane Field StartPosition" to skip the menus.  The file
# is a debugging aid, so the default has to be the main menu: reset QF first so
# an inherited variable of the same name cannot force a flight, and skip comment
# lines so a commented-out file reads as "no quick flight" rather than garbage
# arguments to -freeflight.
QF=""
if [ -f "$GAMEDIR/QUICKFLIGHT" ]; then
  read -r QF < "$GAMEDIR/QUICKFLIGHT"
  case "$QF" in \#*) QF="" ;; esac
fi
if [ -n "$QF" ]; then
  ./ysflight64_gles2 -configdir "$YSCONFIGDIR" -freeflight $QF
else
  ./ysflight64_gles2 -configdir "$YSCONFIGDIR"
fi
EXITCODE=$?

# pm_finish is PortMaster's own teardown: it stops gptokeyb, restores the
# system's pad-to-key service and clears the console it drew on.  Doing it by
# hand here got the tty wrong and logged a failure for a service this firmware
# does not have.
pm_finish
exit $EXITCODE
