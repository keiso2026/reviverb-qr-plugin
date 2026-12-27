# Retro Verb QR - progress notes

- 2026-12-03: Build started immediately at the user's request (the
  scheduled 2026-12-03 11:00 JST start was cancelled by the user).
  - Vendor keiso, manufacturer Keis, plugin code RVQR, bundle ID
    com.keiso.retroverbqr, JUCE 8.0.10. Product name / GUI title is
    "Retro Verb QR" only - no modelled-hardware maker/model names
    and no vendor name in the GUI.
  - Spec v1.0 confirmed 2026-12-02 in SPEC.md. Mix default is 100 %
    (user rule 2026-12-02, send use; the current SPEC.md section 5
    already carries 100 %).
  - DSP (Source/QrReverb.h, original implementation, adapted from the
    proven Retro Verb RM tank topology): unmodulated feedback tank
    (NO modulation anywhere - no LFO, no modulated allpasses; that is
    the differentiator of the modelled style from Retro Verb 224) + tapped early
    reflections whose spacing scales with Room Size. Room Size also
    scales the effective tank decay (cube-root volume factor, x1.0 at
    the 1,000 m3 default). 4 programs (Room / Small Room / Hall /
    Space) via decay-scale / ER-level / density-boost multipliers.
    Freeze: closes the reverb input and blends the loop gains to a
    60 s-equivalent hold (smoothed over ~10 ms); OFF resumes the
    normal decay. ON/OFF ~40 ms crossfade, DSP runs while bypassed.
  - CMAKE_OSX_DEPLOYMENT_TARGET 10.13 in CMakeLists (before project())
    and in the workflow configure step; runner macos-15-intel from the
    start; workflow .github/workflows/build-mac.yml with the strict
    vtool minos check (FAILS if a value is empty/unparseable; limits
    Intel 10.13 / arm64 11.0), artifact name RetroVerbQR-macOS.
  - LICENSE: AGPL-3.0 full text, copied from vst-retro-verb-rm and
    verified identical to vst-simple-plate (md5
    eb1e647870add0502f8f010b19de32af). README licence section states
    Copyright (C) 2026 keiso and JUCE 8 used under AGPLv3.
  - GitHub connector status at build start: not_connected, and the
    gh CLI is not logged in either. Repo creation / upload will need
    the signed-in browser route (as used for previous plugins); a
    generic build agent cannot operate the live browser, so if that
    route is unavailable in this run it will be reported as the one
    remaining step, with the exact upload file set listed below.
