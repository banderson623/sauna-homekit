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
rm -r "$tmp"
exit $status
