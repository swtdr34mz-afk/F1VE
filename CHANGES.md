# F1VE (until 1.6 FAKE5) – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 3.6
- Retuned from a new full recording of a real Take 5 (1,078 steps): resonance, filter drive, cutoff and key tracking now follow the hardware
- Chords open up: the output no longer squeezes every chord by 3 dB and more. Single notes are about 4 dB quieter for it
- No more scratching on loud chords: the output stage distorted them, now it stays clean
- Notes start softly like on the hardware instead of with a hard click, and the oscillators run free
- The Prophet-style heart from 3.5 is out again: measured side by side, F1VE's own filter is closer to the Take 5
- Overdrive now gets louder and warmer as on the hardware instead of thinner
- Delays, tapes, high pass, distortion, ring mod, rotary and lo-fi: times, levels and mix set to the hardware
- Reverb: it was about 10 dB too loud, now it sits behind the sound
- LFO speeds, wave shapes, noise level, envelope delays and unison level corrected
- The Init Patch starts with the Take 5's own settings

## 3.5
- New heart: the voice of PROBLEM 10 (Prophet-5 style) - the mixer runs hot into the filter, the resonance is juicier and sings at the top

## 3.4
- MPE: the slide (CC 74) no longer shuts the filter on controllers that start it at 0 (like the Osmose). New MPE SLIDE menu: UP ONLY (new default), AROUND KNOB (the old way, kept by older projects) or OFF, plus its depth. <!-- no-announce -->

## 3.3
- Turning a knob or automating it is smooth now: levels, effects and modulation amounts no longer move in small steps <!-- no-announce -->

## 3.2
- The BBD and tape echoes stay as loud in mono as in stereo: left and right now come at the same time, the width cancels out in mono. <!-- no-announce -->

## 3.1
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner the panel is only stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 3.0
- Fix: the echo no longer chirps when its TIME is thrown from one end to the other, and the first echo after a program change is in tune at once. <!-- no-announce -->

## 2.9
- The window opens smaller the first time: at most 70 % of the screen, so it fits inside a DAW's own frame; a size you have set yourself stays as it is <!-- no-announce -->

## 2.8
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 2.7
- INIT now plays like a Take 5's INIT, matched note by note to a recording: the release is short (it rang on for over a second)
- The very top of the sound rolls off as on the hardware: no more sharp, piercing highs with the filter open
- The bass weighs what it does on the hardware (an extra lift below 120 Hz is gone)
- Pink noise re-measured with the new top
- Arp modes matched to a Take 5 (OS 2.2) recording: PinkyUp/Down start on the top note, Leapfrog and Spiral play the hardware's patterns

## 2.6
- Noise matched to a Take 5 recording (OS 2.2): darker as on the hardware, violet now as bright as the real one (not harsher), pink, white and violet at their measured levels

## 2.5
- The OSC SHAPE knobs show the wave by name (SINE, SAW, SQUARE, PULSE, and the mix in between, e.g. SAW > SQUARE 40%) instead of a number. <!-- no-announce -->

## 2.4
- Fix: the mouse wheel on SELECT moves through the menus the way they read - up goes up the list

## 2.3
- The Take 5's newer OS features: violet noise (NOISE COLOUR in the program menu, Pink / Violet for new sounds: the NOISE knob goes pink to violet; saved sounds keep pink / white), ten new arp modes (PinkyUp, PinkyDown, ThumbUp, ThumbDown, Spiral, Leapfrog, Shuffle, ShuffleOnce, RandWalk, Chord) and WHIPLASH (every arp cycle the same length, however many keys are held)
- A tuning per program (program menu TUNING): equal, Carlos' harmonic twelve, meantone, quarter-tone, 19- and 31-tone, Pythagorean, Carlos alpha/beta/gamma, Vallotti
- FOOT FUNCTION in the global menu: the sustain pedal can start and stop the sequencer
- Take 5 program dumps with the new arp modes come in with them
- Sound matched to new Take 5 DEEP SCANs: DRIVE and RESONANCE lift the level as on the hardware, the amp SUSTAIN falls off as gently, and the resonance with the cutoff low down lifts the bass instead of a buzzy peak
- New F1VE logo on the panel: outlined letters with a lit 1

