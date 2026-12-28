# Prism Chords 1.1

Save your session before restarting a DAW that was open during the update. The update uses the previous plugin IDs. Prism 1.1 reads 1.0 presets. Save new edits under a new name if you plan to use the older version again.

## Edit an example

Choose **Open** in Prism and select **Glass.prism**. Click **Piano Roll**, select slot 1 and press **Loop**. The four slots play at 88 BPM when the host is stopped. **Glass.mid** is the matching MIDI file.

- **Discover** generates chords. An asterisk means a slot has custom notes. Changing key, scale or motion leaves custom pitches and rhythms in place. Choosing another chord or voicing in Discover replaces that slot's custom notes. Undo restores them.
- **Arrange** shows the whole progression. Swap slots by dragging, use Earlier or Later, duplicate a slot, or clear it to make a rest. Pick 1–4 beats for each slot or Default for the global length. Changing duration scales the custom notes to fit.
- **Piano Roll** edits one slot at a time, up to 64 notes. Click empty space to draw, drag across to set length, move a note by its body, resize from the right edge or right-click to erase. Scroll for other pitches. Click a piano key to audition. Lighter rows mark scale pitches. Ghost shows the generated part behind your edits.
- Shift-click to toggle notes or Shift-drag empty space for a selection. Drag the bars below the grid to set velocity. Copy, click the beat ruler in the destination slot and paste. The default target is the start of the slot. Same-pitch overlaps and notes beyond the slot boundary are rejected.
- Click Grid to cycle through sixteenth, thirty-second, free timing, quarter and eighth notes. Quantize snaps starts. Humanize varies velocity and timing. Both work on selected notes or the entire slot when none are selected.
- Use the on-screen buttons or Command-A, C, V, Z, Shift-Command-Z and Delete when the host allows shortcuts. Undo history lasts while the editor is open. Reset returns the slot to generated notes.
- Chord labels use the combined pitch classes of the slot. Unrecognized combinations show Custom. Loop and MIDI export use individual note timing. A MIDI trigger plays the slot's distinct pitches together.
- Drag **Drag MIDI to DAW** onto a MIDI track for the full progression. Use Export MIDI if the host does not accept file drops. A drag creates a MIDI file in the system temporary directory.


An Apple silicon chord instrument and MIDI effect for macOS. The three signed builds install in the current user's Library/Audio/Plug-Ins folder. The backup ZIP contains the two Components bundles and the VST3 bundle. Keep each bundle intact.

## First progression

1. In Logic Pro, insert **Aurora Audio → Prism Chords** in the AU instrument slot. For another instrument's sound, insert **Prism Chords FX** in MIDI FX and put your synth or piano in the instrument slot. In Live, put **Prism Chords** from VST3 on a MIDI track. Rescan plug-ins if the DAW was already open.
2. Choose a progression from the menu at the top. Try **Soul / Honey glass** with Felt keys or **Trance / Blue arc** with Soft pad. Choose a key. Each preset supplies the mode, length, chords, voicings and motion.
3. Click **Loop**. Playback starts immediately and repeats. While the host transport runs, its tempo overrides the displayed BPM. The loop starts from your click and is not bar-aligned. Stopping the host stops the loop. The displayed BPM applies to stopped-host previews and MIDI file tempo. Shift-click the tempo controls for increments of ten.
4. Pick a slot. Choose a scale chord to change its degree, then try different variations and voicings. The selected sound replaces that slot immediately and ends loop playback. The footer lists actual pitches with middle C shown as C4. Dimmed slots are outside the loop. Clicking one extends the loop. **Smooth voicings** keeps the first slot and adjusts following inversions and octaves to reduce jumps, then plays the result.
5. **Save** writes a .prism file and **Open** recalls one. DAW sessions also store the settings. **Export MIDI** writes one cycle of the progression including rhythm, pitches and tempo. Drag that file from Finder into your DAW. A separate ZIP contains all 28 factory progressions as MIDI in C with their respective modes at 100 BPM.

## Playing and routing

MIDI notes 36 through 43 trigger slots 1 through 8 regardless of loop length. Other notes trigger triads based on their pitch class rounded down to a scale degree. One chord plays at a time. A new trigger takes over and a matching release ends it. Live triggers play a block chord. The motion menu affects the loop and exported file. Stop releases generated notes. Keep the track active for mouse previews.

In Live, to play another instrument, set Monitor inside Prism to MIDI only. Put the other instrument on a second track, select the Prism track in MIDI From and the plug-in output in the lower chooser. Set that track's monitoring to In. You can also use the exported MIDI directly.

The built-in sounds are synthesized previews. This version has no audio chord detection or third-party instrument hosting. Presets and code are independent of Scaler. It does not load Scaler banks.

## Build

Requires Xcode tools, CMake 3.22 or later and JUCE 8.0.6. CMake downloads JUCE when the adjacent source directory is absent. Review the JUCE licence before distribution. Local signatures are ad hoc. The bundles are not notarized for distribution.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DPRISM_TEST=ON
cmake --build build --parallel 8
cd build
./Checks
./Host "$HOME/Library/Audio/Plug-Ins/VST3/Prism Chords.vst3"
auval -v aumu PrCz AuRa
auval -v aumi PrFz AuRa
```

Checks writes preview.png, demo.raw (48 kHz mono signed 16-bit little-endian), test.mid and a MIDI folder in the current build directory. Host exercises the installed VST3. To uninstall, quit your DAWs and remove only Prism Chords.component and Prism Chords FX.component from ~/Library/Audio/Plug-Ins/Components and Prism Chords.vst3 from ~/Library/Audio/Plug-Ins/VST3.
