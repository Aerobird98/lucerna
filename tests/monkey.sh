#!/bin/sh
# Plays a game by chance (lucerna --monkey) for so many seconds, a run of
# FRAMES frames for each seed from FIRST on, each with a store of its own
# under OUT. A run that fails leaves its proof (docs/proofs.md) in
# OUT/proofs; the script fails if any run did.
#
#   tests/monkey.sh LUCERNA GAME SECONDS FIRST OUT [FRAMES]
set -u
lucerna=$1 game=$2 seconds=$3 seed=$4 out=$5 frames=${6:-6000}
export SDL_VIDEO_DRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIO_DRIVER=dummy
mkdir -p "$out/proofs"
end=$(( $(date +%s) + seconds ))
runs=0 failed=0
while [ "$(date +%s)" -lt "$end" ]; do
  store="$out/seed-$seed"
  rm -rf "$store"
  if ! "$lucerna" "$game" --monkey "$seed" --frames "$frames" --store "$store"; then
    failed=$((failed + 1))
    echo "monkey: seed $seed failed"
    for proof in "$store"/.proofs/*.proof; do cp "$proof" "$out/proofs/seed-$seed.proof"; done
  fi
  rm -rf "$store"
  runs=$((runs + 1)) seed=$((seed + 1))
done
echo "monkey: $runs runs of $frames frames, $failed failed"
[ "$failed" -eq 0 ]