- 2026-12-03: Local Linux build completed and verified.
  - Configure used the shared local JUCE source
    (FETCHCONTENT_SOURCE_DIR_JUCE -> vst-simple-exciter's _deps/juce-src,
    JUCE 8.0.10); the shipped CMakeLists still fetches JUCE 8.0.10
    itself on GitHub Actions.
  - First parallel build was OOM-killed by the VM (cc1plus "Killed
    signal", not a code error) and one retry hit a transient missing
    Xrandr.h view (the header exists and compiles standalone);
    rebuilding with -j2 then succeeded with no errors: VST3
    ("Retro Verb QR.vst3", .so 4.9 MB), Standalone ("Retro Verb QR",
    5.6 MB) and the RetroVerbQRTest harness all built. This is a code
    check only; it does not prove the macOS build.
  - DSP sanity test (impulse at 48 kHz, Mix 100%, Pre-Delay 0):
    ALL 18 checks PASSED (final run; measured values below).
    - Room: Decay 0.5 s -> -60 dB tail 1.33 s; Decay 2.0 s -> 2.23 s
      (monotonic with Decay; the 0.5 s value measures long because the
      window-RMS method counts the density build-up - same behaviour
      as Simple Plate / Retro Verb RM). Peaks 0.081, finite.
    - Stereo decorrelation: diff RMS / output RMS = 1.41 (the value
      for uncorrelated equal-power channels).
    - Room Size at Decay 2.0 s: 100 m3 -> tail 1.83 s;
      10,000 m3 -> 3.08 s (tail follows Room Size).
    - Freeze (Decay 2.0 s, ON at +1.0 s): hold window 1.3-1.8 s RMS
      0.00012, hold window 3.3-3.8 s RMS 0.00008 (0.67 x - holds,
      finite, no divergence); OFF at +4.0 s -> window 6.3-6.8 s RMS
      0.000000 (normal decay resumed).
    - No modulation: steady 440 Hz sine, zero-crossing rate measured
      440.0 Hz in both the 1.5-2.0 s and 2.5-3.0 s windows.
    - Frozen Space preset: program=Space, decay=12.0, freeze stays 0
      (does not latch Freeze, per SPEC).
    - Bypass: peak 1.000, -60 dB tail 0.03 s (dry impulse at unity,
      no reverb tail). All renders finite (no NaN/inf).
  - One test-harness calibration error was found and fixed during
    testing (not a DSP bug, no DSP code or thresholds changed): the
    first sine run reported zc2 = 0.0 Hz because the 3.0 s render was
    281 blocks = 2.997 s, so the 2.5-3.0 s measurement window ran past
    the end of the buffer and the helper returned 0. The render was
    lengthened to 3.5 s; both windows then measured exactly 440.0 Hz.
  - GUI layout verified arithmetically against PluginEditor.cpp
    (window 680x380, padding 16 -> content 648x348, y 16..344):
    title 30 + gap 6 + selector row 28 + gap 10 + row A 150 + gap 6 +
    row B 98 = 328, y 16..344. Selector row: 64+6+150+10+50+6+170
    (Program/Preset) + Freeze 100 + ON 76 + slack 16 = 648. Row A:
    Decay 156 + gap 12 + Room Size 156 + gap 12 + 3 x 104 = 648.
    Row B: 6 x 108 = 648 exactly. Text boxes (90 / 84 / 78 wide) fit
    their columns (156 / 104 / 108). Version label sits at y 364..378,
    below the content area (ends 344). No overflow found.
- GitHub upload set for the new repo keiso2026/retro-verb-qr-plugin
  (repo path = local path below; everything else, including build/,
  configure.log, build.log, build2.log, build3.log, build-test.log
  and build-test-build.log, is excluded):
  - LICENSE
  - README.md
  - SPEC.md
  - PROGRESS.md
  - CMakeLists.txt
  - .gitignore
  - Source/QrReverb.h
  - Source/PluginProcessor.h
  - Source/PluginProcessor.cpp
  - Source/PluginEditor.h
  - Source/PluginEditor.cpp
  - Test/TestMain.cpp
  - .github/workflows/build-mac.yml
- GitHub upload / Mac build: NOT DONE in this run - BLOCKED.
  The GitHub connector reports not_connected and `gh auth status`
  reports no login, and this build agent has no live-browser access,
  so the signed-in browser route used for the previous plugins must
  be run by the parent agent: create keiso2026/retro-verb-qr-plugin
  (Public), upload the 13 files above, the workflow (macos-15-intel,
  strict vtool step) then runs automatically on push; verify the
  RetroVerbQR-macOS artifact contains VST3 + AU and record the
  vtool minos per architecture (Intel / arm64) from the run log.
- DAW check by user: not yet.
- 2026-12-03: GitHub upload / Mac build completed.
  - Repo: https://github.com/keiso2026/retro-verb-qr-plugin (Public,
    all 13 files at the correct paths; uploaded via the web editor
    because the /upload route stalled in that browser environment;
    LICENSE copied verbatim from the identical sibling file).
  - Actions Run #1: SUCCESS (macos-15-intel, ~11 min):
    https://github.com/keiso2026/retro-verb-qr-plugin/actions/runs/46928441791
  - Artifact: RetroVerbQR-macOS, 12.2 MB; the job log's artefact
    listing confirms both VST3 and AU (.component) are included.
  - vtool minos (values actually printed, not empty): VST3 / AU /
    Standalone all Intel 10.13 / Apple Silicon 11.0 - verified.
  - DAW check by user: not yet.
- 2026-12-03: user confirmed the DAW check of v1.0.0 (no problems in
  light use). User asked for more presets; 7 new original presets added
  to the source (Small Vocal Booth / Drum Room / Acoustic Guitar /
  Strings Hall / Cathedral / Dark Ambient / Bright Air, total 12) and
  the project version bumped to 1.1.0. SOURCE CHANGE ONLY - build is
  pending the user's instruction, as requested.
