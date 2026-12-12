# PROBLEM 6 — plugin

**PROBLEM 6** (renamed in 1.1.0): the [PROBLEM 6](https://github.com/swtdr34mz-afk/PROBLEM-6) polysynth for the M-VAVE FM-1, on the computer: a
**VST3** for Windows and the Mac, an **AU** for the Mac (Logic, GarageBand, and Ableton Live if you prefer it), and a
**standalone app** for both. By **swtdr34mz**.

The sound is the firmware's own engine — the same C code, built once per plugin instance — so a patch sounds the same
on the FM-1 and in the DAW: seven voices, POLY MOD, VINTAGE, VOICE SPREAD, the two LFOs, the reverbs (ROOM, HALL,
PLATE, SPRING, SPACE with shimmer and swell), the chorus and distortion, the stereo mod delay, aftertouch, the arp and
the LOW SPLIT.

Unofficial: not made, endorsed or supported by Sequential or M-VAVE.

## Download

[Actions](https://github.com/swtdr34mz-afk/PROBLEM-6-VST/actions) → the newest green run → **Artifacts** at the
bottom: `PROBLEM6-Windows` or `PROBLEM6-macOS` (a GitHub sign-in is needed for artifacts). A release (a tag `v1.0`
and so on) carries the same zips under [Releases](https://github.com/swtdr34mz-afk/PROBLEM-6-VST/releases).

## Installieren (kurz auf Deutsch)

**Von PROPHET 67 kommend:** die alte `PROPHET 67.vst3` (und auf dem Mac `PROPHET 67.component`) löschen, dann PROBLEM 6
installieren. Projekte laden PROBLEM 6 an seiner Stelle, mit allen Einstellungen; die eigenen Programme ziehen beim
ersten Start von `Dokumente/PROPHET 67` nach `Dokumente/PROBLEM 6` um.

**Windows (Cubase):**
1. Zip entpacken.
2. Den Ordner `PROBLEM 6.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren.
3. Cubase starten (oder *Studio → VST-PlugIn-Manager → Aktualisieren*). PROBLEM 6 steht unter den Instrumenten,
   Hersteller swtdr34mz.
4. `PROBLEM 6.exe` ist die Standalone-App, sie läuft von überall. Audio- und MIDI-Gerät stellt man unter *Options*
   ein.

Windows SmartScreen kann beim ersten Start der App warnen (sie ist nicht signiert): *Weitere Informationen →
Trotzdem ausführen*.

**Mac (Ableton Live):**
1. Zip entpacken.
2. `PROBLEM 6.vst3` nach `~/Library/Audio/Plug-Ins/VST3/` kopieren, `PROBLEM 6.component` (AU) nach
   `~/Library/Audio/Plug-Ins/Components/`, die App `PROBLEM 6.app` nach *Programme*.
   (Im Finder: *Gehe zu → Gehe zum Ordner …* und `~/Library/Audio/Plug-Ins` eingeben.)
3. Die Dateien sind nicht von Apple beglaubigt (notarisiert). Einmal im Terminal freigeben:
   ```
   xattr -cr ~/Library/Audio/Plug-Ins/VST3/"PROBLEM 6.vst3"
   xattr -cr ~/Library/Audio/Plug-Ins/Components/"PROBLEM 6.component"
   xattr -cr /Applications/"PROBLEM 6.app"
   ```
4. Ableton: *Einstellungen → Plug-Ins → VST3-Plug-In-Systemordner verwenden: an* (für AU: *Audio Units: an*), dann
   *Neu scannen*. PROBLEM 6 steht unter *Plug-Ins → swtdr34mz*.

Läuft auf Apple Silicon und Intel (macOS 10.13 und neuer), Windows 10/11 64-bit.

**Linux (Bitwig, Reaper, Ardour, ...):** Die `.tar.gz` entpacken. `PROBLEM 6.vst3` nach `~/.vst3/` kopieren, `PROBLEM 6.lv2` nach `~/.lv2/`. Die App `PROBLEM 6` startet auch ohne DAW. 64 Bit, gebaut auf Ubuntu 22.04.

## On the MPC

PROBLEM 6 also runs on Akai MPC standalone hardware (MPC XL, Live III, and the 32-bit MPCs), built with Akai's MPC
Plugin SDK from the same engine: `mpc/` (the plugin's README: `mpc/plugin/README.md`). Download: Actions → the
newest run → Artifacts → **PROBLEM6-MPC**; copy its folder into `VST2 Plugins` on a drive of the MPC (MPC OS 3.10.1
or later, Preferences → Enhancements (Beta) → Enable Enhancements and External Plugin Support).

## In the plugin

- **All 74 sound parameters** are host parameters: automatable, named by section ("FILTER CUTOFF", "DELAY TIME L", …),
  shown in the firmware's units, saved with the project.
- **The 16 factory presets** are the host's programs (and the menu in the editor). A preset sets the sound's
  parameters, as on the FM-1; the plugin settings below stay.
- **WRITE** (the red key next to 9) keeps the sound as a program of your own: give it a name, and it comes after
  the factory programs (016, 017, …; TENS SELECT, the keys and the name display's menu reach them). They are files in
  `Documents/PROBLEM 6/Presets` (one `.p67` each), shared by every project and the standalone app; the same name
  again replaces one, and deleting a file there removes it.
- **HIGH-PASS VELOCITY and KEYBOARD** are the plugin's own (two more host parameters): on the FM-1 the high-pass
  follows the low-pass's. A factory program sets them as its low-pass's, so it sounds as on the FM-1; WRITE keeps them.
  So is FILTER ENVELOPE's VELOCITY (velocity to the envelope, for both filters; off in the factory programs).
- **Plugin settings** (also automatable): ARP (on, MODE, RATE, OCTAVES, GATE, HOLD), SWING, LOW SPLIT (SPLIT, POINT,
  SCALE L, SCALE R, KEY, FOLLOW, LOW HOLD, BALANCE) and VOLUME.
- **The host's tempo** drives the arp, the synced LFOs and the synced delay; while the host plays, they lock to its
  bar position (an LFO on 1 BAR starts each bar on the bar).
- **MIDI in:** notes with velocity, poly aftertouch and channel pressure (to the AFTERTOUCH page's DEST), pitch bend
  (BEND semitones), CC 1 mod wheel (more LFO 1), CC 64 sustain, CC 74 cutoff, CC 120 all sound off (silent at once),
  CC 121 reset all controllers, CC 123 all notes off (their release).
- **LOW SPLIT** works on the MIDI notes as on the FM-1's keys: below POINT the left hand is transposed by SPLIT and
  snapped to SCALE L; above it SCALE R follows KEY, the left hand's ROOT, or lies on the WHITE keys; LOW HOLD keeps the
  left hand's chord; BALANCE sets the two hands' levels.
- **The panel** is laid out and drawn after the Prophet-6's: charcoal panel, white section frames, black knobs, buttons
  that light red, LED lists, red seven-segment displays (CLOCK shows the host's tempo; EFFECTS works as on the P6:
  SELECT an effect, its knobs appear, the lower display shows the value), the program strip (program display, TENS
  SELECT, 0-9, the program's name) and a four-octave keyboard with pitch and mod wheels. Under the name, the control
  in hand shows its name and value. Double-click a knob for its default, SHIFT-drag for fine. Drag the window's corner
  to size it (kept with the project).

## The sound engine in the plugin

The firmware's engine, made for a computer where the FM-1's limits do not hold (all `P67_PLUGIN`):

- **LFO 1's top as the Prophet-6's:** up to FREQUENCY 112 as before; above, into the audio range (280 Hz at 126);
  on S+H with FREQUENCY at 127, the P6's hidden sixth shape, noise, through the CV path's bandwidth (1.6 kHz) so it
  moves the filter as a smooth, dense wander. A fast LFO 1 works per sample.
- **The low-pass filter** runs at twice the rate below 70 kHz (a polyphase IIR half-band, -91 dB): its response is the
  analogue one up to the top of the band at any rate, and its saturation does not alias. Each of its four stages is a
  transconductor with a soft curve (the Prophet-5/6 design): pushed hard, a stage slews; the resonance rounds off as it
  rises. A self-oscillating filter plays in tune (within 1 cent, C2 to C7).
- **Oscillators** band-limited by a 16-sample table BLEP for every step (saw, pulse, hard sync) and BLAMP for every
  corner (triangle): aliasing about -70 to -95 dB where the firmware's two-sample BLEP leaves -35 to -45; flat to 16 kHz.
- **The same at any sample rate** (44.1 to 192 kHz) and **any buffer size** (1 sample to 2048, and MIDI splitting a
  block anywhere): the engine runs on a fixed grid of 16 samples, every time constant is in seconds.
- **No zipper, no clicks:** every continuous parameter glides (2 x 2 ms, an S-curve; ENV AMOUNT 22 ms, the cutoff and
  resonance 11 ms), each voice's VINTAGE and SPREAD character too (the spread's delay in fractions of a sample); the
  effects' levels per sample; a new reverb type crossfades; the chorus and the delay always run, so turning them up
  starts from what they hold; VOLUME ramps over each block; the outputs are AC-coupled (4 Hz), as the Prophet-6's.
- **Reliability:** MIDI events are never dropped (2048 in a block); switching UNISON lets the held notes go (no note is
  left without a key to end it); denormals flushed; float paths throughout (no 16-bit delay lines).

`tests/engine_tests.cpp` checks all of it (every preset at five rates, eleven buffer patterns bit for bit, 22
parameters automated, effects switched under a chord, a fuzz of notes, pedal, unison and arp, the filter's tuning,
the CPU); CI runs it on every push, and pluginval checks the Windows VST3.

**Not in this version:** the FM-1's 16-bar step sequencer — in a DAW the piano roll does that job; it may come later.
The FM-1's CPU limits do not apply, so all seven voices always play at full quality.

**Section zoom:** click a section's name (OSCILLATOR 2 or LOW SPLIT) and that section fills the window, sharp and fully playable. The X, ESC, a click beside it or on its name again brings the whole panel back.


## Hardware link (your real Prophet-6)

In the program menu, **HW LINK: YOUR PROPHET-6** connects PROBLEM 6 to a Prophet-6 over its own MIDI ports (a VST3
host passes no SysEx to a plugin; on Windows a port can be used by one program at a time). **GET** the sound being
played, a program, a bank or all of them into a library (*Documents/PROBLEM 6/Hardware Library*, one .syx per sound,
exactly as the Prophet-6 sent it); **LOAD** one into PROBLEM 6, **PLAY** it on the Prophet-6, **WRITE** it into a
program. **FOLLOW**: PROBLEM 6's knobs move the Prophet-6's (NRPN). Its panel is not the Prophet-6's, so each change
is turned into the Prophet-6 value that comes nearest, on top of a sound got from it first: what PROBLEM 6 has no
knob for stays as it was. On the Prophet-6: GLOBAL > *MIDI Param Receive* NRPN (or All), *MIDI SysEx* on. The
description (`swtd-hw/synths/`) is shared with the browser librarian [0MN1](https://swtdr34mz-afk.github.io/0MN1/).

## Phone remote

**PHONE** (bottom right, under the swtdr34mz badge): switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets both filters, both envelopes, chorus, reverb, delay, the LFO and vintage, ARP (on, hold, mode, rate), unison, glide and the programs (< >).
Nothing to install; *New link* makes old codes stop working. Windows may ask once about network access: allow it for
private networks.
**EDIT** on the phone makes it your own page: hide controls, add any other control of the plugin, move and rename them, pick knob / fader / list and make your own tabs (saved on this computer; **DEFAULT** brings the original back).

## Build

CMake 3.22 and a C++17 compiler (Visual Studio 2022, Xcode). JUCE 8.0.9 is fetched by CMake.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The results are under `build/Prophet67_artefacts/Release/`. GitHub Actions (`.github/workflows/build.yml`) builds
Windows and the Mac (on GitHub's Intel Mac, for Apple Silicon and Intel in one file; auval checks the AU) on every
push, runs the engine's tests on Linux and pluginval on the VST3.

The engine's tests alone (no JUCE): `cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests`
(`engine_tests bench` for the CPU, `engine_tests render <preset> <rate> <out.wav>` to listen).

`dsp/` is the firmware's `dsp/` with small `P67_PLUGIN` guards (any sample rate: the delay lines are scaled to it and
sized for up to 192 kHz; no second core; no RAM placement). `src/P67Engine.cpp` builds those C files as the members of one
C++ class, so each plugin instance has its own voices and effects. `shim/plat.h` stands in for the FM-1 platform.

## Licence

The PROBLEM 6 code is under the [Mozilla Public License 2.0](LICENSE). The plugin is built with
[JUCE](https://juce.com) 8, used under the AGPLv3 (JUCE's open-source licence), so the plugin binaries are distributed
under the AGPLv3 with this source. Sequential and Prophet-6 are trademarks of Sequential LLC, named here only to
describe the inspiration. VST is a trademark of Steinberg Media Technologies GmbH.

- **Tooltips:** hold the mouse over a control: its name and one line on what it does. The **?** opens the manual and switches the tooltips off and on (for all swtdr34mz plugins).
