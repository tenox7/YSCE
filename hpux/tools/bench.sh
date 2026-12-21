#!/bin/sh
# bench.sh LIST RESULTS: YSFlight graphics settings benchmark on HP-UX.
#
# LIST: one test a line, "name|scene|settings|window"
#   scene    ground  F-18E on the Misawa runway, AOMORI, cockpit view
#            air     F-18E in the air (NORTH10000_01), outside view (F2)
#            demo    the opening demo (random scenes: run it several times)
#   settings flight.cfg lines, ";" between them ("DRAWFOG__ TRUE;VISIBILIT 5000m"),
#            "-" for none (the defaults), "@file" for a whole flight.cfg
#   window   WIDxHEI, or "-" for 960x720
# RESULTS: a line a test is added: name scene window mean min max values
#
# Needs: a binary with hpux/ysprof.c (YSFPS), xkey (hpux/tools/xkey.c) in /tmp.
# Stops any running game. Puts the user's flight.cfg, prevwindowsize.cfg and
# prevflight.dat back at the end.

LIST=$1
RES=$2
GAME=${GAME:-/opt/ysflight}
XKEY=${XKEY:-/tmp/xkey}
U=/Documents/YSFlightCE/utility
C=$U/config
SAVE=/Documents/YSFlightCE/bench-save
LOG=/tmp/bench_game.log
LOAD=${LOAD:-20}      # seconds to load
SETTLE=${SETTLE:-8}   # seconds after the start key
MEASURE=${MEASURE:-30}
DISPLAY=:0
XAUTHORITY=/.Xauthority
HOME=/
export DISPLAY XAUTHORITY HOME

stop_game()
{
	P=`ps -ef | grep ysflight64_gl1 | grep -v grep | awk '{print $2}'`
	[ -n "$P" ] && kill $P 2>/dev/null
	sleep 3
	P=`ps -ef | grep ysflight64_gl1 | grep -v grep | awk '{print $2}'`
	[ -n "$P" ] && kill -9 $P 2>/dev/null
}

restore()
{
	stop_game
	for f in config/flight.cfg config/prevwindowsize.cfg prevflight.dat; do
		rm -f $U/$f
		[ -f $SAVE/`basename $f` ] && cp -p $SAVE/`basename $f` $U/$f
	done
}

mkdir -p $SAVE
for f in config/flight.cfg config/prevwindowsize.cfg prevflight.dat; do
	[ -f $U/$f ] && [ ! -f $SAVE/`basename $f` ] && cp -p $U/$f $SAVE/
done
trap 'restore; exit 1' INT TERM

while IFS='|' read name scene settings window; do
	case "$name" in ""|\#*) continue;; esac
	stop_game

	rm -f $C/flight.cfg $C/prevwindowsize.cfg
	case "$settings" in
	-) : > $C/flight.cfg;;
	@*) cp `echo "$settings" | cut -c2-` $C/flight.cfg;;
	*) echo "$settings" | tr ';' '\n' > $C/flight.cfg;;
	esac
	# no "joystick is not connected" dialog: it stops the flight from starting
	echo "JSWARNING FALSE" >> $C/flight.cfg
	if [ "$window" != "-" ]; then
		echo "M 32 32 `echo $window | tr 'x' ' '`" > $C/prevwindowsize.cfg
	fi

	case $scene in
	ground) ARGS="-freeflight F-18E_SUPERHORNET AOMORI MISAWA_RW10"; KEYS="space";;
	air)    ARGS="-freeflight F-18E_SUPERHORNET AOMORI NORTH10000_01"; KEYS="space F2";;
	demo)   ARGS="-demoforever"; KEYS="";;
	*)      echo "$name: unknown scene $scene" >> $RES; continue;;
	esac

	cd $GAME
	YSFPS=1 nohup ./ysflight64_gl1 $ARGS > $LOG 2>&1 < /dev/null &
	sleep $LOAD
	if [ -n "$KEYS" ]; then
		$XKEY -c $KEYS
		sleep $SETTLE
		M=$MEASURE
	else
		M=`expr $MEASURE \* 2`
	fi
	N0=`grep -c '^YSFPS' $LOG`
	sleep $M
	ALIVE=`ps -ef | grep ysflight64_gl1 | grep -v grep | wc -l`
	grep '^YSFPS' $LOG | awk -v n0=$N0 -v name=$name -v scene=$scene -v win=$window -v alive=$ALIVE '
		NR>n0 { v[++n]=$2; s+=$2; if(n==1||$2<lo)lo=$2; if(n==1||$2>hi)hi=$2 }
		END {
			if(n==0 || alive==0) { printf "%-12s %-6s %-9s FAIL (alive %d, values %d)\n", name, scene, win, alive, n; exit }
			printf "%-12s %-6s %-9s %6.1f %6.1f %6.1f  ", name, scene, win, s/n, lo, hi
			for(i=1;i<=n;i++) printf "%s ", v[i]
			printf "\n"
		}' >> $RES
done < $LIST

restore
echo "done `date`" >> $RES
