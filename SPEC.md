# ReviVerb QR - Specification v1.2

Status: v1.0 confirmed by user on 2026-12-02 ("recommended plan",
with the product name shortened at the user's request so it does
not reproduce the modelled hardware's name). v1.0.0 built and
uploaded 2026-12-03. v1.1.0 (sections 10-12) implemented in source
on 2026-12-03. On 2026-12-03 the user renamed the whole series
from "Retro Verb" to "ReviVerb" (existing products use similar
names), so this product is now "ReviVerb QR" (version stays 1.1.0;
plugin code, bundle ID and state format unchanged). On 2026-12-26
the user instructed the v1.1.0 Mac build; the source was prepared
that day (preset re-selection fix, public-text cleanup, artifact
rename - see PROGRESS.md), uploaded, and built successfully
(Run #10). On 2026-12-27 the user approved the v1.2.0 GUI
redesign (mockup A2: amber accent, signal-flow knob order);
implemented in source only, GitHub upload / Mac build pending a
separate instruction.
Date: 2026-12-02 (v1.1 additions 2026-12-03, build preparation
2026-12-26, v1.2 GUI 2026-12-27)

## 1. Basic Information
- Name: ReviVerb QR
- Series: ReviVerb (reverb series, separate from the Simple series;
  called "Retro Verb" until the 2026-12-03 rename)
  - Other members: ReviVerb 224 (code RV24, confirmed 2026-12-02,
    build scheduled 2026-12-03), ReviVerb RM (code RVRM, confirmed
    2026-12-02), ReviVerb 480 (code RV48, planned)
- Type: Digital room simulator reverb effect in the style of the
  classic early room-simulation systems. The modelled hardware is
  the sonic model only; its maker and model names are not used in
  the product name, the GUI, or any public text.
- Vendor: keiso (internal metadata only. GUI shows the plugin name only)
- Manufacturer code: Keis (unchanged) / Plugin code: RVQR
- Formats: VST3 / AU / Standalone, JUCE 8.0.10, GitHub Actions
- Minimum macOS: Intel 10.13 or later / Apple Silicon 11 or later, fixed in
  both CMakeLists.txt (before project()) and the workflow; verified with
  vtool after the build. An empty/unparseable vtool result counts as
  unverified, not passed.
- Universal binary (do not switch to Intel-only)
- Bundle ID (proposed): com.keiso.retroverbqr
- Repository: keiso2026/reviverb-qr-plugin (renamed from
  retro-verb-qr-plugin at the v1.1.0 upload, 2026-12-26)
- Version display: small version label in the bottom-right corner of the
  GUI, taken from the project version definition (no hard-coded copy)
- Licence: AGPLv3 (LICENSE file and README licence section, same as all
  other keiso plugins)

## 2. What is modelled from the classic room-simulation style
- The goal is not to "add reverb" but to simulate a room that could
  actually exist. The tail does not spread showily; it adds only the
  air of a room around the source. That transparency is the signature.
- Modulation is intentionally absent. This is the opposite philosophy
  to ReviVerb 224's chorusing tank: with no pitch movement, piano
  and vocals take on no colour from the tail.
- The other signature is Freeze: the tail can be held indefinitely,
  known for ambient / drone use.

Difference from ReviVerb 224: the 224 is darker, its tail moves with
exposed chorus modulation, and it colours the sound with its era.
This plugin is neutral in brightness, has no movement, and adds no
colour on purpose.

Difference from ReviVerb RM: the RM's identity is envelope-shaped
tails (NonLin / Reverse / Ambience). This plugin uses natural decay
only in every program; its identity is the realism of the space and
Freeze, not the shape of the tail.

Difference from Simple Plate: the plate is dense from the very start
and sits forward; this plugin aims for an unobtrusive room that is
hard to notice as an effect until it is bypassed.

## 3. DSP
- Algorithm: unmodulated Feedback Delay Network (FDN) plus early
  reflections linked to Room Size (reflection spacing and density
  scale with the room volume).
- Modulation: none (fixed at zero). No user knob. This is the main
  differentiator from ReviVerb 224, kept separate on purpose.
- Freeze: when ON, the tank input is closed and the feedback is
  switched to hold, so the tail is maintained indefinitely without
  diverging. When OFF, normal decay resumes. Freeze is included in
  v1.0 for this plugin only (it was excluded from ReviVerb 224 /
  RM v1.0), because it is a signature of the modelled style.
- Internal bandwidth is tuned neutral inside the tank, separately
  from the user-facing High Cut control.
- Input mono is spread to both channels; stereo in / stereo out.
- Sample rates: 44.1 kHz to 192 kHz (coefficients recomputed per rate)
- Latency: 0 samples. Tail length reported to the host follows Decay
  (while Freeze is ON, report a long tail).
- Denormal protection included.
- ON/OFF: about 40 ms crossfade, DSP keeps running while bypassed
  (common rule for all keiso plugins).

## 4. Programs (v1.0: 4 programs)
Program changes switch a starting set of room tuning (sizes, density
and diffusion scaling). User parameter values are kept as set, except
where a preset (section 6) is selected.
- Room (default): a standard room
- Small Room: smaller, higher density
- Hall: larger, longer tail
- Space: a very large space; pairs well with Freeze

Not in v1.0: the full modes of the hardware, Echo / Delay programs,
NonLin / Reverse envelope shaping (that is ReviVerb RM's role),
Vintage degradation (bit reduction / noise), MIDI Learn.

## 5. Parameters
| Parameter    | Range              | Default | Notes |
|--------------|--------------------|---------|-------|
| Program      | 4 programs         | Room    | See section 4 |
| Room Size    | 30-30,000 m3 (log) | 1,000 m3 | Main control alongside Decay; larger rooms space the reflections further apart |
| Decay        | 0.3-20.0 s (log)   | 2.0 s   | No effect while Freeze is ON |
| Pre-Delay    | 0-250 ms           | 10 ms   | |
| Bass Decay   | 0.5-2.0 x          | 1.0 x   | Low-frequency decay multiplier |
| Damping      | 2-16 kHz equiv.    | 9 kHz   | High-frequency decay; more neutral than the 224 |
| Density      | 0-100 %            | 85 %    | High by default for a dense, unobtrusive room; lower values sound grainier |
| Low Cut      | 20-500 Hz          | 60 Hz   | Input side |
| High Cut     | 4-20 kHz           | 15 kHz  | Brighter / more neutral than 224 (12 kHz) and RM (14 kHz) by design |
| Width        | 0-100 %            | 100 %   | |
| Mix          | 0-100 %            | 100 %   | Default 100 %: user uses sends, not inserts (preference set 2026-12-02) |
| Output       | -24 to +12 dB      | 0 dB    | |
| Freeze       | ON/OFF             | OFF     | Holds the tail indefinitely; lamp-style indicator in GUI |
| ON/OFF       | -                  | ON      | 40 ms crossfade |

## 6. Presets (applied only on selection, program included)
- Init: Room, the defaults above
- Natural Vocal: Room / Room Size 500 m3 / Decay 1.4 s
- Piano Room: Room / Room Size 2,000 m3 / Decay 2.8 s / Density 90 %
- Large Hall: Hall / Decay 6.0 s / Bass Decay 1.3 x
- Frozen Space: Space / Decay 12.0 s (Freeze is switched ON manually
  by the user; the preset itself does not latch Freeze)

Added for v1.1 (user request 2026-12-03). All presets in this plugin, old and new,
are original to this project - none reproduce hardware factory data.
- Small Vocal Booth: Small Room / 80 m3 / Decay 0.8 s / Pre-Delay 0 ms / Density 90 %
- Drum Room: Room / 300 m3 / Decay 1.1 s / Bass Decay 0.8 x / Damping 7 kHz
- Acoustic Guitar: Room / 800 m3 / Decay 1.8 s / Pre-Delay 20 ms
- Strings Hall: Hall / 8,000 m3 / Decay 4.5 s / Bass Decay 1.2 x / Density 95 %
- Cathedral: Hall / 20,000 m3 / Decay 9.0 s / Pre-Delay 40 ms / Bass Decay 1.5 x
- Dark Ambient: Space / 15,000 m3 / Decay 15.0 s / Damping 4 kHz / High Cut 8 kHz
- Bright Air: Small Room / 150 m3 / Decay 1.2 s / Damping 14 kHz / High Cut 18 kHz / Density 70 %

Space-type presets in the spirit of the real-space factory concept
of the modelled family (real and playful spaces), added for v1.1 at
the user's request on 2026-12-03. Generic space names, values
original to this project:
- Living Room: Small Room / 50 m3 / Decay 0.6 s / Damping 6 kHz
- Wardrobe: Small Room / 30 m3 / Decay 0.4 s / Damping 3 kHz / Density 90 %
- Oil Tank: Small Room / 35 m3 / Decay 2.2 s / Damping 15 kHz / High Cut 18 kHz / Density 100 %
- Cave: Space / 5,000 m3 / Decay 7.0 s / Bass Decay 1.6 x / Damping 5 kHz / Density 95 %
- Railway Station: Hall / 12,000 m3 / Decay 5.5 s / Pre-Delay 30 ms / Density 80 %
- Swimming Pool: Hall / 6,000 m3 / Decay 3.5 s / Damping 12 kHz / High Cut 17 kHz / Density 90 %
- Backyard: Room / 200 m3 / Decay 0.9 s / Density 50 % / High Cut 10 kHz
- Basilica: Space / 30,000 m3 / Decay 14.0 s / Pre-Delay 60 ms / Bass Decay 1.4 x
Total presets: 20 (Init + 19).

## 7. GUI
- Title: "REVIVERB QR" only (no developer name, no modelled-hardware
  names), letter-spaced uppercase.
- Design (v1.2.0, approved mockup A2 2026-12-27): same design
  language as ReviVerb 480 / 224 - dark charcoal panel, corner
  screws, LCD-style PROGRAM / PRESET fields (plain button + own
  PopupMenu; preset re-selection re-applies, user presets stay
  integrated in the preset menu with save/delete), A / > / B
  buttons (copy ">" 28 px), red LED ON, uppercase labels, amber
  accent #FFB84D (480 green, 224 blue, QR amber). FREEZE is an
  amber-lamp button in the header row left of A/>/B (lit when on,
  dim when off); the LCD fields are narrower than 224's to fit it.
- Knob order follows the signal flow: top row (5 large, value in an
  LCD box below) PRE-DELAY / DECAY / ROOM SIZE / DENSITY / WIDTH;
  bottom row (6 smaller, value text below) BASS DECAY / DAMPING /
  LOW CUT / HIGH CUT / MIX / OUTPUT (Mix/Output bottom-right,
  series rule).
- Version label: small, bottom-right, from the project version
  definition.
- Size: 720 x 420 px (same as ReviVerb 480 / 224). DSP, parameter
  IDs and state format unchanged from v1.1.0; existing DAW projects
  and user presets load unchanged.

## 8. Confirmed decisions (2026-12-02)
1. Name is ReviVerb QR, code RVQR. History: the user first shortened
   the working title because reproducing the modelled hardware's
   model name in the title was judged too close; on 2026-12-03 the
   series name changed from "Retro Verb" to "ReviVerb" (existing
   products use similar names), giving "ReviVerb QR". The modelled
   hardware's maker and model names are not used in the product
   name, the GUI, or any public text.
2. Programs are the 4 listed in section 4.
3. Freeze is included in v1.0 (exception to the 224 / RM rule, because
   it is a signature of the modelled style).
4. No modulation at all; no Chorus knob.
5. No Vintage degradation in v1.0.

## 10. User presets (v1.1)
- The user can save the current settings under any name and recall
  them later. User presets appear in the editor's preset menu as
  "User: <name>" below a separator, together with Save and Delete
  entries (shared-template form; until the 2026-12-26 build
  preparation they sat behind a separate "User" button next to a
  factory-preset combo, and were integrated into the one menu when
  the preset re-selection fix replaced that combo with the plain
  PresetMenuButton trigger).
- Storage: one JSON file per preset in
  File::userApplicationDataDirectory / "keiso" / "ReviVerb QR" /
  "User Presets" / <sanitised name>.json (format tag
  "RetroVerbQrUserPreset", version 1). Names are sanitised (path
  separators and control characters removed). They persist across
  DAW sessions and plugin updates.
- What is stored: EVERY parameter except the Preset selector itself
  (Program, Room Size, Decay, Pre-Delay, Bass Decay, Damping,
  Density, Low Cut, High Cut, Width, Mix, Output, Bypass - and
  Freeze, see below). Loading applies the values through the APVTS
  parameter system on the message thread; no file IO happens on the
  audio thread (the list is read when the menu is opened).
- Freeze handling (decided for v1.1): Freeze IS stored and restored.
  Rationale: a held tail is part of the sound the user saved. This
  intentionally differs from the factory "Frozen Space" preset,
  which does not latch Freeze (a factory preset should not surprise
  the user with an endless tail; a user preset is the user's own
  explicit snapshot). The editor's Freeze toggle follows the
  parameter via the existing timer refresh.

## 11. A/B comparison (v1.1)
- Two snapshots, A and B, with separate A and B buttons (title row,
  right side); the active slot's button is lit. Edits are
  automatically captured into the outgoing slot when switching; an
  uninitialised incoming slot starts as a copy of the current
  settings, an initialised one is applied through the parameter
  system.
- A copy button (">", 28 px wide, title/tooltip "Copy A to B") sits between the
  A and B buttons and copies A's contents into B (the same
  copyABSlotAToB semantics as ReviVerb 480): if A is the active
  slot, the current settings are captured into A first; if neither
  slot has been used yet, A is initialised from the current
  settings first. Copying never switches the active slot and never
  changes the current sound, and the copied B is stored in the DAW
  state like any other slot content (section below), even if B was
  never activated.
- Snapshots cover the same parameter set as user presets (section
  10, Freeze included, Preset selector excluded).
- Persistence: both slots and the active slot are stored in the DAW
  state as an "ABState" child tree of the APVTS state (activeSlot
  plus the two snapshots as JSON strings), so they survive project
  save / reopen.
- Backward compatibility: a state saved by v1.0.0 has no ABState
  child; loading it leaves both slots uninitialised and the active
  slot at A. Nothing else changes.

## 12. Parameter-change smoothing fixes (v1.1, common reverb fix)
Reported on ReviVerb 224 and applied here identically:
1. Pre-Delay: the delay time is no longer smoothed (smoothing
   varispeeded the read position and pitch-bent the signal). A
   dual-tap crossfade is used instead: when the target changes by
   more than ~1.5 ms, the old tap and the new tap are crossfaded
   over 90 ms with both tap positions static. Smaller changes apply
   immediately; a mid-fade retarget continues from the current
   blend position.
2. Other DSP parameters (Room Size, Decay, Bass Decay, Damping,
   Density, Low Cut, High Cut, Width): smoothing lengthened from
   50 ms (30 ms for the cuts) to 120 ms. Mix / Output / Bypass gain
   smoothing is unchanged (20 / 20 / 40 ms).
3. Program change: the wet signal dips to zero over 50 ms, the
   tank tuning (dspProgram) is switched at the bottom of the dip,
   and the wet fades back in over 50 ms. Flipping back to the
   loaded program mid-fade-out just fades back in.
Static sound is unchanged; the only cost is parameters following
the knob with up to ~0.1 s lag and one extra delay tap.

## 13. Verification before delivery
- Linux local build first (VST3 / Standalone) as a code check only.
- DSP sanity checks with impulse input, including: tail length follows
  Decay and Room Size, Freeze holds the tail without divergence / NaN
  and releases back to normal decay when switched OFF, no pitch
  modulation in the tail, bypass is dry-only with no tail.
- Mac build on GitHub Actions; if the arm64 runner fails to start, switch
  to macos-15-intel instead of re-queueing the same runner.
- vtool minos reported separately for Intel and Apple Silicon.
- Artifact confirmed to contain VST3 and AU before delivery.
- DAW check by the user (load, sound, Room Size / Decay behaviour,
  Freeze hold and release, ON/OFF click check) is still required after
  delivery; do not call the plugin finished before that confirmation.

## 14. Preset re-selection (v1.1.0, folded in 2026-12-26)
- Choosing the currently displayed factory preset again re-applies
  it (so tweaked knobs can be reset to the shown preset). The
  trigger is a plain button (PresetMenuButton) opening the editor's
  own PopupMenu, which reports every chosen id including the
  current one and 0 on dismiss; the processor's
  requestPresetReapply() makes the apply poll honour the
  re-selection. A ComboBox showPopup() override must not be used
  (it latches JUCE's private menuActive flag; the menu would open
  only once). User presets, Save and Delete live in the same menu
  (section 10). Verified headlessly by the editor-sequence tests
  in Test/TestMain.cpp.
