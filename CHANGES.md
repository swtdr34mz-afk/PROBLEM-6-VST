# PROBLEM-6-VST – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 2.6
- MPE: the slide (CC 74) no longer shuts the filter on controllers that start it at 0 (like the Osmose). New MPE SLIDE menu: UP ONLY (new default), AROUND KNOB (the old way, kept by older projects) or OFF, plus its depth. <!-- no-announce -->

## 2.5
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 2.4
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner the panel is only stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 2.3
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 2.2
- The OSC SHAPE knobs show the wave by name (TRI, SAW, PULSE, and the mix in between, e.g. TRI > SAW 40%) instead of a percentage. <!-- no-announce -->

## 2.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 2.0
- Version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 1.11
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 1.10.8
- Filter: full RESONANCE now sings like the Prophet-6 - a full, steady sine louder than the oscillators (measured on the hardware, DEEPSCAN), still in tune across the keys. 75 % stays below self-oscillation as before.
- Filter: with the CUTOFF all the way down and full RESONANCE there is no sub-sonic swell anymore (the Prophet-6 stays quiet there).

## 1.10.7
- Sound: VCM key follow - each voice card now also has its own slight tuning scale, spot on at middle C and a few cents sharp or flat towards the ends of the keyboard, like the expo converters of real voice cards. <!-- no-announce -->

## 1.10.6
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->

## 1.10.5
- MPC: skin renderer builds again with the hardware link; pages re-rendered. <!-- no-announce -->

## 1.10.4
- OSC 2 KEYBOARD now works like on the Prophet-6: it turns off on its own, also without LOW FREQ - OSC 2 then holds one pitch whatever key you play (great for drones and sync sweeps). Saved with your programs; existing sounds are unchanged.
- Filter: the resonance gives out towards the very top, as an analogue filter's does - no piercing 15–17 kHz whistle with CUTOFF and RESONANCE turned far up. Self-oscillation below 10 kHz plays as before.

## 1.10.3
- Fixed: the right channel was 4.4 dB louder than the left and ran into the output limiter on big chords (crackle with 5–6 note pads). Both sides are even again, with a little more headroom.
- The ? button now sits above MASTER VOL, clear of PHONE and SKIN.

## 1.10.2
- Fixed: turning a knob at large DAW buffer sizes (1024–2048) could click in the delay and the reverb tails; the moves are now spread smoothly over the buffer.

## 1.10.1
- Fixed: crackle in the SPACE reverb when it gets loud (e.g. turning up OSC 2 with SPACE on).

## 1.10.0
- New look: the OG panel is now the default (the LCD skins stay in the SKIN menu), darker powder coat, knobs with a turned aluminium cap like the original, clearer buttons, smoother display glass, a little more dust.

## 1.9.20
- Fixed crackling when turning up the reverb (or playing big chords): the output limiter was clipping. Voices now have headroom below it, so it only guards (no more compressor feel either). PROBLEM 6 is a little quieter overall, turn up MASTER VOL.

## 1.9.19
- LFO rate now follows a real Prophet-6 (measured on two units): much faster through the middle of the knob (about 5 Hz at noon), into audio rate at the top.
- Filter envelope decay and release are slower, as measured on the Prophet-6 (the amp envelope was already right and is confirmed by the new measurement).
- Prophet-6 SysEx import: LFO rate converted with the measured curve.

## 1.9.18
- Programs now save the arpeggiator with the sound (on/off, mode, rate, octaves, gate); ARP1 LS starts with the arp on.
- New SIGNATURE sound: ARP1 LS.

## 1.9.17
- Mac: the download is back (the previous version was released without it). <!-- no-announce -->

## 1.9.16
- Stop in the DAW now also stops a held (HOLD) arpeggio.

## 1.9.15
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->

## 1.9.14
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 1.9.13
- Sound: more analogue across the board - the oscillators now drift slowly like real VCOs (a gentle wander every few seconds instead of a fast wobble), the mixer runs hot with a touch of even harmonics, and a new output stage keeps big chords clean: a limiter rides the level instead of clipping, a little low-end weight, and shrill highs are tamed. Your patches keep their own character.

## 1.9.12
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 1.9.11
- Fix: the Windows version opens and draws correctly under Wine on Linux (newer JUCE that knows Wine: no blank window, no garbled panel). (Thanks andreagosto for the detailed report!)

