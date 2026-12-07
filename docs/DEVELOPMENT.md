# Development

## Live same-cohort foreground diagnostics — 2026-12-08

The optional `-ForegroundBatchTrace` runtime build adds a **default-zero, 12.5-second read-only lease**. It copies existing qualified core `glDrawArrays` / `glDrawElements` metadata after the original dispatch. It makes no new GL getter, buffer/texture/pixel readback, binding/uniform change or draw suppression. The default path only checks its mapped control state; this diagnostic is not a model replacement or action detector.

`foreground_batch.c` groups records by logical context generation, share group, scene sequence and depth-reset sequence. The first in-progress key is omitted. Candidate records require matching executable generations, the existing required camera/state flags, reviewed weapon/arms roles, default framebuffer and triangle-list counts. Cohorts close on a key change, non-candidate, capacity limit or sequence regression. They contain at most 64 records and start at most once per 50 ms, with a hard 256-cohort ceiling. This is an observed **qualified subset**, not all submitted geometry or a proven presentation frame. Counts/source hashes do not uniquely identify meshes or textures.

The separate `-foreground` channel uses a 256-byte header plus at most 64×192 bytes. One committed slot requires a controller ACK before reuse; a slow reader drops a whole later cohort rather than overwriting an unread packet or waiting on the renderer. Owner/native PID, request nonce, deadline, commit, ordinal, count, reserved fields, matrix finiteness and record ordering are validated. Unknown/expired/malformed capture input revokes only this diagnostic. The controller rejects concurrent texture/mesh/trim/census capture and ignores request files predating its startup; the existing action-trace startup timestamp was also corrected to avoid stale rearming.

Request `inspect/viewmodel-runtime/capture-foreground-batches.request` only after user readiness. Startup never honors an old request. Private artifacts are `foreground-batches-*/cohort-*` and `foreground-batch-last.json`; the latter includes the request/native identity. No new product UI, game-action command or public resource pack is added.

Validation passed **39 owned collector checks, 56 managed/protocol/MMF checks**, the complete default source suite, the original 368 exports/ordinals and byte-exact default GPU output. Tests include first-key omission, rate limiting, context/epoch separation, cancellation, no dormant writes, backpressure/ACK, wrong owner, malformed packet rejection and expiry. These checks are distinct from game acceptance.

The candidate was then installed as `viewmodel-runtime-v1-foreground-batch-01` using guarded backup/recovery, retaining the current launcher, player, catalog and personal settings. Actual controller/native identities and installed file hashes were verified; the user confirmed F1, FOV and stickers normal before and after the trial. A stationary-rifle capture saved **59 cohorts / 295 records** with 100% sampled foreground and unchanged protected profiles. All 59 cohorts had the same five-record order: three reviewed weapon-role draws (1,161 / 2,817 / 30,150 indices), followed by two arm-role draws (23,946 / 5,250). All five shared one candidate VP matrix per cohort; each cohort closed on a non-candidate boundary. The capture and all other diagnostic leases returned to zero; FOV apply/restore remained paired, audit loss/native error zero.

This supplies coherent grouping that the earlier separately captured mesh parts lacked. It does **not** establish complete foreground coverage, unique material identity or actual fire/reload/inspect/death phases. Neither of the two reviewed live vertex interfaces exposes bone indices/weights, a bone matrix palette or an explicit animation phase. Where deformation occurs earlier in the pipeline remains unproven; do not label this observation proof of CPU skinning. Source action/pose evidence and a safe live replacement transaction still need implementation. Existing offline CS clip blending does not automatically synchronize with SO2. Raw shader/record data, derived images and private packages remain excluded from Git.

## Offline action transitions and weapon handoff

`Sample-CriesViewmodelSequence.py` samples **explicit authored diagnostic events**, never physical keys or inferred SO2 actions. `Build-CriesViewmodelSequence.py` accepts separate local arms/animation GLBs and up to four explicit `--weapon id=path` inputs. Its at-most-64-KiB timeline pins every resource SHA256 and every model's allowed clip names. Limits are 32 events, 32 unique source clips, 15–120 sample FPS, 2–600 frames, eight total skinned parts and the existing 64-MiB binary scene budget. This is a private QA tool, not a loadable skin pack, game-action channel or new product UI.

