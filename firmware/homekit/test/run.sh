#!/bin/sh
# Replays the captures through PanelDecoder and compares with expected.txt.
# After an intended change, run it with --update and read the git diff.
cd "$(dirname "$0")" || exit 1
tmp=$(mktemp -d)
c++ -std=c++17 -Wall -o "$tmp/replay" replay.cpp || exit 1
for name in 4 5-top-row 6-timer-down 7-other-buttons; do
  python3 ../../../discovery/analysis/frames.py ../../../discovery/captures/2026-12-21_capture-$name.kvdat 13 14 15 > "$tmp/frames"
  echo "== capture $name"
  "$tmp/replay" "$tmp/frames"
done > "$tmp/out"
if [ "$1" = "--update" ]; then
  cp "$tmp/out" expected.txt
fi
diff expected.txt "$tmp/out" && echo "replay OK"
status=$?
# Heat and timer logic. The stubs in control/ stand in for Arduino.h and SaunaBus.h, so the sources are copied beside them
cp control/* ../src/SaunaControl.h ../src/ButtonHold.h ../src/SaunaModel.h ../src/SaunaModel.cpp ../src/PanelDecoder.h "$tmp/"
c++ -std=c++17 -I"$tmp" -o "$tmp/control" "$tmp/control.cpp" "$tmp/SaunaModel.cpp" && "$tmp/control" | grep -E "FAIL|ALL PASSED|goal" || status=1
rm -r "$tmp"
exit $status