## 1.9.10
- SysEx import removed: this is an instrument of its own, not an emulator of the hardware. Programs you imported before stay with your own programs <!-- no-announce -->

## 1.9.9
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 1.9.8
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 1.9.7
- MPE now switches itself on as soon as an MPE controller plays (or sends its MPE message) - no setting needed. The MPE switch still forces it on. <!-- no-announce -->

## 1.9.6
- Tests: a preset change while keys are held is checked on every build (no hanging notes). <!-- no-announce -->

## 1.9.5
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 1.9.4
- Your own presets come back: sounds saved in another place (an older name of the plugin's folder, or Documents/AppData when one of them was blocked on a start) are gathered once into your presets, folders included; nothing is overwritten or deleted <!-- no-announce -->

## 1.9.3
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 1.9.2
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 1.9.1
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 1.9.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - POLY PAD (pad), BRASS 6 (poly) and FAT BASS (bass). PROBLEM 6 is an instrument to learn, not a preset dispenser
- Already had PROBLEM 6? Your own presets stay right where they are, and the old factory programs and the 50 of the sound library are kept for you in Presets/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 1.8.1
- New: CLAP version in every download (Windows: put PROBLEM 6.clap into C:\Program Files\Common Files\CLAP, Linux: ~/.clap; the Mac installer does it for you).
- New: VCM (SKIN menu): every voice gets its own small, fixed character - a few cents off, a filter a little brighter or darker, a touch louder or quieter - like a real instrument built from voice cards. OFF by default, so existing sounds stay as they are
<!-- no-announce -->

## 1.8.0
- New: HW LINK for your real Prophet-6 (program menu > HW LINK: YOUR PROPHET-6). Choose its MIDI ports and CONNECT, then GET the sound being played, a program, a bank or all of them into a library (Documents/PROBLEM 6/Hardware Library, one .syx per sound, exactly as the Prophet-6 sent it). LOAD a sound into PROBLEM 6, PLAY it on the Prophet-6, or WRITE it into one of its programs.
- New: FOLLOW - turn a knob in PROBLEM 6 and the Prophet-6 follows (NRPN). Get a sound from the Prophet-6 first: PROBLEM 6's changes go onto it, everything PROBLEM 6 has no knob for stays as it was. On the Prophet-6, set GLOBAL > MIDI Param Receive to NRPN (or All) and MIDI SysEx on.

## 1.7.15
- Filter: high cutoff settings now land exactly where they should - the top end was up to 14 % too low and sounded a bit dull

## 1.7.14
- MPE: switch it on in the SKIN menu - each note its own pitch bend (48 semitones) and pressure; saved with the project

## 1.7.13
- VINTAGE is now called SLOP, as on the original.
- Turning a knob shows its value in the program display for a moment: Hz for cutoff and LFOs, semitones and cents for the oscillators, seconds for the envelopes, % for the rest.
- The host shows the same values (envelope times as measured, LFO rate in Hz).
- New BANK button next to TENS, as on the original: click BANK or TENS (it blinks), then a number key picks the bank or the tens and loads.
- Sound: the voices sit in the middle like on the original (VOICE SPREAD now widens only a little), and RESONANCE keeps more of the bass and low mids (measured on a Prophet-6).
- Prophet-6 SysEx import: the cutoff now lands where it sounds the same as on the hardware (measured); imported sounds were too dark before.
- Double-click on OSC 2 FINE (and every other centre knob) returns to the middle again.

## 1.7.12
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 1.7.11
- Filter and amp envelopes: the knobs now behave like the real Prophet-6 - attack, decay and release follow curves measured on the hardware (thanks Emiliohlz22 for the recordings!).
- LFO noise (RANDOM with FREQUENCY at the top) is now a real white-noise hiss on the cutoff and the pitch instead of a low gurgle.

## 1.7.10
- Fix: in the OG skin the effects with more than three controls (reverb, space, delay) now show all of their knobs.

## 1.7.9
- New: SKIN button (under PHONE): pick the look from a list.

## 1.7.8
- Fix: LOAD P6 SYSEX: a single-sound file that still carries the Prophet-6 default name "Basic Program" now shows up under its file name (e.g. BELBASSOP6-1) in P6 LIBRARY, so it is easy to find. (Thanks Emiliohlz22!)

## 1.7.7
- Fix: LOAD P6 SYSEX now goes straight to the first loaded program, shows the real folder the files went to (it can be AppData or a OneDrive Documents folder instead of Documents) and has an OPEN FOLDER button. A file that could not be written is no longer counted. (Thanks Emiliohlz22 for the report!)

## 1.7.6
- Type a value: Cmd-click (Ctrl-click on Windows/Linux) a knob or fader, type the number (units as shown: k, Hz, ms, s ...) or a switch's setting, Enter. Esc or a click elsewhere closes the box.

## 1.7.5
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 1.7.4
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.

## 1.7.3
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 1.7.2
- New default look: DARK with AMBER segments (your own choice is kept as before).

## 1.7.1
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 1.7.0
- A new look: PROBLEM 6 is now a 90s car stereo display. The whole panel is one backlit LCD glass in a black bezel - knobs as segmented rings, buttons as boxes that fill, choices with arrows, legends in a dot matrix, the numbers in seven segments. Segments that are off stay faintly visible, as on real glass.
- New: LIGHT / DARK (next to PREV) - a lit glass with dark segments, or a dark glass with glowing segments.
- New: COLOR (next to NEXT) - three colours each: amber, green, blue (LIGHT) and cyan, amber, white (DARK). Both remembered for every instance.

## 1.6.2
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 1.6.1
- The final look, in line with REEVES and TREEGONE: knobs and buttons rendered with real light and shadow, each one a little different, on a deep black panel (replaces the slate-blue look of 1.6.0).
- Amber section frames, black program keys, end cheeks of dark anodised aluminium, red displays again.
- New: LIGHT (next to PREV) - a lamp over the panel: scenes (studio, daylight, evening, stage, night), its place, warm or cool, soft or hard. Remembered for every instance.
- New: GRAPHICS HQ (next to NEXT) - lit: the finest picture; off: lighter, for slower computers.
- Gentle signs of use on the panel between the controls, and the lamp's reflection here and there. The ? button moved next to PHONE.

## 1.6.0
- A new look of its own: a slate-blue anodised panel with brushed end plates, recessed sections with amber name labels, machined aluminium knobs with a knurled side (each one slightly different), amber lights and teal vacuum-fluorescent displays.

## 1.5.3
<!-- no-announce -->
- Texts tidied up: README and MPC description use the name PROBLEM 6 throughout.

## 1.5.2
- Larger print for the LFO and aftertouch destination lists, easier to read, also on a 1080p screen.

## 1.5.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 1.5.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 1.4.0
New: PHONE REMOTE. Click PHONE at the bottom right (under the swtdr34mz badge), switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets both filters, both envelopes, the effects, the arpeggiator, unison, glide and the programs - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 1.3.2
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 1.3.1
Easier to read: the panel's print is about a third larger - the knobs' and buttons' names, the sections' titles and the lists next to the knobs.

## 1.3.0
New: section zoom. Click a section's name (OSCILLATOR 2 or LOW SPLIT; a small magnifier shows under the mouse) and that section fills the window, sharp and fully playable - handy on small screens and laptops. The X, ESC, a click beside it or on its name again brings back the whole panel. (The MPC version stays as it is.)

## 1.2.0
Sharing sounds made easy: the WRITE window has two new buttons.
- **Folder** opens the folder with your own presets in Explorer, Finder or the file manager.
- **Import...** takes in presets from someone else: pick one or more `.p67` files, or a `.zip` of them. They show up in the list right away; a preset you already have is not replaced.

## 1.1.5
After saving a sound of your own, the plugin now stays on it (before, Cubase, FL Studio and other VST3 hosts switched to another patch, so the new one had to be loaded again).

## 1.1.4
LOW SPLIT: POINT now shows its note on a small display right above the knob (default C3). Note names now follow Cubase and the MPC: middle C is C3.
The text that popped up under the program display (now hidden behind PREV / NEXT) is gone.

## 1.1.3
New: PROBLEM 6 for Linux - VST3, LV2 and a standalone app (64-bit, built on Ubuntu 22.04). Checked with pluginval like the Windows version.

## 1.1.2
The window opens as large as you left it - also after closing and reopening the DAW (before, it came back at the smallest size). A new instance starts at the size you used last.
Saving your own sounds fixed: the save window now opens inside the plugin (before, it could open hidden behind the DAW's plugin window, so nothing got saved). If Windows keeps apps out of the Documents folder, your sounds are saved in AppData instead. A failed save now says so.

## 1.1.1
(see the release page on GitHub)