The timeline uses `mode: "offline-authored-timeline"`, `schema: 1`, `armsSha256`, `animationsSha256`, `weapons`, `fps`, `frames` and `events`. A model entry contains only `modelSha256` and `clips`. A clip event contains `at`, `kind: "clip"`, `weapon`, `clip`, bounded `blend` seconds (0–0.5), and boolean `loop`. An original-render request contains only `at` and `kind: "original"`. Times start at zero and strictly increase. Unknown resources/clips, extra fields, unproven export bases, excessive inputs and attempts to blend an unknown original pose refuse.

Transitions blend **local translation/scale and shortest-path quaternion rotation**, then rebuild the hierarchy. They do not interpolate skin/world matrices. An interrupted blend freezes the currently displayed local pose at the exact event timestamp, preventing a snap to the previous clip. This provides positional continuity at a blend entry, **not guaranteed velocity continuity**. Non-looping clips hold their final pose. Static zero-duration idle poses do not use modulo division. Explicit loops require endpoint agreement within 2 mm, 2 degrees and 0.001 scale component; no fabricated seam is added.

Different models require an explicit original-render handoff and fresh draw/clip state. Their geometry or poses are not cross-blended. Forearm angle state persists only across continuous same-weapon actions and resets after a handoff, even when returning to the same model. The handoff is diagnostic policy, not verified SO2 action evidence. In the standalone probe an original-render request produces **a blank frame**, because that owned context has no original renderer; it does not demonstrate a live fallback transaction.

The probe supports disposable CGS **version 2**: the header declares a bounded per-frame part-visibility mask stream, followed by the existing immutable geometry and per-frame palettes. Version 1 keeps its original 120-frame limit and byte layout; version 2 permits 600 frames within the total size budget. Masks are validated before GPU creation. Hidden models are not drawn; an all-zero mask leaves only the probe's background. This loader remains absent from every production proxy/controller build.

Seven new authored sequence tests join the earlier 44 (**51 focused offline tests**); the complete default source suite passes. Tests cover interrupted blend continuity, rigid quaternion blending, static idle/end holding, loop rejection, pinned input/CLI bounds and A→original→B→original→A pose/forearm reset. The 81-check owned GPU fixture also passes. Separate actual-pixel checks prove left-only/right-only/both/neither visibility, byte-exact version-1 output and refusal of four malformed scenes. Two real candidate single-clip scene files remain byte-identical after extracting local-pose evaluation and the shared encoder.

Private actual-GPU playback contains **241 frames, five parts and 17 events**, including 12 same-weapon blend entries and three fresh forearm states. Checked bindings restore on every frame. The returned M4's three arm palettes and weapon palette exactly reproduce the first draw's initial matrices. This is a scripted clip-transition diagnostic, not final grip/framing/material acceptance, complete CS native constraint playback, added-cost measurement or installed model replacement. Real SO2 action/phase recognition, cancellation/death/ADS synchronization and a safe shared-host render transaction remain pending. Installed binaries, game data and personal input/viewmodel settings remain unchanged.

## Explicit offline forearm twist hypothesis

`Sample-CriesArmTwist.py` adds a **default-off offline experiment**, selected by `Build-CriesSkinnedDiagnostic.py --arm-twist <private-json>`. It reconciles selected unanimated leaf-joint binds against their inverse binds and distributes a target hand's local twist using explicitly supplied axes/weights. These are diagnostic parameters inferred from the candidate rig, **not recovered CS authored constraints**. No solver or parameter file is linked into the emulator.

The strict, at-most-16-KiB configuration has `schema: 1`, `mode: "inferred-forearm-diagnostic"`, an exact lowercase `modelSha256`, and 1–8 unique `constraints`. Each record specifies only `bone`, `target`, unit `axis` and bounded `weight` (0–1). See the small owned fixture in `Test-CriesArmTwist.py`; real source rigs/parameters remain private. The helper refuses an unknown revision, an animated/non-leaf driven joint, non-sibling target, inconsistent inverse binds, disagreement in reference hand/parent binds, reflected/scaled/sheared matrices or an undefined perpendicular-half-turn projection. Exported identity scale tracks are accepted; actual target scale animation refuses.

