#!/bin/sh
# Records a room's remote and turns each button into a firmware waveform.
# Usage: ./record-room.sh bedroom
set -eu
cd "$(dirname "$0")"

room=${1:-}
case $room in
  '' | *[!a-z0-9-]* | -* | *- | *--*)
    echo "usage: ./record-room.sh ROOM   (lowercase letters, digits and hyphens, for example bedroom or living-room)" >&2
    exit 2
    ;;
esac

make --silent tool
bin/shutterctl status
mkdir -p "recordings/$room"

for button in up stop down; do
  while :; do
    printf '\n%s: press Enter, then press %s once on the %s remote. ' \
      "$button" "$(echo "$button" | tr a-z A-Z)" "$room"
    read -r _
    if bin/shutterctl capture --seconds 8 "recordings/$room/$button.csv" &&
      bin/shutterctl waveform "$room" "$button"; then
      break
    fi
    echo "Let's record $button again."
  done
done

echo
echo "All three buttons are saved. Next:"
echo "  make upload"
echo "  bin/shutterctl replay $room stop    (while the shutter is moving)"
