# NIQUE-D0 – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 2.8
- The filter envelope now opens the filter all the way: with CUTOFF closed and the envelope amount at its end it used to stop short of the top. The lower half of the amount knob is as before, the upper half reaches further. Your projects and presets sound as they did. <!-- no-announce -->

## 2.7
- VOICE LIMIT, from 1 to all 64 voices, for a computer that is short of power: the small display at the top, beside OVERSAMPLING. Off as it comes, kept with your project and not with the sound. <!-- no-announce -->
- 4:3 view: the frame of the text display is no longer cut off at the bottom. <!-- no-announce -->

## 2.6
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 2.5
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner the panel is only stretched, and drawn sharp again the moment you stop. <!-- no-announce -->
- The lamps, the wheels and the header are only drawn when they change, not thirty times a second. <!-- no-announce -->

## 2.4
- Fix: LFO RATE and the delay's TEMPO turn their own value right after the window opens (the hidden clock division knob lay on top and took the drag). <!-- no-announce -->
- Fix: the endless knobs and the mouse wheel write one clean automation move each. <!-- no-announce -->
- The window opens a little smaller the first time, so it fits into small screens and FL Studio's frame. <!-- no-announce -->

## 2.3
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 2.2
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 2.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 2.0
- Version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 1.10
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 1.9.15
- Sound: VCM key follow - each voice card now also has its own slight tuning scale, spot on at middle C and a few cents sharp or flat towards the ends of the keyboard, like the expo converters of real voice cards. <!-- no-announce -->

## 1.9.14
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 1.9.13
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->

