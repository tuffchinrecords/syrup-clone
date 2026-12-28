# Syrup Clone — Riser + Stutter

A from-scratch rebuild of the two SyrupVox transition plug-ins, so they run in
Logic Pro on an **Intel Mac**: Audio Unit (AU), VST3 and Standalone, built as a
**universal binary (x86_64 + arm64)** for macOS 10.15 and newer.

## What it does

**Syrup Riser Clone** — plays your captured vocal backwards through a long
reverb and back again, so the reverb swells into the first word. The length is
locked to the project tempo: 1/16, 1/8, 1/4, 1/2, 1 bar, 2 bars or 4 bars.
One knob sets how big the reverb tail is.

**Syrup Stutter Clone** — takes the loudest word of the capture, snaps it to the
project grid (1/16 or 1/8) and repeats it 1, 2, 4 or 8 times. The capture is
drawn as a waveform with the chosen slice highlighted on top: drag the slice to
any word you want, and the Word knob moves the same slice as a coarse control.
The slice length follows the chosen grid.

Both are audio effects (not instruments): put one on a vocal audio track as an
insert, press **Capture**, play the vocal, press **Stop capture**, then
**Render WAV**. Press **Play** under it to audition the clip through the
plug-in before dragging — it stops at the end, and silences the moment Logic's
transport starts. The WAV lands in `~/Music/Syrup Clone` (or the first of
`~/Documents`, `~/Library/Application Support`, `/Users/Shared`, temp that
Logic's sandbox lets the plug-in write to) and can be dragged straight from the
plug-in window into the Logic arrange window. **Show folder** opens the folder
the last WAV went to.

## Install from the built zip

1. Open the latest green run on the
   [Actions page](https://github.com/tuffchinrecords/syrup-clone/actions) and
   download the `SyrupClone-macOS` artifact (it is `SyrupClone-macOS.zip`).
2. Unzip it.
3. Copy `AU/Syrup Riser Clone.component` and `AU/Syrup Stutter Clone.component`
   to `/Library/Audio/Plug-Ins/Components` (Finder: Shift+Cmd+G).
4. Pick one:
   - VST3: copy `VST3/*.vst3` to `/Library/Audio/Plug-Ins/VST3`
   - Standalone: copy `Standalone/*.app` to `/Applications`
5. If macOS complains the plug-in is from an unidentified developer, run in
   Terminal:
   ```sh
   sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/Components/Syrup Riser Clone.component"
   sudo xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/Components/Syrup Stutter Clone.component"
   sudo codesign --force --deep --sign - "/Library/Audio/Plug-Ins/Components/Syrup Riser Clone.component"
   sudo codesign --force --deep --sign - "/Library/Audio/Plug-Ins/Components/Syrup Stutter Clone.component"
   ```
6. Quit Logic, reopen it, then in Logic Pro > Settings > Plug-in Manager press
   **Full Audio Unit Reset** if they do not show up. Both appear under
   **Audio Units > TuffChin Records** as *Syrup Riser Clone* and
   *Syrup Stutter Clone*.

## Use in Logic

1. On the vocal audio track, click an insert slot and choose
   Audio Units > TuffChin Records > Syrup Riser Clone (or Stutter).
2. Start playback from a little before the vocal phrase, press **Capture**,
   let the phrase play, then press **Stop capture**.
3. Choose the length (riser) or the grid and repeats (stutter).
4. Press **Render WAV**, then drag the file chip where the transition should go.

## Build locally (macOS)

```sh
cmake -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="x86_64;arm64" -DCMAKE_OSX_DEPLOYMENT_TARGET=10.15
cmake --build build --config Release --target SyrupRiser_AU SyrupStutter_AU
```

The CI workflow `.github/workflows/build.yml` does the same on a GitHub
`macos-13` (Intel) runner, ad-hoc signs the bundles, checks that the AU
contains an x86_64 slice and runs `auval` on both plug-ins.

## Files

- `Source/PluginProcessor.*` — capture buffer, host tempo, state, render glue
- `Source/Dsp.*` — reverse-reverb riser and grid stutter renderers, WAV writer
- `Source/PluginEditor.*` — the plug-in window, capture / render buttons, drag-out chip
- `CMakeLists.txt` — two JUCE plug-in targets (AU, VST3, Standalone)

Built with [JUCE](https://juce.com) 8.0.12 (AGPLv3 / commercial licence).
