# Prism Steps 4

## Preset browser

Load a fresh device before a Drum Rack and start Live. Click **Presets** between the step count and Clear. Click any tile to hear it and keep browsing. **Done** returns to the grid. **Undo** recovers the last pattern. The mini strips show first-bar kick locations and BPM is a suggestion. The pattern follows Live’s tempo. Most patterns run for 32 steps. Use the step-page arrows to see the second bar.

**Save As...** writes your current pattern to a named text file. Pick a memorable name such as Friday garage.txt. Use **Load...** to reopen it in another Set. Each file holds one pattern, including note assignments, mutes, solo, loop lengths, velocity, probability, gate and ties. Instrument sounds and project tempo stay in Live. Save your edits before trying several tiles, since Undo only goes back one change.

Prism Steps 4 adds swing, step delays, locks, slides, key, scale and a Bass tab. For bass, use a separate instance before a bass instrument. Presets replace the full sequence. The two devices share the original drum format for reading. Files saved from version 4 require version 4. The supplied Patterns folders contain text files for each device.

The original device uses straight timing. For swung UK Garage or Deep House use Prism Steps 4. The drum grooves use MIDI 36 kick, 37 rim, 38 snare, 39 clap, 42 closed hat, 45 tom, 46 open hat and 49 crash. Remap rows if your kit differs.

Search for **Prism Steps 4** in Live. New instances open in **Drums** with a starter beat. Put the device before a loaded Drum Rack on the same MIDI track. Press Space to hear the beat or use Clear to draw your own. Saved patterns retain their settings.

## Pick notes by ear

Click the drum name or pitch to play a short MIDI preview, even while stopped. Drag either label vertically or use the − and + buttons next to the pitch. Each change plays the newly selected pitch. Drums moves by semitones and Bass by scale degrees. Switch Bass to Chromatic for all twelve notes.

| Default row | Live pitch | MIDI |
| --- | --- | --- |
| Kick | C1 | 36 |
| Rim | C#1 | 37 |
| Snare | D1 | 38 |
| Clap | D#1 | 39 |
| Closed Hat | F#1 | 42 |
| Mid Tom | A1 | 45 |
| Open Hat | A#1 | 46 |
| Crash | C#2 | 49 |

Names are template suggestions tied to pitch. Custom kits can assign different samples or leave pads empty. Use the preview to check the actual sound.

## Write a bassline

Place the device before a synth and choose **Bass** to load a C minor riff.

1. Pick Key and click the scale name to cycle through natural minor, major, Dorian, minor pentatonic, major pentatonic and chromatic. The octave arrows transpose the whole grid. Dragging a note label in Steps moves it by scale degrees.
2. Hit Clear to start empty. Click a pitch at each step. In Mono, painting a hit replaces the other pitches there. In Poly, stack notes to play chords. If multiple rows trigger together in Mono, the top eligible row wins.
3. Drag a note in Length mode to extend it. To slide between different pitches, turn on mono legato and glide on your synth, then choose Slide and mark the starting column. Place a different pitch immediately after that note. Slide enables Mono and briefly overlaps the notes. Your synth sets the glide time. Tie sustains a single pitch.
4. Drag Swing vertically to delay alternating steps by up to 40% of one step. Select Delay and drag a column vertically to add up to 35% more. Delay and Slide apply to the column across rows.
5. Choose Lock and mark columns to protect them from Vary. In Mono, Vary generates notes and rests across eligible rows on the visible page. In Poly it changes the selected row only. Tied columns stay intact. Lock affects Vary only. Return to Steps for ordinary editing.

**The right-side Bass and Drums controls load a starter pattern and reset edits.** Undo immediately to recover the prior pattern. Panic releases generated notes and cancels pending delays. Stop Live to stop sequencing. Incoming MIDI passes through.

## Notes and rows

Click a note name to select its row. In Steps, drag the name vertically to change pitch. Click a cell to switch a hit on or off, or drag across to paint or erase.

- **+ Row** inserts a blank lane after the selection. **Copy** duplicates the rhythm on the next available pitch. **Remove** deletes just that lane. Use the arrows by Rows to move between banks of eight. The device supports 1–16 rows on one MIDI track.
- **M** mutes one row. **Solo** isolates it. **Clear row** silences its steps across all pages. The top Clear applies to every row. Presets → Starter Beat restores the eight-row demo. Undo swaps the last edit with its previous state.

## Three kinds of length

- **Pattern** sets the overall limit from 1 to 64 steps. Drag the value vertically or click a step number to make it the last step. The Steps arrows show pages of 16. The top step-count button cycles through common lengths. Unused steps stay stored.
- **Loop − / +** adjusts just the selected row. Drag Row vertically for faster changes. Follow makes that row use the whole pattern again. Each row repeats independently from step one, capped by the pattern length. Increasing a row beyond the pattern extends the pattern too.
- **Length** at top left shows note spans in steps. Drag vertically on a hit to resize it. **Tie** joins steps horizontally. Drag across a row or click a boundary to toggle the join. Gate controls the fraction of the last step held. Ties stop at the row boundary. Duration uses tempo at onset. Try a sustained synth to hear the difference.

## Dynamics and probability

Choose Velocity, select a pitch, then draw bars from 1 to 127. Chance and Gate use vertical drags on cells. Editing an empty cell adds a hit. Tied notes share the first hit's settings.

Drag Odds on the right to scale probability for the selected row. At 50% Odds and 60% Chance, that hit has a 30% chance to play. Try a five-step hi-hat loop at 75% Odds against a steady 16-step kick.

## Files

Keep Prism Steps 4.amxd and prism_four.js together in User Library/Presets/MIDI Effects/Max MIDI Effect. The included build4.py recreates the patch using the Live 12 Suite macOS template. Run node test4.js to check MIDI logic with a simulated clock.
