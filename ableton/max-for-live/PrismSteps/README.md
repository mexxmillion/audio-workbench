# Prism Steps • Live 12 Suite

Search for Prism Steps in Live and load it before a Drum Rack or synth. Press Space to play. Incoming MIDI passes through. If an older instance has no right panel, save your Set and reopen it to reload the device. Keep the AMXD and JS files together.

## Notes and rows

Click a note name to select its row. In Steps, drag the name vertically to change pitch. Click a cell to switch a hit on or off, or drag across to paint or erase.

- **+ Row** inserts a blank lane after the selection. **Copy** duplicates the rhythm on the next available pitch. **Remove** deletes just that lane. Use the arrows by Rows to move between banks of eight. The device supports 1–16 rows on one MIDI track.
- **M** mutes one row. **Solo** isolates it. **Clear row** silences its steps across all pages. The top Clear applies to every row. Beat restores the eight-row demo. Undo swaps the last edit with its previous state.

## Three kinds of length

- **Pattern** sets the overall limit from 1 to 64 steps. Drag the value vertically or click a step number to make it the last step. The Steps arrows show pages of 16. The top step-count button cycles through common lengths. Unused steps stay stored.
- **Loop − / +** adjusts just the selected row. Drag Row vertically for faster changes. Follow makes that row use the whole pattern again. Each row repeats independently from step one, capped by the pattern length. Increasing a row beyond the pattern extends the pattern too.
- **Length** at top left shows note spans in steps. Drag vertically on a hit to resize it. **Tie** joins steps horizontally. Drag across a row or click a boundary to toggle the join. Gate controls the fraction of the last step held. Ties stop at the row boundary. Duration uses tempo at onset. Try a sustained synth to hear the difference.

## Dynamics and probability

Choose Velocity, select a pitch, then draw bars from 1 to 127. Chance and Gate use vertical drags on cells. Editing an empty cell adds a hit. Tied notes share the first hit's settings.

Drag Odds on the right to scale probability for the selected row. At 50% Odds and 60% Chance, that hit has a 30% chance to play. Try a five-step hi-hat loop at 75% Odds against a steady 16-step kick.

## Files

Install Prism Steps.amxd and prism_steps.js together under User Library/Presets/MIDI Effects/Max MIDI Effect. The build script uses the macOS Live 12 Suite template. Run node test.js for the sequencer logic checks.