- 2026-12-03: 8 space-type presets in the spirit of the real-space
  factory concept of the modelled family added to the source at the
  user's request (Living
  Room / Wardrobe / Oil Tank / Cave / Railway Station / Swimming
  Pool / Backyard / Basilica; generic names, original values).
  Total presets now 20. Still v1.1.0, SOURCE ONLY - build pending
  the user's instruction.
- 2026-12-03: user reported the README install commands error out:
  the two xattr lines contained literal backslashes before the quotes
  (\"Retro Verb QR.vst3\"). Checked all files: only README.md was
  affected (4 backslashes), the sibling READMEs (RM / 224 / Plate)
  are clean. Fixed in the local README. The GitHub README still has
  the bug; fix it together with the v1.1 upload (a README-only push
  would trigger a redundant full build of the v1.0.0 source).

- 2026-12-03: PENDING common reverb fix (reported on Retro Verb 224,
  user decision: no rebuild for this alone; apply at the next build).
  Moving a parameter quickly (esp. Pre-Delay) produces a brief
  smeared / pitchy artefact. At the next build: (1) Pre-Delay uses a
  dual-tap crossfade (80-100 ms, taps static, fade starts when the
  change exceeds ~1-2 ms) instead of smoothing the delay time;
  (2) other parameters' smoothing lengthened to 100-150 ms;
  (3) Program change gets a short wet fade (50-100 ms).
  Full details in ~/workspace/vst-retro-verb-224/PROGRESS.md.
- 2026-12-03: v1.1 features implemented in the SOURCE (version stays
  1.1.0; GitHub upload / Mac build still pending the user's
  instruction). Mirrors the Retro Verb 480 v1.1 design
  (ParameterSnapshot.h / processor pattern); divergences noted below.
  1. User presets: new Source/ParameterSnapshot.h (namespace rvqr,
     adapted from the 480 header). One JSON file per preset in
     userApplicationDataDirectory / "keiso" / "Retro Verb QR" /
     "User Presets" (format "RetroVerbQrUserPreset" v1). Snapshots
     store EVERY parameter except the Preset selector - including
     Bypass and, by decision, Freeze (a held tail is part of the
     saved sound; differs deliberately from the factory Frozen Space
     preset, which does not latch Freeze). All file IO is on the
     message thread; values are applied through the APVTS.
  2. A/B comparison: processor holds two snapshots; switching
     auto-keeps the outgoing slot's edits, an uninitialised incoming
     slot starts as a copy of the current settings. Slots + active
     slot persist in the DAW state as an "ABState" child tree of the
     APVTS state (snapshots as JSON strings, same as 480). v1.0.0
     states (no ABState child) load with empty slots - verified by
     test.
  3. Pending common reverb fix (from the 224 report) implemented in
     the processor, identical in structure to the 480 version:
     Pre-Delay dual-tap crossfade (90 ms, taps static, fade starts
     when the change exceeds ~1.5 ms, mid-fade retarget supported),
     replacing the 30 ms delay-time smoothing; other DSP parameters'
     smoothing lengthened to 120 ms (Room Size / Decay / Bass Decay
     / Damping / Density / Low Cut / High Cut / Width; Mix / Output /
     Bypass gains unchanged at 20 / 20 / 40 ms); Program change now
     dips the wet signal over 50 ms, switches the tank tuning
     (dspProgram) at the bottom, and fades back over 50 ms.
  Editor changes (PluginEditor.h/.cpp):
  - The factory preset combo now lists all 20 presets (v1.0.0's
    editor listed only the first 5 while the parameter already had
    20 choices in v1.1 - that mismatch is fixed).
  - "User" TextButton in the selector row opens a popup menu: user
    presets as "User: <name>" below a separator, plus "Save Current
    as User Preset..." (name dialog with overwrite confirmation)
    and a "Delete User Preset" submenu. Divergence from a literal
    in-combo integration: user entries are NOT items of the factory
    combo, because its ComboBoxAttachment would map extra item IDs
    onto the Preset parameter; the 480 editor UI was not yet
    implemented, so QR's menu-button form is the reference here.
  - A/B button in the title row (right side) showing the active
    slot letter; the timer refresh keeps it in sync after state
    loads.
  - GUI layout re-verified arithmetically (window 680x380, padding
    16 -> content 648 wide): title row = title label (576) + A/B
    label 28 + gap 4 + A/B button 40 = 648. Selector row = Program
    label 56 + gap 4 + combo 128 + gap 8 + Preset label 42 + gap 4
    + combo 148 + gap 6 + User button 58 + gap 6 + FREEZE 96 + ON
    72 + slack 20 = 648. Rows A / B and the version strip are
    unchanged from v1.0.0 (648 exactly, version at y 364..378). No
    overflow.
  Verification (local Linux, code check only):
  - Configure note: a fresh configure in a new dir stalled / was
    OOM-killed on this VM; the existing build/ dir was reused.
    /usr/include/X11/extensions/Xrandr.h is absent on this VM, so
    the local header tree ~/workspace/x11-headers/usr/include was
    put on CPLUS_INCLUDE_PATH / C_INCLUDE_PATH (environment-only,
    no project change). Full build with -j2 SUCCEEDED: VST3,
    Standalone and RetroVerbQRTest all built with no errors.
  - DSP test harness: ALL 27 checks PASSED - the 18 existing checks
    with thresholds UNCHANGED and measured values identical to the
    v1.0.0 run (Room tails 1.33 s / 2.23 s, Room Size 1.83 s /
    3.08 s, Freeze hold RMS 0.00012 -> 0.00008, released 0.000000,
    sine 440.0 Hz in both windows, bypass peak 1.000 / tail
    0.03 s), plus 9 new checks: A/B auto-keep + restore (Decay
    3.5 restored after editing B to 5.0), A/B state round-trip
    (slot B Decay 5.0 and active slot survive), v1.0.0 state
    without ABState loads with empty slots, user preset
    save/exists/load/delete round-trip in the real preset folder
    (Decay 4.2, Room Size 777, Freeze ON all restored; file
    deleted after the test).
  - Not verified here: the editor UI behaviour in a real DAW
    (menu/dialog interaction is message-thread JUCE code that
    compiled and follows the 480 pattern, but the headless harness
    does not open the editor), and the audible absence of the old
    Pre-Delay artefact (the fix is structural - taps never glide -
    and the static-response tests are unchanged; final judgement
    is the user's DAW check after the v1.1 build).
  - GitHub upload set gains one file: Source/ParameterSnapshot.h
    (14 files total). GitHub / Mac build remain pending.

- 2026-12-03: Product renamed "Retro Verb QR" -> "ReviVerb QR"
  (SOURCE ONLY - GitHub upload / Mac build NOT done; they remain for
  the later, separately instructed v1.1 build). The user renamed the
  whole series from "Retro Verb" to "ReviVerb" (existing products use
  similar names; RE:Verb and RVerb were also considered and
  rejected). Version
  stays 1.1.0. Mirrors the Retro Verb RM rename of the same day.
  - Changed: CMakeLists PRODUCT_NAME and the test target's
    JucePlugin_Name -> "ReviVerb QR" (plus the test-harness option
    description); GUI title label "Retro Verb QR" -> "ReviVerb QR"
    (PluginEditor.cpp; plain centred label, unlike RM's split
    two-label header, so no repositioning was needed); user preset
    folder userApplicationDataDirectory / keiso / "ReviVerb QR" /
    "User Presets" (ParameterSnapshot.h getUserPresetDirectory);
    SPEC.md and README.md now use the new name throughout, including
    the series-member references (ReviVerb 224 / RM / 480, as RM's
    SPEC did; README history section records the rename, and its
    xattr install commands now point at "ReviVerb QR.vst3" /
    "ReviVerb QR.component" with the earlier backslash fix kept);
    source comments updated (PluginProcessor.h, ParameterSnapshot.h,
    QrReverb.h, TestMain.cpp). The workflow artifact name stays
    "RetroVerbQR-macOS" (and the zip RetroVerbQR-macOS.zip) -
    the same choice RM made (RetroVerbRM-macOS kept), so
    build-mac.yml is unchanged.
  - Deliberately UNCHANGED: plugin code RVQR, manufacturer code
    Keis, bundle ID com.keiso.retroverbqr (DAW recognition
    preserved), parameter IDs, state format (v1.0.0 / v1.1.0 states
    still load; the ABState format is unchanged), DSP behaviour,
    CMake project/target names (RetroVerbQR / RetroVerbQRTest -
    internal identifiers only), C++ class names
    (RetroVerbQrAudioProcessor etc.), the user-preset file format
    string "RetroVerbQrUserPreset" (never shown to the user), the
    local folder name, and the GitHub repository name
    retro-verb-qr-plugin. No migration from the old preset folder:
    the user confirmed they have never saved a user preset.
  - Historical entries above keep the old name as the record of
    v1.0.0 / v1.1.0 at the time; this entry is the rename record.
  - GUI layout re-verified arithmetically after the change (window
    680x380, padding 16 -> content 648x348, y 16..344): title row
    (30 high) = A/B button 40 + gap 4 + A/B label 28 taken from the
    right, title label gets the remaining 576; the new title
    "ReviVerb QR" is 11 glyphs vs 13 before at the same 20 pt bold,
    centred, so it is strictly narrower and fits with more margin.
    Selector row, rows A / B and the version strip are unchanged
    (648 exactly, version at y 364..378). No overflow.
  - Verification: local Linux build succeeded (exit 0; VST3
    "ReviVerb QR.vst3" with a 5.19 MB .so, Standalone "ReviVerb QR"
    5.9 MB and RetroVerbQRTest all built; generated JuceHeader.h
    ProjectInfo::projectName is "ReviVerb QR", versionString still
    "1.1.0"). The build shared the VM with the parallel 224 / RM /
    480 rename builds and took ~40 min wall-clock; one premature
    "exit=0" delivery from the shell wrapper was caught and the
    build was re-checked against the real process / artefacts
    before trusting it. DSP test harness (fresh binary): ALL 27
    checks PASSED, thresholds unchanged, measured values identical
    to the v1.1 run (Room tails 1.33 s / 2.23 s, Room Size 1.83 s /
    3.08 s, Freeze hold RMS 0.00012 -> 0.00008, released 0.000000,
    sine 440.0 Hz in both windows, bypass peak 1.000 / tail
    0.03 s); the user-preset round-trip test used the NEW folder
    (~/.config/keiso/ReviVerb QR/User Presets was created). Strings
    in the fresh test binary and the VST3 .so contain "ReviVerb QR"
    and no "Retro Verb QR". Grep of the tree (excluding build/ and
    logs): no current/user-visible "Retro Verb" remains - the only
    hits are the historical entries above, the rename records in
    SPEC.md / README.md, and this entry. Stale pre-rename artefacts
    ("Retro Verb QR.vst3" etc.) still sit in build/ next to the new
    ones; they are local build output only and not part of the
    upload set.
  - Noted, not changed (pre-existing, unrelated to the rename): the
    test target's JucePlugin_VersionString in CMakeLists.txt is
    still "1.0.0" while the project version is 1.1.0 (RM's test
    target carries "1.1.0"). It only affects the test binary's
    ProjectInfo, not the shipped plugin.
- 2026-12-03: NOTE for the next build (user instruction relayed from
  the ReviVerb RM chat): at the next build timing, also rename the
  GitHub repository retro-verb-qr-plugin -> reviverb-qr-plugin to
  match the new product name (RM did the same rename on 2026-12-03:
  retro-verb-rm-plugin -> reviverb-rm-plugin). GitHub redirects the
  old URL automatically. Do NOT do this now; it belongs with the
  separately instructed v1.1 build/upload step.
- 2026-12-03: A -> B copy function added (SOURCE + LOCAL TESTS ONLY;
  version stays 1.1.0, folded into the build-pending v1.1.0 source;
  GitHub / Mac build still pending). Mirrors ReviVerb 480's v1.2.0
  implementation (copyABSlotAToB), adapted to QR's classes.
  - Processor (PluginProcessor.h/.cpp): new copyABSlotAToB(),
    identical semantics to 480: slot-only operation - it never
    applies a snapshot, switches the active slot, or changes the
    live parameters. If A is active OR A has never been initialised,
    A's stored snapshot is first refreshed from the live settings
    (captureParameterSnapshot); then abSlotB = abSlotA. Persistence
    needed no change: getStateInformation already serialises both
    slots unconditionally in the ABState child, so a copied B is
    stored even when B was never activated (verified by test).
  - Editor (PluginEditor.h/.cpp): the single toggle abButton is
    replaced by the 480-style arrangement - abButtonA { "A" },
    abCopyButton, abButtonB { "B" } - with updateABButtons()
    (toggle-state sync, same logic as 480) replacing
    updateABButtonText(); the timer refresh calls the new name.
    The copy button shows ">" (ASCII, 28 px wide - the earlier arrow
    glyph rendered as "..." in the DAW), title and
    tooltip "Copy A to B", and its onClick calls
    audioProcessor.copyABSlotAToB() then updateABButtons().
    Colours deliberately stay at QR's TextButton defaults (480 sets
    explicit dark/blue colours; QR's other TextButtons use the
    defaults, so QR's visual style is unchanged).
  - Layout re-verified (window 680x380, padding 16 -> content 648
    wide): title row (30 high) now takes from the right: B button
    26 + gap 4 + copy button 22 + gap 4 + A button 26 + gap 4 +
    A/B label 28 = 114, so the title label gets 648 - 114 = 534
    (was 576 with the old 40-wide toggle). Selector row, rows A / B
    and the version strip are unchanged (648 exactly, version at
    y 364..378). No overflow. The layout comment at the top of
    PluginEditor.cpp was updated with the new numbers.
  - Docs: SPEC.md section 11 now describes the separate A / B
    buttons and the copy button behaviour; README.md's A/B line was
    updated to the A / B button wording and one line about the
    ">" copy button was added.
  - Verification (local Linux, code check only): full build with
    -j2 in the existing build/ dir SUCCEEDED (VST3 "ReviVerb
    QR.vst3", Standalone and RetroVerbQRTest; the X11 header
    workaround via ~/workspace/x11-headers on CPLUS_INCLUDE_PATH /
    C_INCLUDE_PATH was used again - environment only). DSP test
    harness: ALL 33 checks PASSED = the 27 existing checks with
    thresholds UNCHANGED and measured values identical to the
    previous runs (Room tails 1.33 s / 2.23 s, Room Size 1.83 s /
    3.08 s, Freeze hold 0.00012 -> 0.00008, released 0.000000, sine
    440.0 Hz in both windows, bypass peak 1.000 / tail 0.03 s),
    plus 6 new A/B copy checks: copy from an unused A/B initialises
    both slots; B receives A's edited settings (Decay 3.5); the
    active slot and live values are unchanged by the copy; a second
    copy after a further edit refreshes A first (B Decay 5.0); the
    copied B survives a getStateInformation/setStateInformation
    round trip without B ever being active; copying while B is
    active restores B from the stored A (2.5) while the live sound
    (6.0) and active slot stay untouched.
  - Not verified here: the editor buttons' behaviour in a real DAW
    (the headless harness does not open the editor; the editor code
    compiled and mirrors the 480 arrangement), and anything on
    macOS. GitHub upload (now including this change) and the Mac
    build remain pending the user's separate instruction.

- 2026-12-26: v1.1.0 build preparation (user instructed the build
  today, "build it"; version stays 1.1.0). All pending next-build
  items folded into the source in one go. GitHub upload, the
  repository rename (retro-verb-qr-plugin -> reviverb-qr-plugin)
  and the Mac build are the next step and are NOT done in this
  source-preparation pass.
  1. Preset re-selection fix (pending since 2026-12-10), ported
     from the shared template / ReviVerb 140 as built: the factory
     preset ComboBox is replaced by a plain PresetMenuButton
     trigger opening the editor's own PopupMenu (reports every
     chosen id, including the currently shown preset, and 0 on
     dismiss), plus processor requestPresetReapply() honoured by
     the apply poll in applyPresetIfChanged(). No ComboBox
     showPopup() override anywhere. Choice made: user presets were
     INTEGRATED into the one preset menu (template form -
     "User: <name>" items below a separator, Save entry, Delete
     submenu listing every user preset, as before) and the
     separate "User" button was removed; Save (with overwrite
     confirmation), load (with failure alert) and delete behaviour
     are otherwise unchanged, and the shown user preset name is
     tracked for the button display and menu tick. Layout kept at
     680x380 with the same selector-row element widths (Program
     56+4+128, Preset 42+4+148, FREEZE 96, ON 72); the removed
     User button's 58+6+6 became slack (90 total) between the
     preset button and FREEZE. Title row: copy button is ">"
     28 px (already in code), title label 528 wide; the stale
     layout comment (22) was corrected.
  2. Public-text cleanup (pending since 2026-12-13): the modelled
     hardware's maker/model names removed or blurred throughout
     README.md, SPEC.md, PROGRESS.md (historical entries rewritten
     generically too, since this file is uploaded), Source/* and
     Test/* comments; the README disclaimer no longer names a
     maker. Generic wording used: "classic early room-simulation
     systems" / "the modelled style". Plugin code RVQR, bundle ID,
     parameter IDs, state format and the user-preset format string
     are unchanged. Stale arrow-glyph copy-button mentions in
     README/SPEC/PROGRESS updated to ">".
  3. Artifact rename (pending since 2026-12-14):
     .github/workflows/build-mac.yml now produces
     ReviVerbQR-macOS (ditto zip name, upload-artifact name and
     path; 3 mentions), and the README download step matches.
     Historical artifact-name mentions above stay as the record of
     the v1.0.0 build.
  4. README consistency: xattr lines verified backslash-free with
     the real paths "ReviVerb QR.vst3" / "ReviVerb QR.component"
     (the 2026-12-03 fix) and the Automator folder-action section
     (pending since 2026-12-11) is in place; the preset table now
     lists all 20 factory presets (it still showed only the v1.0
     five) and the parameter table says 20; a v1.1.0 changelog
     entry was added. SPEC.md status/section 10 updated to the
     integrated-menu form and a section 14 documents the
     re-selection pattern. The test target's
     JucePlugin_VersionString in CMakeLists.txt was aligned from
     1.0.0 to 1.1.0 (test binary only, noted as stale on
     2026-12-03).
  - Verification (local Linux, code check only): full build in
    the existing build/ dir (-j2, shared JUCE source, x11-headers
    include workaround) SUCCEEDED for VST3 ("ReviVerb QR.vst3"),
    Standalone, RetroVerbQRTest and RetroVerbQRCapture. One
    build fix was needed: the editor-sequence tests use
    runDispatchLoopUntil(), so JUCE_MODAL_LOOPS_PERMITTED=1 was
    added to the TEST target only in CMakeLists.txt (as in
    ReviVerb 140; the shipped plugin target is unchanged).
    Test suite: ALL 41 checks PASSED (33 existing, thresholds
    unchanged, measured values identical to the previous runs -
    Room tails 1.33 s / 2.23 s, Room Size 1.83 s / 3.08 s,
    Freeze hold 0.00012 -> 0.00008, released 0.000000, sine
    440.0 Hz in both windows, bypass peak 1.000 / tail 0.03 s -
    plus 8 new editor-sequence checks mirroring ReviVerb 140:
    editor creates headlessly; preset menu opens (1st time);
    selecting Natural Vocal applies it (Decay 1.40); menu opens
    again after selecting; re-selecting the shown preset after
    editing Decay to 0.9 restores 1.40; closing the menu without
    selecting changes nothing; A/B buttons found; A/B edits
    survive switching away and back (A 1.70 / B 2.90)).
    ui-capture.png re-rendered (1360x760, 2x) and checked by
    eye: title "ReviVerb QR", A / ">" / B buttons top right,
    Program combo + Preset menu button showing "Init" with its
    drop arrow, no User button (slack before FREEZE), FREEZE/ON
    toggles, all 11 knobs with labels and value boxes, v1.1.0
    bottom right - no overflow, overlap or clipped labels. (The
    first capture write landed on top of the larger old PNG
    without truncating it, so it still displayed the old UI; the
    file was deleted and re-rendered, hash-verified identical to
    a fresh render.)
  - Upload set for the v1.1.0 GitHub step (14 files; Tools/ and
    ui-capture.png are local-only and NOT uploaded): LICENSE,
    README.md, SPEC.md, PROGRESS.md, CMakeLists.txt, .gitignore,
    Source/QrReverb.h, Source/PluginProcessor.h,
    Source/PluginProcessor.cpp, Source/PluginEditor.h,
    Source/PluginEditor.cpp, Source/ParameterSnapshot.h,
    Test/TestMain.cpp, .github/workflows/build-mac.yml.
- 2026-12-26: v1.1.0 GitHub upload / Mac build completed.
  - Repository renamed retro-verb-qr-plugin -> reviverb-qr-plugin
    (old URL redirects). 12 files uploaded via the signed-in
    browser (11 changed + Source/ParameterSnapshot.h, which was
    new in v1.1.0 and not yet in the repo - its omission failed
    Run #9 at CMake configure; adding it fixed the build).
  - Actions Run #10: SUCCESS (macos-15-intel, 9m 19s):
    https://github.com/keiso2026/reviverb-qr-plugin/actions/runs/51880897887
  - Artifact ReviVerbQR-macOS, 12.6 MB; downloaded and verified
    locally: contains ReviVerb QR.vst3 and ReviVerb QR.component.
  - vtool minos (values actually printed): VST3 / AU / Standalone
    all Intel 10.13 / Apple Silicon 11.0 - verified.
  - DAW check of v1.1.0 by user: not yet.
  - This entry was appended locally after the build; the GitHub
    copy of PROGRESS.md catches up at the next upload.
- 2026-12-27: v1.2.0 GUI redesign (user approved mockup A2 today:
  amber accent, signal-flow knob order). SOURCE ONLY - GitHub
  upload / Mac build pending a separate instruction. The local
  v1.1.0 build-result entry above still catches up on GitHub at
  the next upload, together with this entry.
  - Editor ported from ReviVerb 224 v1.3.0 (itself from 480):
    720x420 dark panel, corner screws, amber (#FFB84D) LCD-style
    PROGRAM / PRESET fields (plain button + own PopupMenu; preset
    re-selection and the integrated user-preset menu with
    save/delete submenu unchanged from v1.1.0, same menu ids),
    A / > / B (copy ">" 28 px), red LED ON, uppercase labels,
    same fonts as 480/224, version label bottom-right.
  - FREEZE is now an amber-lamp button in the header row left of
    A/>/B (lit when on, dim when off); PROGRAM (200 px) and
    PRESET (180 px) LCD fields are narrower than 224's to fit it,
    long preset names shrink to fit.
  - Knob order (signal flow): top PRE-DELAY / DECAY / ROOM SIZE /
    DENSITY / WIDTH (large, LCD value boxes), bottom BASS DECAY /
    DAMPING / LOW CUT / HIGH CUT / MIX / OUTPUT (MIX/OUTPUT
    bottom-right). Value formats unchanged (Room Size "1000 m3").
  - Version bumped 1.1.0 -> 1.2.0 (CMake project, test and capture
    targets). DSP, parameter IDs, state format, plugin/manufacturer
    codes, bundle ID unchanged; existing DAW projects and user
    presets load unchanged.
  - Local Linux verification: build succeeded (VST3/Standalone/
    test/capture, existing build dir, shared JUCE, -j2). Tests:
    all 48 checks passed (41 existing with unchanged thresholds
    and identical measured values - tails 1.33/2.23 s, Room Size
    1.83/3.08 s, Freeze hold 0.00012->0.00008, released 0.000000,
    440.0 Hz both windows, bypass 1.000/0.03 s - plus 7 new
    editor-sequence checks: program menu opens / selecting a
    program applies it / opens again / dismiss changes nothing,
    FREEZE button found / click switches Freeze on / click
    switches it off). Preset-menu and A/B editor sequences still
    pass as before.
  - UI capture re-rendered (old file deleted first; new hash,
    1440x840) and eyeballed against mockup A2: title REVIVERB QR,
    PROGRAM ROOM / PRESET INIT amber LCDs, FREEZE lamp button
    left of A/>/B, red ON LED, knob order as approved, MIX/OUTPUT
    bottom-right, v1.2.0 bottom-right, no overflow/overlap/
    clipped labels (FREEZE caption initially touched the button
    edge; font/tracking reduced and re-captured).
