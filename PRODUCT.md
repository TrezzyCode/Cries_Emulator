# Cries product direction

Cries is a Windows emulator customization focused on Standoff 2, with a restrained dark desktop, a unified window and settings, and the selected C wordmark.

The working base is BlueStacks 4.220.0.4001 bgp64, using an existing Android N-64 (32 bit apps) instance. UI30 and the RC11/C1 host viewmodel extension are implemented. A clean first-install experience and later website integration remain future work.

New application UI must be previewed and explicitly approved before implementation. Preserve existing user keymaps and preferences. Performance work targets the emulator rather than host Windows tuning. Distinguish measured frame rates from selectable limits.

The repository excludes personal Android images, accounts, tokens, game files and original vendor binaries. Preserve shader alpha/depth behavior, original state restoration and game visibility when extending rendering coverage. Current weapon-specific acceptance does not establish universal compatibility.
