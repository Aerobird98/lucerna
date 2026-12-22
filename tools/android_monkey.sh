#!/bin/sh
# Plays a game by chance (lucerna --monkey) on an Android phone or
# emulator, through adb: the app APK (built with -Pdebuggable, so its
# files can be read) is installed, and HOWMANY runs of FRAMES frames are
# played from the seed FIRST on, each from a fresh store. A run that
# fails leaves its proof in OUT/proofs, and the script fails.
#
#   tools/android_monkey.sh APK PACKAGE OUT FIRST HOWMANY [FRAMES]
set -u
apk=$1 package=$2 out=$3 seed=$4 many=$5 frames=${6:-6000}
mkdir -p "$out/proofs"
adb install -r "$apk" > /dev/null || exit 1
runs=0 failed=0
while [ "$runs" -lt "$many" ]; do
  adb shell am force-stop "$package"
  adb shell pm clear "$package" > /dev/null
  adb logcat -c
  # An emulator just started may drop the first start of an app, and may
  # leave its process there with nothing on the screen: the run begins
  # when the program's screen is the one in front (or it has already
  # written its end).
  tries=0
  while :; do
    adb shell am start -W -n "$package/org.lucerna.app.LucernaActivity" --el monkey "$seed" --ei frames "$frames" > "$out/start-$seed.txt" 2>&1
    sleep 3
    tries=$((tries + 1))
    adb shell dumpsys activity activities | grep 'ResumedActivity' | grep -q "$package" && break
    adb logcat -d | grep -q 'lucerna: ' && break
    [ "$tries" -ge 3 ] && break
    echo "android monkey: seed $seed did not start, trying again"
    adb shell am force-stop "$package"
    cat "$out/start-$seed.txt"
  done
  # What a run wrote (the program's output goes to the system's log) is
  # kept in OUT/seed-N.log.
  log="$out/seed-$seed.log"
  # Until the run's last line, or the program is gone, or 30 minutes.
  end=$(( $(date +%s) + 1800 ))
  while :; do
    sleep 10
    adb logcat -d > "$log"
    grep -q 'lucerna: [0-9]* frames' "$log" && break
    [ -z "$(adb shell pidof "$package")" ] && break
    [ "$(date +%s)" -ge "$end" ] && break
  done
  sleep 2
  adb logcat -d > "$log"
  summary=$(grep -o 'lucerna: [0-9]* frames.*' "$log" | tail -n 1)
  proof=$(grep -o 'lucerna: proof kept in .*' "$log" | tail -n 1 | sed 's/^lucerna: proof kept in //' | tr -d '\r')
  # A run that ends without its last line (the program died) fails too.
  if [ -z "$summary" ] || [ -n "$proof" ]; then
    failed=$((failed + 1))
    echo "android monkey: seed $seed failed"
    grep -E 'Error|error|FATAL|lucerna' "$log" | tail -n 40
    if [ -n "$proof" ]; then
      adb exec-out run-as "$package" cat "$proof" > "$out/proofs/seed-$seed.proof"
    fi
  fi
  echo "seed $seed: ${summary:-no end}"
  runs=$((runs + 1)) seed=$((seed + 1))
done
adb shell am force-stop "$package"
echo "android monkey: $runs runs of $frames frames, $failed failed"
[ "$failed" -eq 0 ]
