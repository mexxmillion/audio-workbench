#!/bin/sh
set -eu
cd "$(dirname "$0")"
for project in soundings soundings-ii stillroom; do
 (cd "plugins/$project" && node controls.js)
done
(cd ableton/max-for-live/PrismSteps && node test.js && node test4.js && node test-presets.js)
(cd ableton/max-for-live/VoltArp && node test.js)
(cd ableton/midi-tools/PrismVoices && node test.js)
(cd plugins/coast-flow && node test.cjs)
python3 -m compileall -q ableton plugins
