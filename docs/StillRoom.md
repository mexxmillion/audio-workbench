# StillRoom • SR-16

Search for StillRoom.amxd in Live 12 Suite to use the compact Device View panel. Its three tabs sit beneath the name. Click display fields to cycle options and drag knobs vertically. Shift-drag for fine adjustment. Freeze is on Tone. The native AU and VST3 have a dedicated Freeze button, individual automation and a three-band target decay display. For a return, set Mix to 100% and enable Mix Lock.

## Hear the room

StillRoom.wav uses the earlier TideEcho II demo’s dry pluck. All processed passes use 56% mix and the tails fade before each transition.

| Start | Sound | Listen for |
|---|---|---|
| 0 s | Dry | The original attack and spacing |
| 5 s | Bare Walls | Early reflections alone |
| 10 s | Piano Gallery | Clear, steady sustain |
| 15 s | Back Row | Shorter gap, softer highs and stronger late field |
| 20 s | Bronze Vault | Long, warm low end |
| 25 s | Orbit Hold | Freeze engages 1.4 seconds into the pass and releases at 4 seconds |

## Shape a sound

Start with Front Row and switch to Back Row. Only Distance and Mix change. Lock Mix to isolate Distance. It darkens the wet signal, shortens both arrival times and shifts energy toward the tail. This is one stereo perspective per instance. For different positions use separate instances.

Main sets space, size, pre-delay, input filtering, scatter, distance, width and early level. Tone sets first reflection time, tail level, diffusion density and frequency-dependent decay. Bass Time and High Time multiply the main decay in seconds. The display shows targets. Short rooms and extreme crossovers can change measured decay. Set Early to zero for a diffuse wash, or Tail to zero for the walls alone.

Freeze captures the circulating late field, fades away early taps and stops new excitation. It leaves dry audio intact. Start with Orbit Hold, play a chord and engage Freeze after the tail blooms. The held audio lives in memory, so render it to keep it. Keep size and space fixed during sustain. Their integer tap lengths do not glide and abrupt automation can click. Choose Direct for clean playback, Copper for soft clipping or Grain 12 for companded quantization. These are original colours.

Gate acts on wet output. Input and Wet trigger from their respective signals. Pulse uses a repeating gate. Start with Quarter Pulse. Keep Hold shorter than Period to leave a gap. D and T indicate dotted and triplet timing. Drag a synced time control to return to milliseconds. Sync uses host tempo when available, otherwise 120 BPM. Bar labels assume four beats. Effective pre-delay caps near 4.2 seconds.

## Files and verification

Apple Silicon, locally signed. The Max patch and JS stay together under User Library/Presets/Audio Effects/Max Audio Effect/StillRoomLive. It uses the current account’s ~/Library/Audio/Plug-Ins/VST3/StillRoom.vst3. The AU lives under ~/Library/Audio/Plug-Ins/Components. Regenerate with live.py for another account. Max stores one settings group. Controller tests simulate Max callbacks. Full signal routing in Live remains unverified.

The source builds independently of Hagen Barz’s Modenfeld-82, which inspired the static room and independent arrivals. No repository code or assets were copied. Reference https://github.com/HagenBarz/Modenfeld-82

From Source with JUCE 8.0.6 and macOS command-line tools run

```
python3 bank.py
cmake -B build -DJUCE_DIR=/absolute/path/to/JUCE -DCMAKE_BUILD_TYPE=Release
cmake --build build -j6
python3 audio.py
python3 live.py
node controls.js
```

Tests contains AU validation and DSP checks. Each impulse row lists sample rate, zero-based preset, wet energy after sample zero and first detected wet sample. Freeze compares two-second windows starting at 1 and 9 seconds. The exact repeat test compares one channel across two renders after reset.
