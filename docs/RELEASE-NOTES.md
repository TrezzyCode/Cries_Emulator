# Release notes

## Visual crosshair calibration and visible brand assets — 2026-12-06

- Adds the approved calibration mode to local stable package `viewmodel-runtime-v1-stable-03`: actual fitted game-center guides, draggable crosshair handle, editable offsets, recenter, cancel and done. The large settings panel is temporarily hidden. Done retains the draft; the parent Save persists. Cancellation restores entry draft offsets, and teardown releases the temporary input surface.
- Keeps existing crosshair geometry, color, opacity, shortcut, viewmodel preferences, mature keymap and native renderer/controller/player bytes. All 446 isolated UI/input/raster/launcher checks pass, including 20 new calibration checks (including external-window-close recovery). Normal launcher validation and cold startup passed; actual in-game calibration and physical mixed-DPI acceptance are pending.
- Replaces 26 standalone vendor brand images/ICO files across client assets, three legacy theme folders and native helper directories with exports of the existing approved Cries C mark/wordmark. Keeps original PNG dimensions and transparent margins; ICO includes 16–256 px frames. Public desktop and Start Menu vendor entries now use the canonical Cries launcher. Apps & Features uses the Cries name/icon; APK/XAPK file classes already reference the replaced ProductLogo.ico.
- Uses guarded per-file hashes, snapshots and rollback for asset/shortcut/registry installation. Does not patch executable resources, engine binaries, game assets or licensing records. Existing native/React loading and instance-management branding remains in place; dormant embedded vendor resources are not an assertion of full binary rebranding. Newly compiled verification EXEs are removed after use.

## Integrated local stable runtime and test-binary cleanup — 2026-12-06

- Consolidates the accepted RC29 component bytes into `viewmodel-runtime-v1-stable-01`, retaining ElectricLogo V6 / React instance manager V5 and native UI baseline `0.4.3-host-subsystems-v1-01`. The normal `Cries.exe` entry starts the existing N64 (32 bit apps) instance with persistent viewmodel, hand and crosshair features; no development executable or PowerShell preview is required.
- Desktop and Start Menu entries point to the canonical project launcher. Instance management retains its formal entry and app payload. Only release metadata/package selection changed; installed native/desktop component bytes, current preferences, mature keymap and reviewed catalog were preserved.
- Removed **1,654** inactive generated test/probe/benchmark/preview/candidate-package EXEs across the project and development workspace (**320.24 MiB**). Per-file containment, no-reparse and hash checks preceded deletion; all planned targets are absent and no deletion failed. Original vendor/reference files, actual runtime/app files, compiler/dependency directories and recovery backups remain. Source, reports and research data were not deleted.
- Post-cleanup normal launcher check and actual cold startup passed. The running controller originates from the stable package and reports a valid profile/native connection. No test compilation was rerun after cleanup to recreate the removed artifacts. This is local installation consolidation, not a new full binary redistribution or a new all-map/FPS acceptance claim.

## Crosshair shared pixel center and outline composition RC29 — 2026-12-06

- Reproduced the user's length 4 / thickness 1 / gap 0 / outline screenshot with a failing RGBA mirror test. Four independently rounded arm origins shifted odd-width axes, and each arm's immediately drawn outline could overwrite previous arm colors at the intersection.
- Quantizes one center band, mirrors equal arm lengths/gaps from its edges, fills the zero-gap center, and draws all outlines before all colors. The optional crosshair center mark shares the same pixel grid/parity and solid footprint. Standalone dot/large-curve rendering and saved numeric values remain unchanged.
- Added 182 actual pixel checks over 100/125/150/175/200% raster scales, odd/even widths, gaps, outline states and center-dot states. The screenshot case retains exactly four four-pixel arms plus its center in full selected color. All 426 current owned UI/input/color/symmetry/launcher checks passed.
- Desktop-only `viewmodel-runtime-v1-rc29-crosshair-symmetry-01` installed after normal shutdown, with backups and launcher validation. CURRENT crosshair and viewmodel preferences, keymap, catalog and native renderer/controller/player preserved.
- User confirmed: “十字已对称，颜色和操作正常”. The preceding RC28 picker/brightness fix was also confirmed: “选色正常，细准星亮度也正常，操作正常”. These are tested-session acceptances, not universal display/map coverage or an FPS gain claim.

## Crosshair HSV picker and thin-pixel color RC28 — 2026-12-06

