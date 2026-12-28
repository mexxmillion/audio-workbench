# Soundings II • macOS arm64

Search Live for MoonHallII or TideEchoII. The new .amxd devices sit in User Library → Presets → Audio Effects → Max Audio Effect → SoundingsII. Both run in Device View. Select Main, Tone or Gate at the upper left. Click a display field to cycle options and drag knobs vertically. Shift-drag for precision. Double-click a knob to restore the preset value. Mix Lock keeps your wet level when changing presets. For a return track set Mix to 100% and lock it.

Each device hosts its matching VST3 from the current user’s Library/Audio/Plug-Ins/VST3. Keep both JS files alongside the devices. For individual parameter automation use the AU or VST3 directly. The Max panel saves its values as one group. V1 remains independent.

## Listening guide
The two 20-second recordings use the same synthesized phrase in five passes with 61% wet balance after the dry example. Each pass starts with an empty tail.

| Start | MoonHall II • snare | TideEcho II • pluck |
|---|---|---|
| 0 s | Dry | Dry |
| 4 s | Silk Hall | Amber Reel |
| 8 s | Gated Snare | Chopped Dub |
| 12 s | Pulse Cathedral | Gated Throw |
| 16 s | Slow Bloom | Cloud Repeats |

## Main and Tone
The Model selector appears on both pages. These are original treatments. Velvet and Tape soften peaks and limit bandwidth. PCM is a brighter filtered reverb input. Bucket is a dark, saturated echo. Clear and Digital leave the model stage clean at zero Drive. 12-bit reduces resolution and holds samples in pairs, Tube uses asymmetric saturation, and Cassette combines low-pass filtering, smoothing and extra pitch movement.

Low Cut and High Cut shape the wet path. Damp Freq and Hi Shelf reduce highs inside the feedback network. Set Hi Shelf to 0 dB to remove that shelf. Bass Freq sets the low crossover. MoonHall Bass Time multiplies the low-frequency decay. TideEcho Bass Loss attenuates lows on subsequent repeats.

MoonHall Early Diff spreads the input. Late Diff rotates feedback between delay lines. Reflections adds short room taps. Swell fades in the wet return after a strong onset. Pre Sync locks pre-delay to tempo. TideEcho Early Diff smears the first repeats and Tail Diff builds density as they circulate. R Ratio scales the right delay, with 100% giving equal times. Offset scales both channels. Motion sets modulation depth and Mod Rate sets speed. Flutter adds faster pitch movement.

## Gate
The gate acts on the wet output. The internal tail keeps running. Depth sets attenuation when closed. Duck lowers the return under strong input independently of the gate.

- Input opens above Threshold and holds after the source falls below it. Use Hold longer than the pre-delay or first echo to hear the return.
- Wet detects the effect output. Try this on delayed throws or quiet tails.
- Pulse opens every Period or Pulse Sync interval. Phase offsets the opening within the cycle. Set Hold shorter than the period to hear gaps. Try Pulse Sync 1/4, Hold Sync 1/16, Attack 3 ms, Release 35 ms and Depth 100%.
- Hold Sync sets a musical window in every active mode. D means dotted and T means triplet. Drag a dimmed time knob to return to milliseconds. Host tempo defaults to 120 BPM when unavailable. Pulse follows host beat position when supplied during playback. A bar here means four quarter notes. Very long times are limited by the delay buffers, about 4.2 s for pre-delay and 6.2 s for echo.

## Build and verification
Local arm64 builds use ad hoc signatures. Install AU bundles in ~/Library/Audio/Plug-Ins/Components. The VST3 and Max paths are above. Regenerate devices on a different account to update the VST3 paths. From Source with JUCE 8.0.6 run

```
python3 bank.py
cmake -B build -DJUCE_DIR=/absolute/path/to/JUCE -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 6
python3 test.py
python3 live.py
node controls.js
```

Tests includes Apple AU validation and DSP impulse, recall and gate checks. The panel tests simulate Max callbacks. The complete Max hosting path has not been verified in an active Set.
