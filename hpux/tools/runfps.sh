#!/bin/sh
# runfps.sh CFG SECONDS [WID HEI]: run the demo (-demoforever) for SECONDS
# with flight.cfg CFG ("none" for the defaults) and window WID x HEI, then
# print the YSFPS values and their mean without the first 2 (the load).
#
# Needs a binary with hpux/ysprof.c (hpux11.mk links it).  Stops a running game
# and leaves the new one running.  The user's flight.cfg and prevwindowsize.cfg
# are kept aside and put back at the end.  The demo picks random scenes: runs
# differ by about 30%.
#
# GAME: the runtime folder.  YSHOME: HOME for the game (config in
# $YSHOME/Documents/YSFlightCE/utility/config).

GAME=${GAME:-/home/ysce/YSCE/runtime}
YSHOME=${YSHOME:-/}
CFGDIR=$YSHOME/Documents/YSFlightCE/utility/config
LOG=/tmp/runfps.log

if [ $# -lt 2 ]; then
	echo "usage: $0 CFG|none SECONDS [WID HEI]" >&2
	exit 1
fi

kill `ps -ef | grep ysflight64_gl1 | grep -v grep | awk '{print $2}'` 2>/dev/null
sleep 2

mkdir -p $CFGDIR
for f in flight.cfg prevwindowsize.cfg; do
	[ -f $CFGDIR/$f ] && mv $CFGDIR/$f $CFGDIR/$f.runfps
done
[ "$1" != none ] && cp $1 $CFGDIR/flight.cfg
[ -n "$4" ] && echo "M 32 32 $3 $4" > $CFGDIR/prevwindowsize.cfg

cd $GAME || exit 1
DISPLAY=${DISPLAY:-:0} HOME=$YSHOME YSFPS=1 nohup ./ysflight64_gl1 -demoforever > $LOG 2>&1 < /dev/null &
sleep $2

# the game has read its config: put the user's files back
rm -f $CFGDIR/flight.cfg $CFGDIR/prevwindowsize.cfg
for f in flight.cfg prevwindowsize.cfg; do
	[ -f $CFGDIR/$f.runfps ] && mv $CFGDIR/$f.runfps $CFGDIR/$f
done

grep '^YSFPS' $LOG | awk '{print $2}' | tr '\n' ' '
echo
grep '^YSFPS' $LOG | awk 'NR>2 {s+=$2; n++} END {if(n) printf "mean %.1f fps (%d values of 5 s)\n", s/n, n}'