## 2.2
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 2.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 2.0
- Version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 1.11
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 1.10.27
- A little brighter and more open, closer to the real Take 5's DEEP SCAN: the mixer drives the filter a touch less hard (same level).

## 1.10.26
- Filter, drive and level matched to a DEEP SCAN of a real Take 5 (732 measurements, 240 random patches):
- RESONANCE no longer whistles over the oscillators at high settings and no longer runs away on its own; its brightness now stays within ~2 semitones of the hardware at every cutoff and resonance.
- DRIVE now warms the sound and lifts it ~3 dB like the hardware, instead of ~10 dB with the tone going dull.
- The filter envelope reaches as far as the hardware's, both ways: a negative amount now really closes the filter.
- The output is ~4.5 dB louder, at the hardware's level, and the cutoff opens a little further at the top.

## 1.10.25
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 1.10.24
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 1.10.23
- MPC: the pages now show the panel's cyan LEDs, as on the VST3.

## 1.10.22
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click or restart the sequencer for a moment; switching FX TYPE no longer causes dropouts at small buffers. <!-- no-announce -->
- Fix: MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->

## 1.10.21
- Fixed: the OCTAVE knobs could only be grabbed at one spot, elsewhere the click went to their LEDs and the value jumped. The LEDs now answer only right on themselves.

## 1.10.20
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 1.10.19
- Fixed: an effect could go silent after switching quickly between effect types (e.g. Distortion no longer heard until switched again).
- The OCTAVE knobs, and every knob, no longer store the drag past an end: the way back starts at once.
- The endless encoders (TYPE, select, value ...) now turn as you turn them.
- The effect knobs' names follow the effect: Rate / Depth / LPF for Chorus, Gain / Level / Tone for Distortion and so on (the delays keep Time, Depth/Mix, Fback/Misc).

## 1.10.18
- Sound: more analogue - the oscillators drift slowly like real VCOs (a gentle wander every few seconds instead of a fast wobble), and a new output stage keeps big chords clean: a limiter rides the level instead of clipping, a little low-end weight, shrill highs tamed. Your patches keep their own character. <!-- no-announce -->

## 1.10.17
- RESONANCE matched to a new recording of a real Take 5: gentle in the first third, then a much stronger peak (about +30 dB from two thirds on), the bass kept at every setting, a fatter low end at low cutoffs.
- The knobs now turn as a whole, not just their line: the grip, the grain and the wear turn with them, while the lamp's light stays where it is.

## 1.10.16
- Fixed: RESONANCE did next to nothing after the last filter update. It now grows clearly over the whole knob at every cutoff, keeps most of the bass and self-oscillates at the top.

## 1.10.15
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 1.10.14
- The filter re-voiced against recordings of a real Take 5 (cutoff x resonance grid): with the resonance up the bass now stays, and the peak is round and grows to ~7.5 dB at full, as on the hardware, instead of thinning out and whistling

## 1.10.13
- SysEx import removed: this is an instrument of its own, not an emulator of the hardware. Programs you imported before stay with your own programs <!-- no-announce -->
- The button under WRITE is now MPE (on/off, lit while on) <!-- no-announce -->