- User confirmed RC27 live adjustment, shortcuts and F1 worked, then reported missing pointer color selection and dim thin geometry. Implements the explicitly approved child picker: saturation/value field, hue strip, marker, synchronized hex/preset colors, immediate preview, child close/Escape and parent save/cancel ownership. Mouse capture is released on disposal; keyboard arrows adjust the field. No screen eyedropper or game-frame capture.
- Reproduced a failing exact-RGB case in the old renderer: half-pixel thin rectangles and tiny antialiased ellipses over black outlines contained no solid selected-color pixel at full opacity. Aligns rectangles to actual device pixels and uses solid footprints for 1–2 physical-pixel dots; larger dots/rings retain smooth curves. Preserves the chosen opacity rather than increasing global brightness.
- Final owned fixtures pass 244 checks, including 43 crosshair and 40 HSV/raster-DPI cases. Tests compare exact selected RGB at 100/125/150/200% raster scales, conversion roundtrips, pointer bounds, keyboard containment, hex synchronization without recursive updates, cancel recovery and disposal. Hardware mixed-DPI and game color acceptance remain separate.
- Desktop-only `viewmodel-runtime-v1-rc28-crosshair-color-01` deployed after normal agent shutdown and launcher validation, with backups. CURRENT crosshair preferences, viewmodel/hand binding, mature keymap, catalog and native renderer/controller/player preserved. User confirmed pointer selection, thin-color brightness and controls; the subsequent crosshair-symmetry report is addressed in RC29 above.

## Built-in live crosshair RC27 — 2026-12-06

- Implements the V1 crosshair mockup after the user's instruction to continue: fullscreen entry, Cross/Dot/Ring/T shapes, color swatches and hex color, length/thickness/gap/opacity, center dot/size, outline, X/Y offsets and center reset. Valid edits preview immediately; save persists atomically, cancel/Escape/external close restores the saved configuration.
- Uses a small 128-DIP passive vector window within the fitted game viewport, with no activation or mouse hit testing. No frame readback, extra game rendering, per-frame drawing hook, game asset changes or native particle filter. Redraws on parameter changes; window/visibility observation runs only while active. Default remains disabled and unbound, with no profile created merely by startup.
- Adds a scoped, no-repeat display shortcut using the verified native-focus recorder. Both shortcut editors and registration paths reject conflicts between crosshair and hand switching in addition to existing game keys and reserved F1/F11. Editing suppresses automatic focus restoration until the popup closes.
- Full source suite passed. Final owned fixtures pass 31 cold-input, 60 settings, 19 native-log, 27 viewmodel/recorder, 39 crosshair and 24 launcher checks (200 total). Crosshair cases include actual raster geometry, passive extended styles, viewport bounds, save conflicts, preview rollback and handled key recording. These are not gameplay acceptance or an FPS measurement.
- Deployed as `viewmodel-runtime-v1-rc27-crosshair-01` with normal launcher validation and backups. Native renderer/controller/player, CURRENT user viewmodel/hand binding, keymap and 23-entry catalog unchanged. The first native stop timed out but all processes then exited normally; installation began only after confirming exit. No forced termination.
- User confirmed the preceding hand-recorder fix, then confirmed RC27 crosshair real-time adjustment, shortcuts and F1. The color-selection and thin-color issues reported afterward are addressed in RC28 above; this acceptance covers the tested session, not every map or display configuration.

## Hand shortcut recorder focus hotfix — 2026-12-06

- Fixes the recorder displaying WPF logical focus while the actual Win32 keyboard focus remains in the engine's hosted child window. Recording now explicitly focuses the foreground desktop thread's own HwndSource and verifies native/keyboard focus before listening; failure is visible rather than silently accepting a dead recorder. No background activation, key injection or mapper reload.
- Receives routed key events even when an ancestor already marked them handled. Adds regression cases for focus refusal, modifier-only input, reserved F1, handled keys, saved binding reload, Escape and Delete. Input/settings fixtures pass 31 + 60 + 19 + 27 + 24 checks.
- Deployed as `viewmodel-runtime-v1-rc26-recorder-focus-01` after normal agent shutdown, with backup and normal-launch validation. Native renderer/controller/player, current profile, mature keymap and 23 reviewed materials were preserved. Actual recorder/hand shortcut/F1 follow-up remains to be confirmed by the user.

## Live viewmodel and hand switching RC26 candidate — 2026-12-06

