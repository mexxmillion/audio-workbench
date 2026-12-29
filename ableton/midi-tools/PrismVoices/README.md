# Prism Voices • Live 12 MIDI Generator

Open a **blank four-bar MIDI clip** on a piano or synth track. In Clip View, open **Generate** and select **Prism Voices** in the menu where you would select Stacks. Enable Auto or press Generate after editing. The generator adds notes to the clip. Use a blank clip to avoid layering notes over existing material. It does not produce audio or follow live MIDI keys.

## First progression

Click the gold title and choose Velvet keys. The four tiles show Cmaj9, Am9, Dm11 and G13. Select All and click Two hands to switch the entire progression to Open, Drop 2, Wide piano or Guitar. For a softer attack try Roll. Set All off, select the second tile, click m9 and choose m11. The little lines show the relative pitch spacing.

## Controls

- Arrows beside the title browse 12 starting progressions. Loading one replaces the current settings. Undo swaps the previous edit.
- The + and − at the right of the tiles duplicate or delete the selected chord. Up to eight chords fit on two pages. Switch pages at bottom left. With five or more chords, Undo is in the … menu.
- The first control row sets root, chord quality and inversion. Root is the sounding pitch class. Changing quality adds voices when necessary to include extensions. Thinning a chord can omit tones from the displayed symbol.
- The second row sets shape and note count. Try six to eight notes for piano. Guitar fits two to six notes to standard tuning, using open strings and a four-fret window. The search balances coverage and bass preference. It does not guarantee a playable fingering or every requested inversion.
- Lift moves the top one, two or three notes up an octave. The lowest note stays put. Guitar uses string positions instead. The two-hand shapes spread bass and upper voices. Wide piano leaves a larger gap. A requested inversion sets the order before spacing and Drop 2.
- The third row sets length and attack. Block is simultaneous, Up and Down stagger the notes in opposite pitch directions, and Roll spreads them further. Duration labels assume four quarter notes per bar. Use the 3/4 option for three beats. Chords play in sequence, so extend the clip for longer progressions.
- All links shape, note count, inversion, Lift, timing and attack across slots. Root and quality remain independent.
- … opens global transposition, octave and first beat. The start defaults to beat one or the start of a time selection when provided by Live. Key shift transposes existing chords chromatically. Chord choices are manual and independent of Live’s scale.

## Restore and test

Keep Prism Voices.amxd and prism_voices.js together in User Library/MIDI Tools/Max Generators. Reopen Live after saving work if the tool is missing. Run python3 build.py with Live 12 Suite installed to regenerate the Max patch. Run node test.js to check the generator and simulated Max callbacks. Host behavior and rendering in Live still need verification.
