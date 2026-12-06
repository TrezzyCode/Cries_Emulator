# Development

## Layout

- `src/Cries.MacDesktop`: WPF desktop, unified settings and native input bridge.
- `src/Cries.WebUI`: approved V5 React/Vite instance-management UI, local assets and bounded glass controls adapted from the user's cries-liquid-glass recipe.
- `src/Cries.WebHost`: native WebView2 frame, origin-bound command bridge and instance-service adapter. The original manager UI assembly is not loaded.
- `src/Cries.WebViewProbe`: separate owned feasibility fixture, never the product screen.
- `src/Cries.GLProxy`, `Cries.GLProducer`, `Cries.Viewmodel.Native`: typed OpenGL forwarding, observed camera/depth history, scoped apply/restore and native tests.
- `src/Cries.FovTraining`: persistent ordinary-user controller, live catalog and bounded diagnostics; historical preview tools remain separate.
- `src/Cries.Patcher`: guarded original-client patch tooling.
- `profiles/so2`: supplied default keymap candidate; existing user's edited keymap takes precedence.
- `profiles/viewmodel/reviewed-source-variants.json`: current22 exact source pairs, without personal viewmodel preferences.
- `catalog/reviews`: sanitized source-pair review summaries; no raw capture/memory/account data.

## Build prerequisites

Windows x64, Windows .NET Framework4 WPF compiler, Python3, and Zig0.15.2 are used by the current scripts. Matching BlueStacks4.220.0.4001 bgp64 and Cries UI30 are required for the current update installer. Original dependencies and extracted files are deliberately not in Git. `tools.lock.json` pins downloaded tools; some historical diagnostic scripts still reference development-machine paths and need local configuration.

The canonical development installation is `D:\Cries.prj`; it contains local `base`, `.tools`, `runtime`, `build`, `inspect`, `backups` and `qa` directories that remain ignored. Never reset or upload the user's Android disks. Source alone is not a complete standalone emulator engine.

Build a new version with a fresh build ID and include the **current** canonical reviewed catalog. `Build-CriesViewmodelRuntime.ps1` accepts `-InstallBuild` and `-ReviewedSourceCatalog`; do not republish an older21-entry RC11 policy over C1. Use `Install-CriesCatalogEvidence.ps1` to materialize sanitized review summaries before first startup in a prepared installation.

Runtime starts from ordinary `Cries.exe`, which creates the controller and passes its channel to the original client. Installation alone uses Windows elevation. Do not launch the runtime as administrator. The local automation sandbox can prevent BlueStacks HttpListener initialization; this is separate from a normal Windows desktop launch.

## Verification

Native tests exercise camera identity, exact reset proof, per-source capabilities, expiry/stop behavior and original-state restoration. Owned GPU fixtures are test-only and must never be deployed. For isolated checks run `scripts/Test-CriesSource.ps1`; this does not require an Android instance. Actual GPU/emulator tests require the prepared development installation and remain distinct from source checks.

`Test-CriesSource.ps1` also checks the old/candidate diagnostic stream and 38 protected-instance rules. `Test-CriesWebView.ps1 -Run` reproduces the isolated compatibility experiment. Build the new manager with `Build-CriesReactShell.ps1 -OutputDirectory <fresh folder>`; Node/npm are developer dependencies only. The native host targets .NET 4.8 and the installed Evergreen WebView2 runtime.

`Test-CriesInputRecovery.ps1` runs isolated cold-input and settings fixtures in separate directories. Native `RefreshKeyMap` is destructive to shooting state: recovery must check the loaded client package and selected configuration rather than refresh healthy mappings on every timer tick. An active shooting session also blocks automatic focus refresh. Keep initial client-action loading, explicit user keymap saves and editor/background/tab boundaries. These checks are included in the source CI and do not replace actual F1/gameplay acceptance.

The installed development UI baseline is `0.4.3-host-subsystems-v1-01`, paired with `viewmodel-runtime-v1-rc16-input-mode-02`. RC16 changes only the owned desktop component and paired runtime metadata; controller, proxy, player, renderer and ordinary launcher remain byte-identical to RC15. Use `-Baseline` explicitly when building a future persistent renderer for this UI. The current 22-entry catalog and user preferences must remain intact. Main home/settings are still native; the first React migration covers the approved instance-management surfaces.

The current runtime contains the independently authored host polling guard. When rebuilding, supply its verified local package through `Build-CriesViewmodelRuntime.ps1 -PlayerPackage`; omitting this option selects the stock player and would drop that optimization. Both controller and proxy must retain the same exact player identity.

`Build-CriesReactDeployment.ps1` builds a **local private installation bundle** from the matching native baseline, renderer and React package. `Install-CriesReactDesktop.ps1 -PreflightOnly` performs read-only checks; its normal entry elevates only file installation, preserves the current keymap/profile/catalog and then launches Cries at ordinary privilege. It refuses active emulator/manager processes instead of forcing termination. Composite update backups also own the UI/runtime records; do not use the historical UI-only restore helper on a composite update.

The local bundle includes patched vendor-dependent client files and is deliberately excluded from public Git and Releases. The current public component-release builder still targets the previous UI30 release. Do not publish the private V5 bundle through that older pipeline.

The user confirmed the tested pistol and same unscoped sniper's four stickers. All-weapon/skin/map/action coverage and a clean new-machine install remain unverified.
