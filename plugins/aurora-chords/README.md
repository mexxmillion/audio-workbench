# Aurora Chords

Aurora Chords is a MIDI chord performance plug-in. Its 12-pad bank plays a
downstream instrument using a mouse, computer keyboard, or MIDI controller.
The macOS build includes an Audio Unit MIDI FX and a VST3 MIDI generator.

## Play it

- **Logic Pro** — On a software instrument track, open **MIDI FX → Audio Units →
  Aurora Audio → Aurora Chords**. Load your preferred synth or instrument on the
  same channel strip. Play a pad to hear that instrument.
- **Ableton Live** — Load the **VST3** on a MIDI track. Put the synth on a second
  track. Set the second track's **MIDI From** to the first track, choose
  **Aurora Chords** in the lower input chooser, and set monitoring to **In**.
  See [Ableton's MIDI routing guide](https://help.ableton.com/hc/en-us/articles/209070189-Accessing-the-MIDI-output-of-a-VST-plug-in).
- **Computer keys** — Focus the plug-in window and use the top number row
  **1, 2, 3, 4, 5, 6, 7, 8, 9, 0, -, =**. How the DAW handles computer
  keys can depend on the host. A hardware controller or host MIDI region uses
  MIDI notes **36–47** by default. Set **Trigger start** to change the range.
- **Gate** plays while you hold the trigger. **Latch** holds one bank pad per
  MIDI channel. Trigger it again to release it, or play a different pad to switch
  chords. Palette auditions always use Gate. **Strum** sets the milliseconds
  between notes, from low to high. **Panic** releases held notes and sustain.
  Notes outside the trigger range pass through.

## Make a bank

1. Pick a key and scale. The palette gives you triads and sevenths on each degree.
2. Press a palette chord to audition it. Drag it onto a bank pad to keep that
   exact voicing. Drag between bank pads to move or swap them. Hold Option
   while dropping to copy a bank pad.
3. Right-click a bank pad to enter custom MIDI note numbers, invert it, octave
   shift it, or clear it. Changing the key or scale updates the palette.
   Factory presets load in the selected key. Existing pad voicings retain
   their stored notes.
4. Drop a standard MIDI file on a pad to fill from there, or choose **Import
   MIDI** to replace the bank. Import uses the first track with pitched note-ons,
   groups near-simultaneous onsets into a chord, and stores up to eight pitches
   per pad. It uses the pitch voicings for live playing. It does not retain
   the original note lengths or clip timing.
5. Pick a factory bank to get started. **Save preset** stores the current bank
   and controls in an `.aurora` file, and **Load preset** recalls it. The
   host project also stores the plug-in state automatically.
6. Click **Export MIDI** to save the bank as a MIDI file, or drag the same
   button to a track in a DAW that accepts MIDI file drops. The exported
   sequence has one beat per pad, with empty pads represented as rests
   between chords. To capture the timing of a live performance, record the
   plug-in's MIDI output in the host.

## Build on macOS

Install Xcode and CMake 3.24 or later. JUCE 8.0.12 is downloaded and verified
during CMake configuration.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The builds are under `build/AuroraAU_artefacts/Release/AU/` and
`build/AuroraVST3_artefacts/Release/VST3/`. Install the bundles in
`~/Library/Audio/Plug-Ins/Components/` and `~/Library/Audio/Plug-Ins/VST3/`.
After installing the AU, run `auval -v aumi ArCd AuRa` to validate it.

Aurora Chords is inspired by [Tuple's playable harmony workflow](https://tuple.live/).
Its code and interface are independent of Tuple and Scaler.