## 1.9.12
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 1.9.11
- Smoother knobs (two smoothing stages, so DAW automation and the knob's steps glide without stairs): filter sweeps without zipper noise <!-- no-announce -->

## 1.9.10
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 1.9.9
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 1.9.8
- ADAA (antiderivative anti-aliasing) on the drive: far less aliasing on high notes when driven hard <!-- no-announce -->

## 1.9.7
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 1.9.6
- MPE now switches itself on as soon as an MPE controller plays (or sends its MPE message) - no setting needed. The MPE switch still forces it on. <!-- no-announce -->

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
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - WARM PAD (pad), SYNTH BRASS (poly) and FAT BASS (bass). SÜDPOL 1A is an instrument to learn, not a preset dispenser
- Already had SÜDPOL 1A? Your own presets stay right where they are, and the old factory presets are kept for you in Presets/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update

## 1.8.3
- Fix: the ping-pong delay sits as loud on the right as on the left (it leaned to the left)

## 1.8.2
- MPE: switch it on in the preset menu - each note its own pitch bend (48 semitones), pressure and slide (CC 74); saved with the project

## 1.8.1
- Fixed: on systems set to a language that writes decimals with a comma (Polish, German, French ...), the presets loaded with the filter closed and some stayed silent - they now load correctly in every language (Linux especially)

## 1.8.0
- New: VCM (VOICE MODE section, also on the phone): every voice gets its own small, fixed character - a few cents off, its filter a little brighter or darker, its envelopes a shade quicker or slower - like a real instrument built from voice cards. 0 = off, so existing sounds stay as they are.
- Section zoom can be switched on or off in the ? (off by default).

## 1.7.8
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 1.7.7
- Tests: the click test also moves the drives and the distortion. <!-- no-announce -->

## 1.7.6
- Tests: a click test (wave, the effect, delay and reverb in and out, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 1.7.5
- Type a value: Cmd-click (Ctrl-click on Windows/Linux) a knob or fader, type the number (units as shown: k, Hz, ms, s ...) or a switch's setting, Enter. Esc or a click elsewhere closes the box.

## 1.7.4
- Tests: a program change while keys are held is checked on every build (no hanging notes). <!-- no-announce -->

## 1.7.3
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 1.7.2
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.

## 1.7.1
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 1.7.0
- New name: NIQUE D0 is now SÜDPOL 1A (files: SUEDPOL 1A). Your projects still open it, and your saved presets move over to the new folder by themselves. Thanks to the French user who told us what the old name means in French!

## 1.6.0
- The classic panel is back - the one you liked, in a new coat: SIGNAL ORANGE or PETROL. Switch between them with the two swatches beside PHONE at the bottom; your choice is saved with the project.
- The section names sit on tabs in the panel colour, the FREQ knob wears it too, and the LEDs and displays glow amber (orange) or ice blue (petrol).
- A pitch wheel beside the mod wheel, and in NORMAL the AMP ENV now sits next to the oscillators, the MOD ENV right beside the filter it drives.
- Small fixes: POLY / MONO / LEGATO no longer crowd the VOICE MODE name, and the ? button in 4:3 sits cleanly in the bottom strip.

## 1.5.3
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 1.5.2
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 1.5.1
More real knobs: each one is now rendered pixel by pixel under a lamp - a turned aluminium top with its tool marks and the bright streak such a face throws, a knurled crown that glints on the lit side, a polished edge, an engraved line and a soft shadow. No two knobs quite alike. Sharp on any screen.

## 1.5.0
New look: POLAR - NIQUE D0's own design. Brushed blue-grey aluminium, ice-white print, turquoise LEDs and displays, machined aluminium knobs with a knurled rim (a turquoise collar on FREQ), machined keys, and a pitch wheel beside the mod wheel. A little dust and a lamp's reflection on the panel, as on a real instrument. The morph arc is now amber. Same sound, same controls, same places - your presets and both layouts (NORMAL and 4:3) stay as they are.

## 1.4.3
<!-- no-announce -->
- Some presets have new names (same sounds): SPITZE SOLO, FM KEYS.

## 1.4.2
- Larger print on the panel, easier to read, also on a 1080p screen; a long name next to the panel's edge (MST CLK) is no longer cut off.

## 1.4.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 1.4.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 1.3.0
New: PHONE REMOTE. Click PHONE in the red strip at the bottom, switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets the filter, both envelopes, the oscillator and the LFO, the effects, Arp / Hold and the presets - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 1.2.2
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 1.2.1
The top row tidied up: every name (PLAY, PROGRAM, STORE, LIKE, LIKES, INIT, MUTATE, RANDOM, PANIC, OVERSAMPLING, 4:3) now sits on one line, and every key and display below it on one line with the same middle - before, some names hugged the top edge and some sat under their key. The 4:3 layout's second row follows the same grid. Thanks for the feedback!

## 1.2.0
New: section zoom. Click a section's name (OSCILLATORS or FILTER; a small magnifier shows under the mouse) and that section fills the window, sharp and fully playable - handy on small screens and laptops. The X, ESC, a click beside it or on its name again brings back the whole panel. (The MPC version stays as it is.)

## 1.1.0
Sharing sounds made easy: the STORE window has two new buttons.
- **Folder** opens the folder with your own presets in Explorer, Finder or the file manager.
- **Import...** takes in presets from someone else: pick one or more `.nq0` files, or a `.zip` of them. They show up in the list right away; a preset you already have is not replaced.

## 1.0.5
After saving a sound of your own, the plugin now stays on it (before, Cubase, FL Studio and other VST3 hosts switched to another patch, so the new one had to be loaded again).

## 1.0.4
New: NIQUE D0 for Linux - VST3, LV2 and a standalone app (64-bit, built on Ubuntu 22.04). Checked with pluginval like the Windows version.

## 1.0.3
The window opens as large as you left it - also after closing and reopening the DAW (before, it came back at the smallest size). A new instance starts at the size you used last.
Saving your own sounds fixed: the save window now opens inside the plugin (before, it could open hidden behind the DAW's plugin window, so nothing got saved). If Windows keeps apps out of the Documents folder, your sounds are saved in AppData instead. A failed save now says so.

## 1.0.2
(see the release page on GitHub)