- Implements the approved V2 fullscreen viewmodel popover: coalesced temporary X/Y/Z/FOV changes over a separate identity-bound shared-memory channel, with save, cancel, Escape, external-close and expiry recovery. Preview edits do not write the saved profile or render a second game view.
- Adds first-person horizontal reflection for reviewed weapon/hand/decal draws. The existing 20-byte native settings ABI uses enabled flags 0/1/3; mirror draws transact and verify both VP and front-face state. Ordinary right-hand draws add no front-face queries. World, player and HUD admission remains unchanged; mirrored model lettering also reverses.
- Adds toolbar hand switching and an initially unbound, user-recorded foreground-only shortcut. F1/F11, reserved combinations and existing game-key conflicts are refused. Editing, deactivation and settings suspend registration; no mapper refresh or simulated F1 implements hand switching.
- Preserves the current 23-entry reviewed catalog, user viewmodel values, mature keymap and host sensor policy. Decorative texture filtering is omitted from this candidate.
- Full source suite passed; final UI/input checks include 31 cold-start, 60 settings, 19 native-log, 19 live-panel/shortcut and 24 launcher cases. Temporary-channel checks passed 17 cases; native mirror transaction passed 18 and real OpenGL application checks passed 45. Final proxy preserves 368 exports/ordinals and baseline GPU pixels. Installation preflight passed without changing the installed runtime.
- This is a prepared update candidate, not installed-game acceptance. Rifle, pistol, sniper, knife, decals, animation transitions and shortcut/F1 coexistence still require the user's real session check.

## Native input evidence / startup handoff RC18-05 — 2026-12-06

- Fixes a late native game-center notification replacing SO2's input configuration while the client's selected configuration still looked healthy. Bounded startup/focus recovery reads only current-process/current-instance log evidence and repairs each distinct native-home conflict once. Active shooting, editor leases and unknown/unrelated app states still block automatic reload.
- Fixes restart reusing a controller that had not finished exiting. The launcher verifies controller/package identity, native process lifetime and the actual renderer-owned window, waits for shutdown handoff, and never launches a standalone client merely because a controller process exists. Paused renderers remain reusable when their process identity is consistent.
- Desktop and launcher hotfix deployed without changing the native DLL/controller/player. 31 cold-input, 60 settings, 12 native-log and 24 session/window checks passed, plus the existing source suite.
- User's corrected follow-up confirms F1 and gun viewmodel both work. The current native process has matching apply/restore counts. This is the tested session, not universal weapon/map or long-duration acceptance.
- Rendering capture and trim preview are both off. The earlier temporary experiment recorded six selected draw-count-zero dispatches, then revoked on `glInvalidateFramebuffer`. No FPS gain has been measured; stable selective filtering still needs finer resource tracking.

## Material discovery RC17 / temporary draw preview RC18 — 2026-12-06

- Live read-only capture identified ten training-scene textures; seven shared a generic particle source pair, including visibly different flame/cloud/light-point textures. Raw texture captures remain private.
- Optional short-lived single-glow draw-count-zero preview, qualified by source/content fingerprints, current resource token, strict raw state checks and controller/preview expiry. All uncertain/updated resources retain original dispatch.
- Coarse global resource invalidation deliberately revokes on unrelated updates; persistent all-map particle optimization is not implemented. Normal builds omit this optional interception path.
- 20 bounded-readback, 11 managed protocol/lease, 17 readback GPU, 93 selection/revocation and 3,540 draw-preview GPU checks passed, alongside existing source and default OpenGL/GPU transparency checks. Game preview acceptance and FPS benefit remain separate.
- Existing F1 fix, FOV preferences, keymap, 22 reviewed sources and scoped host polling guard retained. No new UI, game-asset edits, resolution changes or community binary installation.

## Input recovery RC16 — 2026-12-06

- Fixes an automatic recovery path that repeatedly reloaded the selected game's keymap, resetting native shooting/cursor state.
- Recovery now checks the loaded client package and selected configuration. Healthy mappings remain intact; an active shooting session blocks automatic mapping and focus refreshes.
- Preserves cold-launch client-action initialization, missing/late-home configuration recovery, explicit saved-keymap reload and editor/background/tab boundaries.
- 22 owned input lifecycle checks and 60 settings/viewmodel checks pass, alongside the existing source suite. These fixtures model native refresh resetting shooting state; they do not establish prolonged gameplay acceptance.
- Deployed as a desktop-component-only update with backup, paired runtime metadata and unchanged native/controller hashes. Existing FOV parameters, keymap, catalog and host polling optimization retained. Ordinary startup verified; the user reports F1 works and the spontaneous exit has not recurred in this follow-up test. Longer sessions and other triggers remain unverified.