Rotation uses a parent-space hand delta and standard quaternion swing/twist projection. Angle unwrapping operates within one monotonically sampled clip. Construct a new sampler on clip restart/switch; this diagnostic has no cross-weapon shared angle state or transition mixer. A refused sample commits no partial clock/angle state. Original hand/finger/attachment bones, animation channels, inverse-bind data and mesh buffers are not modified.

**Ten new authored tests / 44 focused offline tests** pass, including nonidentity target rest rotation, quaternion sign changes and crossing 180°, refusal paths, unchanged unselected bones, binary palette integration and the bounded JSON CLI. The complete default source suite also passes. Private actual-GPU renders cover all 6 knife and 5 M4 candidate clips at 48 frames each (**528 frames**), with checked bindings restored on every frame and unselected bones exactly unchanged. Same-frame comparisons show less forearm collapse in knife inspect and M4 reload; this is not complete hand-penetration/native-motion acceptance.

The largest coarse `knife/shoot` target step was 104.53° alongside 104.53° of actual hand rotation. A separate 240-pose CPU analysis reduced both maximum steps to about 20.60° / 20.56°. That observation does not indicate a wrap introduced by this solver, but neither establishes every unsampled pose. Final materials, authored constraint recovery, clip/weapon transitions and SO2 action synchronization remain unresolved. The installed mesh-capture runtime, game files, input and personal parameters remain unchanged.

## Independent-export attachment correction

