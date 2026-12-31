# Coast Flow 1.0.0

Hold a chord and start playback. The default gate starts at 1/64, slows continuously for a bar, then holds open for a bar. Choose Fraction for programmable repeats, LFO for a steady pulse or MIDI Hit for one envelope per note.

[Mac builds and six presets](https://github.com/mexxmillion/audio-workbench/releases/tag/coast-flow-v1.0.0) · [Setup and routing](Guide.md) · [Listen to three examples](https://github.com/mexxmillion/audio-workbench/releases/download/coast-flow-v1.0.0/Coast-Flow-Examples.wav)

## Max for Live inline panel

![Inline panel preview with Wind, pulse controls and four effects](Coast-Inline.png)

Drag the rate dial, shape the envelope with the pink dot and click the colored circles to toggle modules. Map 8 opens beside the envelope. The current Max build adds 17 MIDI targets to the right of the pictured panel and requires the bundled plcoastflow4~.mxo. The original 1.0.0 release predates these changes.

## VST3

![Wind Down controls in the VST3](Coast-Flow.png)

Both formats share Engine.h. The Max for Live version adds eight external parameter mappings and the Coast Link MIDI and Coast Key audio senders. The VST3 exposes its own controls for automation.

![Fraction clock with eight adjustable repeat counts](Coast-Fraction.png)

## Build on an Apple silicon Mac

Run from this directory. Set JUCE_PATH to JUCE 8.0.6 and SDK to the c74support directory from [Cycling '74 max-sdk-base](https://github.com/Cycling74/max-sdk-base). The Max device generator reads the installed Live 12 Suite device templates.

```sh
python3 spec.py
B=../../build/coast-flow
cmake -S . -B "$B" -DJUCE_PATH="$JUCE_PATH" -DCMAKE_BUILD_TYPE=Release
cmake --build "$B" -j 6 --target CoastFlow_VST3 checkfx
(cd "$B" && ./checkfx_artefacts/Release/checkfx)
python3 live.py
SDK="$SDK" bash build.sh
node test.cjs
mkdir -p "$B/package"
cp -RX "$B/CoastFlow_artefacts/Release/VST3/Coast Flow.vst3" "$B/package/"
codesign --force --sign - "$B/package/Coast Flow.vst3"
python3 presets.py
python3 check.py
```

The last two scripts require NumPy and Pedalboard. The generated Max bundle is under build/coast-flow/Max at the repository root. Keep its JavaScript and external beside the audio device. The Node test uses a simulated Live API. Confirm mapping and sender behavior in Live before relying on them in a performance.


## Checks

Run `node test.cjs` for the panel, `python3 check.py --max-only` for generated device wiring and `clang++ -std=c++17 -O2 verify.cpp -o /tmp/coast-flow-test && /tmp/coast-flow-test` for filters, dynamics, reverb, triggers and timing.
