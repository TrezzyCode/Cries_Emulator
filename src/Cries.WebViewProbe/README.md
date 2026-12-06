# Owned React / WebView2 feasibility fixture

This small offscreen developer fixture verifies a production React/Vite build in a real .NET 4.8 WPF WebView2 control. It is not the Cries product UI and exposes no emulator command, filesystem or shell bridge.

From a normal developer PowerShell with Node/npm and the Evergreen WebView2 runtime installed:

```powershell
& .\scripts\Test-CriesWebView.ps1 -Run
```

The script installs the lockfile's versions, builds static assets, verifies the pinned Microsoft SDK download, compiles the native host and writes `build/webview-probe/probe-report.json`. Node, npm and Vite are developer tools; the eventual product will serve bundled static output.

Checks include DOM acknowledgement of native JSON value 73, CSS feature availability, origin-bound navigation/messages, browser-process memory and settled CPU observations, suspension and owned-process exit after disposal. Profiles and dependencies are excluded from Git. No current emulator is stopped or injected.

This is an offscreen, small, single-page experiment. It does not validate gameplay FPS, native window composition, DPI, F1 capture, fullscreen, the final visual effects or a clean machine deployment. See [React UI decision](../../docs/REACT-UI.md).