The first offline knife/rifle playback applied both independent exports' fixed coordinate rotations at the `wpn` mount. That gave a deterministic weapon-to-hand orientation error; successful GPU/state-restoration checks did not establish correct grip. The corrected convention is `armsWorld[wpn] * inverse(exportBasis) * weaponJointWorld * inverseBind`, cancelling the export basis exactly once. Original local animation tracks, inverse binds and geometry remain intact. The convention was cross-checked against the [asset author's independent-export setup](https://github.com/apich/cs2-web/blob/main/client/viewmodel.js), rather than guessed from a camera offset.

`source2_viewmodel_basis_inverse` recognizes only the explicit candidate rig nodes and matching constant `root_motion` / `weapon` rotation tracks, including antipodal quaternion representations. Missing or moving/unrecognized basis tracks refuse correction. The compiler defaults to this checked `source2-export` convention; `--attachment-basis direct` is an explicit alternative for authored fixtures, not an automatic fallback for unknown resources.

Six authored compiler tests now include nonzero joint offsets and inverse binds, binary-palette verification of multiplication order, antipodal rotations and rejection of mismatched/moving bases. All five focused offline modules pass **34 tests**. Private actual-GPU verification covers 32 frames each of corrected knife inspect/draw/attack and M4 reload/inspect, plus same-frame uncorrected inspect/reload references. All seven renders preserve the checked bindings on every frame. These are diagnostic clips, not all-animation or live-game acceptance.

The same-frame images show a substantial orientation correction. They do **not** establish that hand penetration is solved. Four weighted forearm twist bones still have no direct tracks; the candidate GLB carries no authored constraint list. Their rest palettes also differ from identity (largest matrix component deviation about 0.0255, including translation), unlike the other sampled joints. That is evidence for further rig/bind/constraint investigation, not proof of a particular missing IK solver. No guessed twist weights have been promoted to runtime. Final materials, transitions, weapon/action synchronization and shared-host integration remain pending. The installed emulator and game data are unchanged by these offline checks.

## Isolated GPU skinning diagnostic

`skinned_preview.c/.h` is a **dedicated-context diagnostic**, not linked into the production producer/controller or admitted to game rendering. The caller owns the context, framebuffer and raster state. It creates private immutable vertex/index buffers, VAO, shaders and an 8 KiB palette UBO once, then uploads only the used bone matrices and its own projection/color uniforms per draw. The clay shader blends four joint transforms on the GPU. Its basic normal transform is a diagnostic approximation, not a final nonuniform-scale/PBR material implementation.

Each draw restores the previously bound program, VAO, generic UBO binding and indexed binding 7 including its range. The helper leaves framebuffer, depth/blend/cull/scissor/texture/viewport settings to the dedicated-context caller; it neither clears depth nor suppresses original geometry. Wrong context, active transform feedback, malformed mesh/pose/weights/indices and uncertain binding values refuse. It performs no buffer/texture/pixel readback or GL error consumption. The **probe**, separately, reads images/buffers and GL errors as verification. Do not reuse this diagnostic as a shared-context production transaction without adding real ownership, concurrent routing, callback/query handling and fault recovery.

`Test-CriesSkinnedPreview.ps1` compiles the probe and executes 12 CPU validation checks by default. `-Gpu` adds the actual OpenGL 4.5 fixture; absence of `-Gpu` explicitly records **not-run**, never a GPU pass. The owned fixture compares GPU skinning against CPU-pretransformed reference pixels using two mixed rotation/translation bones, verifies unchanged sentinel buffers/bindings, ranged/base/zero UBO cases, normal repeated draws, pending GL errors and context loss/recovery. It is included in the default source suite with explicit GPU opt-in.

`Build-CriesSkinnedDiagnostic.py` compiles explicit private arms/weapon/animation GLBs into a **disposable diagnostic scene**, not an importable skin pack. It samples one named clip, binds the weapon to the arms' animated `wpn`, explicitly resets the package's normalization, and stores immutable vertices/indices plus bounded frame palettes. Limits: 8 parts, 120 frames, 128 bones per part, 65,536 vertices / 196,608 indices per part, 64 MiB total. The independent probe validates every record before creating resources and renders to an invisible owned window. The projection options apply only to that private diagnostic, never game/emulator resolution or performance settings.

The initial four authored compiler tests joined the earlier 28 offline tests; the attachment correction above expands that compiler coverage. Initial GPU asset evidence comprised 32 frames each of knife inspect and M4 reload with actual depth testing and GPU skinning. Every frame verified restoration; every raw frame digest differed, and the final executable reproduced those earlier frame bytes. **Those initial images used the incorrect duplicated export basis**; reproducibility was not grip acceptance. Geometry is uploaded once, with 10,176 / 10,432 palette bytes per frame for these specific four-part samples. The isolated playback excludes final textures, twist/IK constraints, sequence blending, real-time game action detection and shared-host integration. No game FPS claim follows from it.

## Offline animated viewmodel research

The user requests matching CS knife/gun animations and compatible hands. `PRODUCT.md` records the host-only boundary and synchronization requirements. No model/animation replacement is currently installed.

`Inspect-CriesSource1Animation.py` inventories MDL49 bones, local clips and sequence references, and decodes bounded embedded RAW/RLE local poses. It preserves the separately stored terminal-frame rule in [Valve studio.cpp](https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/public/studio.cpp), reads the [packed quaternion layouts](https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/public/mathlib/compressed_vector.h), checks hierarchy/cycles and provides offline world/inverse-bind palettes. External ANI, frame-animation, delta, movement/IK and hierarchy-changing clips refuse decoding instead of returning a fabricated rest pose. It is not a full sequence mixer, CS2 decoder or runtime clock.

`Inspect-CriesAnimatedGltf.py` separately reads bounded embedded GLB skin/animation data and samples named LINEAR/STEP TRS tracks with shortest-path SLERP. It checks buffer/accessor ranges, skin weights/indices, hierarchy, affine matrices, sample times and unsupported compression/required extensions. Clearcoat/iridescence declarations are recorded and ignored in this geometry diagnostic, never claimed as rendered. A caller can explicitly reset a known package's normalization node and supply an attachment transform. Name matching alone is not runtime compatibility/admission. The implementation follows the [Khronos glTF 2.0 specification](https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html).

Private Source-derived candidates came from [apich/cs2-web's documented asset mirror](https://github.com/apich/cs2-web/blob/main/docs/ASSETS.md), without running its game/downloader code. The repository describes their source as local CS2 exports using Source2Viewer; that is not an independent comparison with an original installation or redistribution permission. Four selected data files (34,978,740 bytes) were fetched and size/SHA256 checked. Do not publish those files or their derivative poses/previews with Cries.

The earlier private CPU clay preview combines skin weights, sampled tracks and inverse-bind matrices. Playing weapon tracks without an animated `wpn` attachment leaves it near the origin; that attachment also needs the independent-export basis correction described above. All weighted weapon bones match tracks in the tested knife/M4 clips, which alone does not establish correct grip. Four weighted forearm twist bones lack direct tracks; inherited rest offsets do not prove correct twist/IK behavior. The original preview uses a basic CPU painter and reduced GIF sampling, not the final renderer, game FPS or SO2 event synchronization.

The two new authored test modules cover RLE holds, section boundaries/separate terminal frame, quaternion decoding, hierarchy/inverse bind, palettes, SLERP/antipodal quaternions, explicit attachments and malformed GLB/skin/animation input. Together with the existing source tests, all **28 focused offline tests** pass and run in `Test-CriesSource.ps1`, without GPU or real game assets.

## Explicit bounded multi-part mesh diagnostics

The optional `-WeaponMeshCapture` build flag requires the existing exact-material preview policy. It adds a separate, default-zero `-mesh` mapping and ignores old `capture-weapon-mesh.request` files at startup. A fresh request grants at most 12.5 seconds to collect up to **eight distinct submitted buffer ranges** of the currently reviewed stock-rifle material; it does not enable filtering or appearance replacement. Do not trigger it before the user is ready. Layout-only request-local deduplication precedes texture/buffer transfer, with at most eight unique qualification/read attempts, 4,096 descriptor visits, 2 MiB per payload and 16 MiB aggregate output. Other diagnostic/replacement leases prevent capture. A layout key is not persistent immutable-buffer identity; repeated mutable storage/instances may be omitted.

Only buffered float32 positions, float/half/integer-storage UVs feeding floating attributes, ordinary triangles and core `glDrawElements`/`glDrawArrays` are supported initially. UV integer normalization is decoded explicitly; canonical output is float32 XYZUV, with original storage metadata retained. Each window is read twice into differently initialized memory and compared. The current default VAO is accepted only in an explicit compatibility context or with observed legacy creation and non-forward-compatible flags; an unbound core VAO refuses. Instanced/integer-shader attributes, mapped buffers, restart, client pointers, indirect/base-vertex variants, unsupported formats and uncertain ownership refuse. Outputs contain submitted XYZUV, rebased indices, resource/executable identities, `_MainTex_ST`, original ObjectToWorld columns, scene/reset/draw sequences and raw context/VAO state; they are not proof of an undeformed model or complete weapon assembly. The reader does not alter GL bindings/data, consume GL errors, change the keymap or synthesize input. This diagnostic can stall during explicit readback and is not an FPS benchmark.

Schema 2 uses a single 2 MiB slot with controller ACK backpressure: the producer never overwrites an unconsumed record. Ordinals must be contiguous and at most eight; expiry preserves a partial result. Controller artifacts remain private under `inspect/viewmodel-runtime/mesh-parts-*/part-*`, with status in `mesh-capture-last.json`. `Export-CriesCapturedMesh.py --capture <directory> --output <new-private-directory>` validates the digest and exports separate raw/transformed OBJ files plus raw/material-transformed UV diagrams. Passing a completed `mesh-parts-*` directory exports all captured parts and a sequence summary. Legacy schema-1 single-part archives remain supported. Parts may come from different frames/poses; matching scene/reset alone is not sufficient to assert a correct assembled model. Requires Pillow; the central UV tile is displayed without guessing sampler wrapping. Never publish captured game geometry or images. `Test-CriesMeshCapture.ps1` runs native/managed transport, malformed-packet, expiry and console failure-path checks. Its GPU probe always compiles; add `-Gpu` on an OpenGL 4.5-capable workstation to execute it. A `not-run` GPU report is not a GPU pass. `-PythonPath` can select a clean test environment.

## Paired Source 1 model/material inspection

`Inspect-CriesSource1Mesh.py` reads an explicit base VPK plus skin VPK and resolves an explicitly selected model material through its MDL search directories and the skin VMT's base-texture reference. It verifies embedded VPK CRCs, complete MDL49 / VVD4 / VTX7 headers and matching model checksums, default skin-family mapping, body/model/mesh counts, vertex/index/strip bounds and finite weights/coordinates. It supports only one LOD, no VVD fixups and contiguous triangle-list strips. Other variants refuse; it is not a general Source importer.

Outputs are private selected bind-pose OBJ files, vertex/normal/UV/bone-weight data, the base RGB and separate material alpha, an atlas diagram and a metadata report. They do not apply bone animation, convert a rig, load a skin pack, alter the emulator or change game files. Material search comparison is case-normalized; the VPK resource is still selected by its explicit exact path and checked CRC. The static source pose can differ from a held weapon, particularly detached/animated attachments. No automatic source-to-SO2 vertex correspondence is inferred.

The binary layout was cross-checked against [Valve studio.h](https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/public/studio.h), [Valve optimize.h](https://github.com/ValveSoftware/source-sdk-2013/blob/master/src/public/optimize.h) and [SourceIO's versioned MDL reader](https://github.com/REDxEYE/SourceIO/blob/master/library/models/mdl/structs/model.py). The decoder is authored bounded tooling; no community executable or external parser implementation is run. `Test-CriesSource1Mesh.py` uses only small authored files, including a complete fake-VPK-to-OBJ/PNG export and malformed field checks. Both offline test modules run in the source/CI suite.

## Offline source/UV inspection (not a skin importer)

`scripts/Inspect-CriesSkinSource.py` requires Python 3 and Pillow. It accepts an explicit embedded VPK v2 resource, a static uncompressed GLB v2 and an existing raw 120x120 RGBA reference preview, and writes diagnostic PNGs/JSON into a **new private output directory**. It never selects/imports a runtime pack or modifies game assets. Run `scripts/Test-CriesSkinSource.py` for authored binary fixtures.

```text
python scripts/Inspect-CriesSkinSource.py --vpk <local.vpk> --entry <internal.vtf> --glb <static.glb> --reference-preview <local.rgba> --reference-origin bottom-left --output <new-private-directory>
```

The deliberately narrow decoder handles single-frame/single-mip VTF 7.3/7.4 BC2/BC3. It checks selected-entry CRC and resource/buffer/accessor bounds; other representations refuse. RGB and alpha are exported separately because Source alpha can encode material data rather than opacity. The three-panel image compares **separate sources**, not a proven source-model/texture pair. That thumbnail-only command contains no target mesh/UV input. The later bounded mesh capture supplies separate target geometry evidence; accurate source-to-target registration and baking are still unimplemented. No generated third-party/game images or binaries belong in the public repository. See the offline findings in `docs/RENDER-PERFORMANCE.md`.

## Independent local appearance packs (experimental)

The importer currently targets one reviewed stock-rifle first-person material. It accepts an ordinary local directory containing `manifest.json` and an opaque, noninterlaced 256x256 RGB/RGBA8 `albedo.png`. See the self-authored example in `assets/local-skins/cries-uv-demo-v1` and the live acceptance/limits in `docs/RENDER-PERFORMANCE.md`. Exported CS2 textures will generally need offline UV/material adaptation; this importer does not replace a mesh, rig, animation or inventory ID.

Schema 1 requires exactly these manifest fields:

```json
{
  "schema": 1,
  "id": "my-rifle-pack-v1",
  "name": "My local rifle appearance",
  "target": "stock-rifle-material-v1",
  "image": "albedo.png",
  "width": 256,
  "height": 256,
  "format": "rgba8",
  "imageOrigin": "top-left",
  "sha256": "<64 hexadecimal characters: SHA256 of albedo.png>",
  "colorSpace": "raw"
}
```

`imageOrigin` can be `top-left` or `bottom-left`; published native pixel rows are normalized to GL bottom-left order. IDs use lowercase ASCII letters/digits/hyphens (up to 48 characters), excluding Windows reserved device names. Pack IDs are immutable: create a new version ID for changed contents. Unsupported metadata, dimensions, format/opacity, missing files or mismatched hashes refuse loading and preserve original rendering. Packs cannot contain executable instructions, shader code, arbitrary resource paths or configurable material-admission fingerprints.

Validate/import with the ordinary-user backend helper (no administrator privileges required for these asset directories):

```powershell
& 'D:\Cries.prj\scripts\Import-CriesLocalSkin.ps1' -SourceDirectory 'C:\MySkins\my-rifle-pack-v1' -ValidateOnly
& 'D:\Cries.prj\scripts\Import-CriesLocalSkin.ps1' -SourceDirectory 'C:\MySkins\my-rifle-pack-v1' -Select
```

The helper uses Windows PowerShell 5.1/.NET Framework and delegates automatically when invoked through PowerShell 7. Import copies only the two validated files to `D:\Cries.prj\local-skins\packs\<id>`; `-Select` updates only `profiles/local-skins/selection.json`, backing up a previous selection. It does not enable a preview, restart an emulator, change game files or modify viewmodel/keymap values. Personal packs and selection files remain ignored by Git; only the authored example is public.

The current installed pack-capable build still uses an explicit fresh 12.5-second development preview. Missing/invalid selection never falls back to the embedded checker. A permanent user-facing enable/import/select flow requires a separately approved UI preview and further lifetime validation. Do not present it as completed here. Pair `-LocalSkinPacks` with `-LocalMaterialPreview -WeaponMaterialSamples -MaterialSamples -DrawCensus` for candidate builds; use fresh output IDs and the current source catalog/player package. `Test-CriesLocalSkinPack.ps1 -OutputDirectory <fresh-directory>` exercises import, the actual managed-to-native pixel channel and audit provenance in owned processes, and compiles the GPU probe. Add `-Gpu` to execute actual GPU upload/restore checks.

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

Native tests exercise camera identity, exact reset proof, per-source capabilities, expiry/stop behavior and original-state restoration. Owned GPU fixtures are test-only and must never be deployed. For isolated checks run `scripts/Test-CriesSource.ps1`; this does not require an Android instance or a GL 4.5 driver. Install the pinned offline image test dependency with `python -m pip install -r scripts/requirements-ci.txt` in a clean environment. Run `scripts/Test-CriesSource.ps1 -Gpu` on a capable workstation to also execute GPU fixtures; requested GPU failures remain fatal. Actual emulator acceptance remains separate.

`Test-CriesSource.ps1` also checks the old/candidate diagnostic stream and 38 protected-instance rules. `Test-CriesWebView.ps1 -Run` reproduces the isolated compatibility experiment. Build the new manager with `Build-CriesReactShell.ps1 -OutputDirectory <fresh folder>`; Node/npm are developer dependencies only. The native host targets .NET 4.8 and the installed Evergreen WebView2 runtime.

`Test-CriesInputRecovery.ps1` runs cold-input, settings, native-log and startup-session fixtures. Native `RefreshKeyMap` is destructive to shooting state: never refresh healthy mappings on every timer tick or while shooting. Client configuration alone cannot detect a late native home overwrite; use bounded current-PID/current-instance evidence, deduplicate conflicts, and leave unknown/unrelated native states intact. Keep initial loading, explicit saves and editor/background/tab boundaries. The log reader is limited to 64 KiB during existing startup/focus recovery; it adds no render-thread or resident log polling.

The installed UI baseline is `0.4.3-host-subsystems-v1-01`, paired with `viewmodel-runtime-v1-rc18-session-handoff-05`. The optional native draw-preview module is installed but both capture and preview leases are off. The final hotfix updates only the authored desktop/launcher components and paired metadata; native payloads remain the RC18 preview bytes. Use `-Baseline` explicitly for future builds and preserve the current 22-entry catalog and user preferences. Main home/settings remain native.

Launch through `Cries.exe`. A process named `Cries.Viewmodel.Runtime` is not proof of an attached session: validate the locator, pinned image/package, native actor lifetime and renderer-owned window. Wait for a closing controller to exit before starting a new one. Reuse the verified window without starting another standalone client; do not treat a paused heartbeat alone as a dead renderer. When diagnosing state files, verify the reported PID still belongs to the current native process before trusting its counters.

The current runtime contains the independently authored host polling guard. When rebuilding, supply its verified local package through `Build-CriesViewmodelRuntime.ps1 -PlayerPackage`; omitting this option selects the stock player and would drop that optimization. Both controller and proxy must retain the same exact player identity.

`Build-CriesReactDeployment.ps1` builds a **local private installation bundle** from the matching native baseline, renderer and React package. `Install-CriesReactDesktop.ps1 -PreflightOnly` performs read-only checks; its normal entry elevates only file installation, preserves the current keymap/profile/catalog and then launches Cries at ordinary privilege. It refuses active emulator/manager processes instead of forcing termination. Composite update backups also own the UI/runtime records; do not use the historical UI-only restore helper on a composite update.

The local bundle includes patched vendor-dependent client files and is deliberately excluded from public Git and Releases. The current public component-release builder still targets the previous UI30 release. Do not publish the private V5 bundle through that older pipeline.

The user confirmed the tested pistol and same unscoped sniper's four stickers. All-weapon/skin/map/action coverage and a clean new-machine install remain unverified.