## 1.10.12
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 1.10.11
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 1.10.10
- Smoother filter knobs (two smoothing stages, so DAW automation and the knob's steps glide without stairs); Drive gets louder evenly instead of dropping at the top, with anti-aliasing (ADAA) when driven hard <!-- no-announce -->

## 1.10.9
- MPE now switches itself on as soon as an MPE controller plays (or sends its MPE message) - no setting needed. The MPE switch still forces it on. <!-- no-announce -->

## 1.10.8
- UNISON: playing fast with overlapping keys no longer strikes extra notes when a key is let go <!-- no-announce -->

## 1.10.7
- MPC: the Open MPC catalog zips now name the repo F1VE instead of FAKE5 <!-- no-announce -->

## 1.10.6
- The MPC version is back in the download: every release carries the MPC zips again (also for the Open MPC catalog).

## 1.10.5
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 1.10.4
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 1.10.3
- Your own programs come back: sounds saved in an older place (the FAKE5 folder, or Documents/AppData when one of them was blocked on a start) are now gathered once into YOUR PROGRAMS, folders included; nothing is overwritten or deleted <!-- no-announce -->

## 1.10.2
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 1.10.1
- Your own programs can live in folders now: every subfolder of Programs (Bass, Pluck, Pads ...) shows up as its own category in the program menu <!-- no-announce -->

## 1.10.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - a poly, a pad and a bass. F1VE is an instrument to learn, not a preset dispenser
- Already had F1VE? Your own programs stay untouched, and the old factory bank is kept for you as programs in Programs/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 1.9.5
- MPE: switch it on in the program menu - each note its own pitch bend (48 semitones), pressure and slide (CC 74); saved with the project

## 1.9.4
- The 1.9.3 changes (PROGRAM SELECT like the original) with their downloads: 1.9.3 itself went out without them

## 1.9.3
- PROGRAM SELECT like the original: small square keys in groups of four, the numbers further below them, PROGRAM SELECT centred under the row; all names of the bottom row on one line

## 1.9.2
- The knobs are now a photo of a real Take 5 knob, seen from straight above, each with its own grey, wear and dust; CUTOFF from its own photo, knob and bell
- The pointer a grey ridge across the cap, running on down the skirt
- The EFFECT row a little higher, its names clear of the REVERB line

## 1.9.1
- The OCTAVE switches sit lower: their +2 clear of the plate's edge and more room between the two
- Knobs, encoders and keys of each row on one line, their names on one baseline; TRANSPOSE LEDs between its two keys
- VINTAGE, VOICE SPREAD and GLIDE spaced out further

## 1.9.0
- New look after the Take 5's colours, the other way round: black sections on the blue panel
- Lit keys glow cyan from inside, with the light spilling onto the panel; the LEDs are cyan too
- Keys shaped like the Take 5's, with their fine grid; each knob and key worn its own way, no two keys sitting exactly alike
- The screen behind glass with soft reflections and a little dust; a studio lamp mirrored in the panel's matte metal
- Panel tidied: STEP SEQ buttons removed, EFFECT / REVERB with more room, MIXER centred, the screen centred, the GLIDE label no longer cut off, fewer scratches

## 1.8.0
 Envelope times and the filter cutoff now follow a real Take 5, measured with C0PYC4T: slow attacks and long decays/releases grow like on the hardware, and the cutoff knob sweeps the mid range as the original does

## 1.7.13
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 1.7.12
- Tests: the click test also moves the drives and the distortion. <!-- no-announce -->

## 1.7.11
- Fix: no more click when OSC SHAPE jumps (a fast turn or automation): it glides over 12 ms now.
- Fix: switching the effect on no longer clicks: it fills before it is heard, then fades in.
- Tests: a click test (wave, effect on/off, its type, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 1.7.10
- Type a value: Cmd-click (Ctrl-click on Windows/Linux) a knob or fader, type the number (units as shown: k, Hz, ms, s ...) or a switch's setting, Enter. Esc or a click elsewhere closes the box.

## 1.7.9
- The OLED shows the sound: while it plays, a live scope of the output under the program name; turning OSC 1 or OSC 2 SHAPE draws the wave it makes.

## 1.7.8
- Fix: a note-on that simply comes twice (with one note-off) no longer leaves the note hanging. <!-- no-announce -->

## 1.7.7
- Fix: chord changes written in the DAW keep every note - a note shared by both chords (its new start arriving before the old end) no longer drops out of the arpeggio or gets cut.

## 1.7.6
- Fix: no more hanging notes when you change the program while holding keys (e.g. to a program with the arpeggiator or unison on, or back). Letting go of the keys now always ends the notes.

## 1.7.5
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 1.7.4
- Mod matrix: click a line on the display to pick it, drag the AMOUNT up and down to set it (Shift for fine, double-click for 0), a plain click opens the list. Before, the amount was only reachable with the SELECT knob. (Thanks Emiliohlz22 for the report!)

## 1.7.3
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 1.7.2
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 1.7.1
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 1.7.0
<!-- no-announce -->
- New name: FAKE5 is now F1VE. Old projects load as before; your programs and hardware library move from Documents/FAKE5 to Documents/F1VE by themselves. Delete the old FAKE5 plugin file after installing.
- New look: a night-blue panel, copper plates, a teal cutoff ring and a new logo; the synthesis plates now sit on top, the controls under them.
- The hardware link keeps its sounds in Documents/F1VE/Hardware Library (your old library comes along by itself).

## 1.6.3
<!-- no-announce -->
- Some presets have new names (same sounds): Profi Brass, Sommer Keys, Fett-ish Lead. The hardware link button is now called HW LINK.

## 1.6.2
- Larger print on the panel: all the legends are easier to read, also on a 1080p screen.

## 1.6.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 1.6.0
New: HARDWARE LINK for your real Take 5. Click TAKE 5 (bottom, left of ?), choose its MIDI ports and CONNECT. GET the sound being played, a program, a bank or all of them: they go into a library (Documents/FAKE5/Take 5 Library, one .syx per sound, kept exactly as the Take 5 sent it). LOAD a sound into FAKE5, PLAY it on the Take 5, or WRITE it into one of its programs. RENAME, DELETE, IMPORT .SYX.
New: FOLLOW - turn a knob in FAKE5 and the Take 5 turns with it (NRPN). Switching it on sends the sound first; choosing another preset sends the whole new sound.
FAKE5's sound sent to the Take 5 keeps everything of a Take 5 sound that FAKE5 does not know, as it was on the Take 5.
FIND reads the Take 5's MIDI channel from its answer, so FOLLOW talks on the right channel by itself.
If the MIDI port is in use (on Windows only one program can use a port), FAKE5 says so and what to do.

## 1.5.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 1.4.0
New: PHONE REMOTE. Click PHONE in SETTINGS (under PROGRAM), switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets the filter, both envelopes, the effect and the reverb, Arp / Seq / Unison / Glide, HOLD, PANIC and the programs - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 1.3.0
- New: SAVE SYX. Your sound as a Take 5 SysEx file: open the program list and choose "Save this sound as Take 5 SysEx (.syx)" (or Save as Take 5 SysEx on the GLOBAL page). Send the file to your Take 5 with SysEx Librarian, MIDI-OX or your DAW: the Take 5 plays the sound, and WRITE on the Take 5 stores it. Nothing on the Take 5 is overwritten just by sending it. (Request from GerenM, thanks!)
- FAKE5's own extras (chord memory, envelope delay, more than five notes on a sequencer step) have no place on the Take 5 and are left out.

## 1.2.1
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 1.2.0
New: section zoom. Click a section's name (MIXER or ARPEGGIATOR; a small magnifier shows under the mouse) and that section fills the window, sharp and fully playable - handy on small screens and laptops. The X, ESC, a click beside it or on its name again brings back the whole panel. (The MPC version stays as it is.)

## 1.1.0
Sharing sounds made easy: the WRITE window has two new buttons.
- **Folder** opens the folder with your own programs in Explorer, Finder or the file manager.
- **Import...** takes in programs from someone else: pick one or more `.fake5` files, or a `.zip` of them. They show up in the list right away; a program you already have is not replaced.

## 1.0.11
The VOLUME knob turns again (it stayed where it was when dragged or scrolled).

## 1.0.10
After saving a sound of your own, the plugin now stays on it (before, Cubase, FL Studio and other VST3 hosts switched to another patch, so the new one had to be loaded again).

## 1.0.9
New: FAKE5 for Linux - VST3, LV2 and a standalone app (64-bit, built on Ubuntu 22.04). Checked with pluginval like the Windows version.

## 1.0.8
The window opens as large as you left it - also after closing and reopening the DAW (before, it came back at the smallest size). A new instance starts at the size you used last.
Saving your own sounds fixed: the save window now opens inside the plugin (before, it could open hidden behind the DAW's plugin window, so nothing got saved). If Windows keeps apps out of the Documents folder, your sounds are saved in AppData instead. A failed save now says so.

## 1.0.7
(see the release page on GitHub)
