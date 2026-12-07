# Cries product direction

Cries is a Windows emulator customization focused on Standoff 2, with a restrained dark desktop, a unified window and settings, and the selected C wordmark.

The working base is BlueStacks 4.220.0.4001 bgp64, using an existing Android N-64 (32 bit apps) instance. UI30 and the RC11/C1 host viewmodel extension are implemented. A clean first-install experience and later website integration remain future work.

New application UI must be previewed and explicitly approved before implementation. Preserve existing user keymaps and preferences. Performance work targets the emulator rather than host Windows tuning. Distinguish measured frame rates from selectable limits.

The repository excludes personal Android images, accounts, tokens, game files and original vendor binaries. Preserve shader alpha/depth behavior, original state restoration and game visibility when extending rendering coverage. Current weapon-specific acceptance does not establish universal compatibility.

## Requested animated local viewmodels

The user requests matching CS weapon/knife geometry **and its associated first-person animations**, including a Karambit's own grip, draw, attacks and inspect, and corresponding gun draw/fire/reload/inspect for genuinely shared weapon variants. Include compatible hands and the original skeleton/weights; retaining an unrelated SO2 dagger motion does not satisfy this requirement. Match model variants and animation skeletons explicitly rather than by a similar weapon label.

This remains an emulator-host visual feature: preserve SO2's hit/recoil/ammo/reload logic, files, guest process and networking. Source animation trajectories must be synchronized to confirmed SO2 action phases, including cancellation, death, switch and ADS; physical key presses alone are not authoritative action evidence. Unknown or unsynchronized states require original rendering. Preserve F1, live FOV, hand switching, stickers and crosshair. New UI still requires a separately approved preview.

Current status is offline skeleton/clip playback research, not installed model/animation replacement. Develop the pose sampler, model attachment/rendering and action synchronization separately. Prefer GPU skinning and cached assets; avoid resident texture/buffer readbacks as an animation clock. Measure added render cost before presenting this cosmetic feature as suitable for the performance preset. Keep downloaded Valve/community assets out of the public repository and release packages; authored code/tests and sanitized evidence can be synchronized.
