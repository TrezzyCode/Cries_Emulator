# Cries.Viewmodel.Native (research only)

Pure C ABI 1 planning module plus owned synthetic OpenGL fixture.
It is **not an installed emulator interceptor, identity verifier or released FOV feature**.

Build/test from the canonical project:

```powershell
& 'D:\Cries.prj\scripts\Build-CriesViewmodelNative.ps1'
& 'D:\Cries.prj\scripts\Test-CriesViewmodelNative.ps1'
```

`viewmodel.h` documents input/output. The caller must independently establish all
`verified_flags`; this module cannot infer truthful role/identity/coverage/exclusivity.
Do not turn them on from a shader name, a historic ID or a past capture match.
Missing evidence retains the original matrix. Settings default disabled, offsets
zero, target angle zero (preserve source projection). Proposed angle/offset bounds
are diagnostic bounds, not accepted game-wide clipping limits.

`opengl_probe.c` owns its context, shaders, draws and all evidence. It applies a
planned matrix only around its own draw, restores the original, then reads it back
for verification. None of this is loaded into HD-Player. It deliberately uses the
same shader for world/HUD to test exclusion. Tests are visual correctness evidence
for this fixture, not game/animation acceptance or performance measurements.

See `docs/VIEWMODEL-NATIVE-20261203.md` for integration gates and preview status.


New native event consumer and observed GL fixture: observer.h/observer.c and observer_opengl_probe.c. These are NOT hooks. See docs/VIEWMODEL-OBSERVER-20261203.md; build/test with Build-CriesViewmodelObserver.ps1 and Test-CriesViewmodelObserver.ps1. Coverage readback is diagnostic-only, catalogs default empty and presentation unknown. Runtime remains unconnected.
