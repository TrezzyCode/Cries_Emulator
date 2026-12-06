# React desktop UI: decision and evidence

## Accepted direction

On 2026-12-06 the user selected the React route and accepted the functional startup/instance-manager layout. After requesting stronger visual quality, they explicitly approved **Liquid Obsidian V5**, built around their `cries-liquid-glass` skill, and the supplementary rename/clone/delete/empty/error states. The existing C wordmark remains the brand asset; generated lettering only illustrates a light sweep. V5 covers these shown surfaces, not unrelated new screens.

![Approved V5 preview](../assets/previews/react-liquid-obsidian-v5/01-startup-instances.png)

## ElectricLogo loading update

The user approved the stronger ElectricLogo preview and explicitly authorized animation **only for the loading logo** despite Windows' reduced-motion preference. Windows settings remain unchanged. Cries' own ReduceMotion setting still selects the static native fallback.

The supplied [React Bits Electric Logo](https://www.reactbits.dev/animations/electric-logo) component runs in a temporary local WebView2 surface inside the existing main window. Its OGL dependency is retained; the shader is adapted for transparent empty pixels and approved short angular discharges. Rendering is capped at 30 FPS, DPR 1.5 and 600,000 pixels. The electric chunk loads only on the startup route. Hidden animation pauses; the native engine-completion flag disposes the web surface instead of retaining an animated browser during gameplay. A native fallback remains available if startup or WebGL fails. React Bits' MIT + Commons Clause and OGL's Unlicense notices are included with the package.

The user subsequently approved the actual small-amplitude **Thunder V2** animation. The contour remains steady, with short branches and irregular localized double flashes. Broad ambient bloom and empty-pixel alpha noise are removed; sampled GPU canvas borders are fully transparent with valid premultiplied color. The static wordmark is **not mounted underneath the live electric canvas**; it appears only for reduced motion or rendering failure.

![Approved Thunder V2 motion preview](../assets/previews/electric-logo-thunder-v2/01-motion.gif)

An early native curtain is installed before the window is shown, hiding the legacy visual subtree until replacement chrome and loading content are ready. Original parent/child Loaded callbacks retain their established order; replacement waits until idle behind the curtain. Readiness arriving before curtain creation is retained, and already-completed boot may hand off to the prepared custom home. This prevents the old interface briefly appearing without replacing controls during their initialization.

The main window and instance manager use an opaque native viewport with four small passive, supersampled corner surfaces. The game window itself is not made layered/transparent. Corner assets rebuild on geometry/DPI changes, have no idle redraw timer, do not accept input and disappear in fullscreen/maximized mode. This targets Windows 10's binary-region corner aliasing without copying game frames.

Owned checks passed: eleven actual WebGL startup/readiness/transparency/motion/disposal checks, twelve first-frame/Loaded-order/handoff checks and 39 corner raster/native lifecycle checks. The event-order regression check independently rejects premature synchronous shell initialization. Native first-frame telemetry confirmed legacy content was covered. The animation fixture measured 30 frames in one second and no remaining startup browser processes after disposal. The development installation was upgraded through a 30-target verified transaction. Ordinary startup reported `electric:true`, `diagnostics:false`, reached the existing home and left zero loading-profile browser processes. The original manager entry opened the current real instance list. Composed desktop captures were inspected for both windows; current FOV/keymap/catalog hashes matched their previous values. These checks do not establish performance on every GPU or multi-monitor setup.

## Architecture

- A lightweight native startup/frame owns window drag, native controls and the game viewport. React is for home, management and settings surfaces, using one shared WebView2 environment and a typed native command bridge.
- Vite produces local static assets; no production development server, npm or Node dependency is needed at normal emulator startup. Map bundled assets to a fixed local HTTPS virtual host.
- Keep the existing native OpenGL viewport in the same main window. Do not copy game frames into a web canvas. Validate native/WebView2 airspace, sizing, DPI, fullscreen and F1 focus before switching the installed main shell.
- Replace old visual trees completely while retaining understood native backend commands. Do not show legacy settings or the original manager as an embedded fallback.
- The normal default is N-64 (32 bit apps). Protect the current default instance and do not silently create/delete instances or modify the user's keymap, resolution, game data or viewmodel settings.
- Instance operations need explicit typed payloads and native validation. Web content gets no arbitrary shell/filesystem access. Navigation and messages must be origin-bound.

## Actual isolated experiment

`src/Cries.WebViewProbe` and `scripts/Test-CriesWebView.ps1` reproduce the owned .NET 4.8 x64 WPF/WebView2 probe. It ran against Evergreen 158.0.4370.61 with pinned React 19.3.1, Vite 8.4.1 and Microsoft.Web.WebView2 SDK 1.0.4370.26. The production JavaScript bundle was 220.39 kB, gzip 69.14 kB, plus 0.25 kB CSS. No component library is required by the probe.

Three isolated runs reached React in approximately 0.62–0.97 seconds. In the final run the host initialized WebView2 at 505 ms, React signalled ready at 625 ms and acknowledged a native value rendered in the DOM at 628 ms. CSS grid, custom properties, backdrop-filter and OKLCH were supported. Only local virtual-host assets were reported.

The final browser group contained five processes: approximately 128 MiB private memory immediately after ready, 154 MiB after settling, and 141 MiB after suspension. Host working set was separately 73 MiB. The settled one-second CPU observations recorded zero additional browser-group CPU time; this is a short, coarse observation, not a zero-cost guarantee. After disposing the control, the previously observed owned browser processes had exited within 1.2 seconds. Suspension retained memory and is not equivalent to disposal.

These are offscreen fixture observations on this machine with already available OS binaries. They do not establish final visible UI startup cost, game FPS impact, low-end hardware performance or native input correctness. The original CEF binding reports version 63, but the actual loaded CEF engine version was not established; modern compatibility should not be inferred from that assembly alone.

## Approved visual and motion direction

- Near-black graphite planes, restrained cold-white/ice-blue material edges, silver primary actions and clear text hierarchy. Preserve the accepted functional layout.
- A five-second ice-silver sweep inside the existing C wordmark. Use pre-rendered/static background artwork for depth; do not animate a full-window shader scene.
- Local hover feedback around 160 ms and short panel entrances around 180 ms. Prefer transform/opacity transitions; avoid React rerendering every animation frame.
- Pause hidden animation/timers; suspend or dispose the web surface during gameplay according to measured integration behaviour. Keep necessary gameplay chrome native. Respect reduced motion and an opaque material fallback.
- Bound blur to small menus/dialogs and no more than two overlapping backdrop layers. Loading reflects real engine state; an indeterminate bar must not fabricate progress or FPS.

Selected external references are **inspiration only**, not imported paid/library components: [React Bits Shiny Text](https://reactbits.dev/text-animations/shiny-text), [Bencho interactions](https://bencho.dev/), [BoardUI components and foundations](https://www.boardui.com/getting-started), [GSAP media-condition/reduced-motion handling](https://gsap.com/docs/v3/GSAP/gsap.matchMedia()/). The user's own `cries-liquid-glass` rounded-lens/SVG displacement recipe is adapted in `src/Cries.WebUI/src/glass/LensFilter.jsx` and `GlassButton.jsx`: local decorative layer only, stable native buttons/text and bounded pointer-driven effects. Glass is concentrated in controls and menus, consistent with [Apple's material guidance](https://developer.apple.com/design/human-interface-guidelines/materials). Review actual licenses before copying additional external component code.

Authoritative implementation references: [Vite production builds](https://vite.dev/guide/build.html), [WebView2 WPF and airspace](https://learn.microsoft.com/en-us/microsoft-edge/webview2/platforms/wpf), [WebView2 performance](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/performance), [local content](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/working-with-local-content).

## Delivery gates

Visual state: **APPROVED / IMPLEMENTED** for the V5 surfaces. Deployment: applied on the development installation. `Cries.Instances.exe`, `Cries.exe --instances` and the replaced original manager entry open the real React/WebView2 manager. The game home/settings remain native WPF; the game viewport was not migrated into a browser canvas.

The production frontend builds to 241.87 kB JavaScript (76.25 kB gzip), 14.10 kB CSS (3.98 kB gzip) plus local artwork. The actual WebView2 host rendered the real two-instance list and the create/menu/rename/empty-search states in an owned **read-only** run. Ordinary installed startup reached the existing native home; original manager entry launched the new host and correctly showed the default instance running. Native accessibility readback confirmed a temporary custom memory input of 6144 MB; the form was cancelled rather than creating an instance.

Thirty-eight owned backend guard checks passed; an owned native WPF fixture also verified loading/failure rendering and removal of the startup cover when the native completion flag changes. The 25-target installer preflight passed under actual Windows PowerShell 5.1, and the installed launcher check passed after the atomic update. Current user profile/keymap/catalog hashes stayed unchanged.

Remaining acceptance: actual fresh-instance creation/clone/delete, secondary-instance gameplay, multi-monitor DPI/resize/physical dragging and all possible native error dialogs. Existing-instance deletion is conservatively protected; only tracked Cries-created stopped instances without known dependents can be deleted after exact name confirmation. Persistent viewmodel remains scoped to Android_1. No game data was rewritten for visual or FPS effects, and no FPS gain is inferred from the React migration.
