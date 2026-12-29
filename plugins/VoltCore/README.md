# VoltCore

Monophonic AU and VST3 for macOS. Feed it Volt Arp MIDI or play it directly. Overlap keys to slide. Velocity 110 and above adds filter and amplitude emphasis. The default slide reaches about 95% of the pitch change in 65 ms. Pulse mix blends from saw to square. A four-stage resonant low-pass runs at four times the sample rate. Output defaults to −9 dB. The editor uses JUCE’s standard parameter controls.

Build with JUCE 8 and CMake. Set JUCE_DIR to a local JUCE checkout.

    cmake -B build -DJUCE_DIR="$JUCE_DIR" -DCMAKE_BUILD_TYPE=Release
    cmake --build build -j 6

Builds have VST3 auto-manifest generation disabled. For distribution generate the manifest and sign bundles after staging. The local builds are ad hoc signed.

## Test with the installed AU

    clang++ -std=c++17 audition.cpp -framework AudioToolbox -framework AudioUnit -o /tmp/volt-render
    mkdir -p /tmp/volt-notes
    (cd ../../ableton/max-for-live/VoltArp && node test.js /tmp/volt-notes)
    node -e "for(const e of require('/tmp/volt-notes/notes.json').find(x=>x.name==='Acid Flux').events) console.log(...e)" | /tmp/volt-render > /tmp/flux.f32

The host accepts milliseconds, MIDI key and velocity on each line and writes 4.096 seconds of mono 48 kHz float32 audio. Zero velocity releases the note. This uses simulated Max callbacks and the installed AU. It does not test Live scheduling.