## Host subsystem polling V1 / runtime RC15 — 2026-12-06

- Independently authored single-method player guard stops the unused host accelerometer polling worker for the reviewed SO2 profile.
- Original worker and all input/display/camera/boot bodies retained; other instances and unsupported keymaps fall back to original behavior on startup.
- Exact player hashes remain enforced by both controller and native renderer. Composite installer backs up the player together with the runtime.
- Seven owned execution cases, nine policy cases, existing source checks and OpenGL forwarding checks passed. Installed startup confirmed the real disabled-worker log marker, healthy component connection and preserved settings.
- No resolution changes, community binaries, registry imports, global Windows tuning, game-asset changes or measured FPS claim.

## ElectricLogo loading / window edges V6 — 2026-12-06

- Approved stronger ice-white electric arcs around the existing C wordmark, using the supplied React Bits component rather than a simulated still image.
- Startup-only local WebView2/OGL surface, 30 FPS cap, hidden pause, completion disposal and native fallback. Only the loading logo overrides the OS reduced-motion preference by explicit user request; Cries ReduceMotion still disables it.
- Smooth native corners on the simulator and instance manager using small passive alpha edge surfaces; opaque game viewport, no continuous corner redraw.
- Approved small-amplitude Thunder V2: short angular discharges and irregular localized double flashes, with fully transparent empty canvas pixels.
- Live electric rendering no longer has a static wordmark underneath. Static fallback remains available for reduced motion or WebGL failure.
- Native curtain is installed before the window is shown; replacement waits for the original Loaded callbacks and handles readiness arriving before curtain creation.
- Eleven owned WebGL startup/transparency/lifecycle, twelve first-frame/Loaded-order/handoff and 39 corner raster/lifecycle checks passed. Existing FOV parameters, keymap and reviewed catalog are preserved.
- Installed and checked through ordinary startup and the original manager entry. Real loading-mode readiness confirmed electric rendering; the loading browser exited after reaching home.

This source update does not add a public full emulator installer or claim an in-game FPS increase.

## React Liquid Obsidian V5 / renderer RC12 — 2026-12-06

- User approved V5 and the supplementary rename/clone/delete/empty/error states.
- Native lightweight loading surface replaces the old boot background; follows the existing guest-completion flag and preserves the native content behind it.
- React/Vite instance manager replaces the original manager entry with a complete new UI, not an embedded legacy page. Local WebView2 assets, typed origin-bound messages, no runtime Node server.
- Existing C wordmark, local refractive button rims, pointer highlights, stable text/hit areas, reduced motion/transparency and hidden animation pause.
- Real registry/process instance list, resource form, native service action adapter, clone/rename/shortcuts and conservative default/existing-instance deletion protection. Actual new-instance creation/clone/delete acceptance is deferred.
- Normal launcher prefers the protected Android_1 default even after compatible instances are added; explicit instance shortcuts remain supported. Persistent viewmodel remains verified only for Android_1.
- Diagnostic category deduplication now precedes redundant camera math. Full owned record stream matches the previous implementation; no game FPS increase claimed.
- Installed on the development machine through a hash-checked rollback-capable transaction; ordinary startup, original manager entry, live instance state and temporary custom-memory input checked. Existing keymap, profile and 22-entry catalog preserved.

This is a source/development update. The public v0.3.0 component release below remains for its original UI30 baseline; there is no public V5 clean installer yet.

## v0.3.0-rc11-c1 — 2026-12-06

- Dark unified desktop/settings and normal Cries.exe startup with persistent viewmodel support.
- FOV35–120°, independent X/Y/Z controls and preserved user settings/keymap.
- Reviewed alpha-cutout depth-prepass support fixes detached pistol stickers.
- Additional opaque PBR material fixes the tested sniper's four stickers; applied live and user confirmed.
- Last committed control snapshot survives an in-progress controller update without extending its lease or ignoring committed stop/disable.
- Current extra source catalog:22. Original shaders, alpha/depth behavior and scoped uniform restoration retained.
- Source publication excludes personal emulator instances and original vendor/game binaries.

This is a development component release for an existing matching installation. Universal weapon/map/action coverage and clean new-machine installation are not established.
