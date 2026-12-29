# Pulsefold 1.6  /  Phase Loom

In Ableton Live, search Plug-ins for Pulsefold. Choose VST3 or AU and place it after an instrument or on an audio track. If missing, rescan in Settings → Plug-Ins with the corresponding format enabled. This build runs natively on Apple Silicon. The ZIP is a backup of the locally signed plug-ins.

## Save and load sounds

Use **Save** above the meter to name a .pulsefold file. Use **Load** to open one in either AU or VST3. The starting folder is ~/Music/Phase Loom/Pulsefold. You can choose another location. Saving a new name makes a copy. Choose an existing file and confirm to replace it.

Each file includes all three lanes, step details, matrix routes, power switches, XY position and effect settings. The top display shows the filename after saving or loading. The arrows and dropdown still select factory presets. Save edits before switching sounds. New instances and factory presets start at 100% Master Mix. Custom presets and existing sessions recall their saved value.

## Power and modulation

Yellow means on. Gray means off. Click the power symbol beside a lane number to mute both of its routes while keeping the pattern and clock running. Click the number itself to edit. Gate and Pan have independent switches along the top. Master bypasses the entire processor, including gain. Individual module bypass fades out the effect while keeping controls editable.

Open Matrix beside the logo. Each step lane and each XY axis can drive two parameters. Drag vertically on the black depth fields to set a positive or negative amount. Off disconnects only that route. Effects returns to the knobs.

Try Filter Cutoff at +60% and Delay Mix at +25% on Step 1. Leave the Delay module on and start with its Mix knob low. Switch Step 1 off to hear both modulations disappear, or bypass Delay to keep just the cutoff sweep.

Saved plug-in states from earlier versions are converted. Review existing Live automation of destination menus because the expanded list changes the normalized menu positions.

## Map a MIDI controller in Live

1. Enable Remote for your controller input in Live’s MIDI settings.
2. Expand Pulsefold in Live’s device view, turn on Configure and move the desired plug-in knobs or matrix depth fields. Exit Configure.
3. Enter MIDI Map mode with Command-M. Select an exposed control in Live, move a hardware knob and press Command-M again to exit. Save the Set to keep the mapping.

Mapping uses Live’s host automation. There is no separate MIDI Learn mode inside Pulsefold.

## Patterns and dice

Click **Patterns +** on the bottom left. The selected lane keeps its destination, range, length, depth, direction, swing and rate. A factory pattern replaces the active levels, resets ties and variation pages and selects a playback shape. Undo reverses the change. Copy and paste transfer a lane including timing and depth while preserving the receiving destination.

- Try LFO → Sine on bipolar Pan for a wide sweep. LFO patterns are editable step approximations. Use 16 steps for smooth curves.
- Try Arps → Pendulum on Cutoff. The eight arps move effect values without producing MIDI notes.
- Try Grooves → Ghost notes on Gate or Rolls → Rolling accents on Drive. For sparse rhythms, use Euclidean pulses → 5 of 16.
- **Stack lanes** shows all three lanes. Each row has its own dice. The two-dot die nudges a subset of steps. The five-dot die randomizes every visible step in that row. Both affect only the selected page. Use Undo on the same lane to revert.
- Select **Single lane** for full-height drawing, numbered ties and the envelope preview. The trace shows the base contour before variation pages.

## Six drawing pages

| Page | What you draw |
| --- | --- |
| Level | Step amount, like velocity for an effect |
| Chance | Trigger probability. The same transport position repeats the same decision. |
| Alt | Modulation amount on every second pass, from 0 to 200%. Center is unchanged. |
| Slide | How much of the step blends from the previous endpoint |
| Roll | One to five pulses within a step. Use Envelope with separate steps for distinct attacks. |
| Timing | Delay the onset by up to 75% of the step, compressing playback into the remaining time. |

Right-drag or Erase restores each page to its neutral value. Shift moves the selected page's values. Ties stay in place. Each stacked row spans its own cycle, so differently timed playheads can move independently.

## Draw a pattern

Choose 01, 02 or 03 to edit a lane. The menu beside the number assigns its destination. Each lane has its own range, shape and direction.

- **Draw** paints levels and fills in skipped columns during fast drags.
- **Line** draws a ramp from the initial press to the pointer. Drag back to shorten it before releasing.
- **Tie** joins a group in either direction. Right-drag to split. The numbered row works in every tool. Click between numbers to toggle one link.
- **Erase** resets to the bottom in Unipolar and to the center in Bipolar. Right-drag in Draw or Line also resets.
- **Undo and Redo** cover grid edits on the selected lane while the editor is open. Changing presets clears this history.

Unipolar runs from zero to positive. Bipolar puts zero in the middle, ideal for pan or sweeping around the filter cutoff. Switching ranges reinterprets existing heights. Gate maps the bipolar midpoint to half open at full depth.

**Envelope** retriggers the attack, hold and release at each untied step. Tied steps share one envelope while retaining individual heights. **Glide** curves from the first level of each group toward the next group, wrapping to the start. **Hold** sustains the first level of each group. Glide and Hold bypass the envelope knobs. The thin trace shows the lane shape before depth and smoothing.

**Forward** reads left to right. **Reverse** reads right to left. **Bounce** alternates direction each cycle and repeats the endpoints.

## Make a groove

1. Loop a pad or electric piano. Start with Pocket Change. Turn off lane 02 with its power button to hear the filter without gating.
2. Click 01 and drag across the bars to paint cutoff accents. Right-drag to erase. Drag across the numbered row to join steps under one envelope. Each bar still sets its own level.
3. Drag the three dots in the small graph horizontally for attack, hold and release. For a pluck, try 2%, 8% and 46%. For a swell, try 60%, 10% and 30%. If the three knobs total over 100%, the shape scales to fit.
4. Try Warm 24 for a steep rolling sound or Warm 12 for a brighter one. Drive adds saturation inside the warm models and after the filter. Amount in Env Follower opens the filter with incoming peaks. Negative values close it. Rise and Fall set response in milliseconds.
5. Set lane 02 to Gate, choose 1/8 T and 12 steps for a triplet rhythm. Try 35% depth. Set lane 03 to Pan with 7 steps to move across the beat. T means triplet and D means dotted.
6. Drag the XY pad to play the assigned destinations. The middle is neutral. Use the master Mix beneath it to blend the complete effect. Watch output level when adding resonance or feedback.

Drag knobs vertically. Shift-drag adjusts finely. Double-click a knob to reset. Clear resets the visible values on the selected page. The colored play marker follows host beats during playback and runs freely when stopped. Switching presets replaces edits. Save a Live device preset or Set to keep a pattern.

The fixed chain is filter → saturation → chorus → gate and pan → cross-feedback delay → reverb → master. The effect is an original implementation and does not load Logic presets.
