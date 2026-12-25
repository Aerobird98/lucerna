#!/bin/sh
# Plays a game by chance (lucerna --monkey): a run of FRAMES frames for
# each seed from FIRST on, each with a store of its own under OUT; HOW
# MANY runs, or as many as fit in so many seconds when it ends in "s"
# (3600s). A run that fails leaves its proof (docs/proofs.md) in
# OUT/proofs; the script fails if any run did.
#
#   tools/monkey.sh LUCERNA GAME OUT FIRST HOWMANY [FRAMES]
set -u
lucerna=$1 game=$2 out=$3 seed=$4 many=$5 frames=${6:-6000}
export SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy
mkdir -p "$out/proofs"
case $many in
  *s) end=$(( $(date +%s) + ${many%s} )) runs_wanted=0 ;;
  *) end=0 runs_wanted=$many ;;
esac
runs=0 failed=0
while if [ "$end" -gt 0 ]; then [ "$(date +%s)" -lt "$end" ]; else [ "$runs" -lt "$runs_wanted" ]; fi; do
  store="$out/seed-$seed"
  rm -rf "$store"
  if ! "$lucerna" "$game" --monkey "$seed" --frames "$frames" --store "$store" --screens "$out/seed-$seed.screens" > "$out/run.txt"; then
    failed=$((failed + 1))
    echo "monkey: seed $seed failed"
    # (Where the engine crashed, the box is there still: the proof to be.)
    for proof in "$store"/.proofs/*.proof "$store/.box"; do
      [ ! -f "$proof" ] || cp "$proof" "$out/proofs/seed-$seed.proof"
    done
  fi
  cat "$out/run.txt"
  # What each run showed (the screens it drew, as one number) goes in
  # OUT/screens.txt, a line "seed N NUMBER" for each: the same seed must
  # show the same on every system; OUT/seed-N.screens says it frame by
  # frame (lucerna --screens).
  sed -n "s/^lucerna: .* screens \(.*\)$/seed $seed \1/p" "$out/run.txt" >> "$out/screens.txt"
  rm -rf "$store" "$out/run.txt"
  runs=$((runs + 1)) seed=$((seed + 1))
done
echo "monkey: $runs runs of $frames frames, $failed failed"
[ "$failed" -eq 0 ]
