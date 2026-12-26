#!/bin/bash
# The poses of --tomba3d (port2/runtime/tomba3d_poses.inc), fitted to the first game's drawings of Tomba.
#   T2_DISC=<Tombi! 2 disc> bash tools/tomba3d_fit/run.sh all              # from nothing (some minutes with 4 cores)
#   T2_DISC=... bash tools/tomba3d_fit/run.sh again [wN] FRAME...          # these drawings again, after changing a hint
#   (wN: how much a pose must be like its neighbours', w4 if not given; w14 then w24 smoothed the limbs that spun between two)
#   T2_DISC=... bash tools/tomba3d_fit/run.sh legs [wN] [FRAME...]        # only the legs again (legs.c), with a leg's own joints
#   T2_DISC=... bash tools/tomba3d_fit/run.sh show [FRAME...]              # build/t3dfit/show.ppm: drawing, model, ...
# views.txt: frame, the way the body and the head face (degrees: 0 side on, 90 to the screen, -90 away; 999 = free),
#   and, for some, how far he leans to the screen.
# hints.txt: frame, part (1 head, 4 / 7 left / right hand, 11 / 14 left / right foot), x, y from the player's place.
# Some poses were also copied by hand from another drawing's (the head of 1, 7, 234-241 and 324-326 is 124's, the arms of 325 and
#   326 are 324's, the legs of 335-337 are 0's; 72 and 73, biting, are bent down by hand further than
#   the drawing, with the hands shut, for the mouth to reach the 3D pig, which is thinner than the first game's): "all" does not bring those back, "again" starts from the table as it is.
# table.py: which eyes, mouth and hands go with which drawing.  Needs the extracted first game (game/, tools/anim.py).
set -e
cd "$(dirname "$0")/../.."; B=build/t3dfit; mkdir -p $B
[ -f $B/spr.raw ] || python3 tools/tomba3d_fit/drawings.py
python3 tools/tomba3d_fit/table.py --faces
for f in fit fit2 legs show; do gcc -w -O3 -march=native -ffast-math -Iport2/include -Iport2/runtime -Iinclude -o $B/$f tools/tomba3d_fit/$f.c -lm; done
what=$1; shift
pass() { for i in 0 1 2 3; do $B/fit2 $i 4 $B/poses.txt $B/new$i.txt "$@" & done; wait
         cat $B/poses.txt $B/new?.txt | awk '{ l[$1] = $0 } END { for (k in l) print l[k] }' | sort -n > $B/t.txt; mv $B/t.txt $B/poses.txt; }
legs() { for i in 0 1 2 3; do $B/legs $i 4 $B/poses.txt $B/new$i.txt "$@" 2> /dev/null & done; wait
         cat $B/poses.txt $B/new?.txt | awk '{ l[$1] = $0 } END { for (k in l) print l[k] }' | sort -n > $B/t.txt; mv $B/t.txt $B/poses.txt; }
case $what in
all) for i in 0 1 2 3; do $B/fit $i 4 $B/first$i.txt & done; wait
     cat $B/first?.txt | sort -n > $B/poses.txt; pass 3; pass 6; legs 8; legs 16; legs 24; python3 tools/tomba3d_fit/table.py $B/poses.txt;;
again) python3 tools/tomba3d_fit/table.py --back $B/poses.txt; w=4; case $1 in w*) w=${1#w}; shift;; esac
     pass $w "$@"; legs 16 "$@"; python3 tools/tomba3d_fit/table.py $B/poses.txt "$@";;
legs) python3 tools/tomba3d_fit/table.py --back $B/poses.txt; w=16; case $1 in w*) w=${1#w}; shift;; esac
     legs $w "$@"; python3 tools/tomba3d_fit/table.py $B/poses.txt "$@";;
show) python3 tools/tomba3d_fit/table.py --back $B/poses.txt; $B/show $B/poses.txt $B/show.ppm 5 3 "$@";;
esac
