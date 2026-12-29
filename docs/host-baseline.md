# Windows host reference

This is the native **Windows x86-64 / Direct3D 11** reference for GameCube route D, not a Switch build. It uses the unmodified host runtime from [Metal Arms: Recompiled at the selected commit](https://github.com/matheussvml/Metal-Arms-Recompiled/tree/782354560c177fbccc4306b04dd25540c52fe1db). See the [source lock](../tools/host-dependencies.lock.json), [licence inventory](../LICENSES/README.md) and [input audit](donor-audit.md). Native Windows output is not AArch64, deko3d, gameplay-parity or physical Switch FPS evidence.

## Build and identity

Prerequisites: native 64-bit Windows with a hardware D3D11 driver, Git, native x86-64 Python 3.13.12 (the reference observation; other Python 3.12+ versions have a different recorded identity), Visual Studio with MSVC **14.51.36231** and Windows SDK **10.0.26100.0**, and **20 GiB** free on the project volume. No CMake, Git Bash, WSL, console SDK or prebuilt donor release is used. Locate the native Python installation if a POSIX/MSYS Python is first on PATH. The runner locates the pinned VC and SDK via vswhere and vcvarsall; it never installs software.

From this checkout, using the path to **your own** raw GameCube disc image:

~~~powershell
$python = 'C:\path\to\native\python.exe'
$disc = 'D:\path\to\your\GM5E7D-disc.iso'

& $python -X utf8 -B -m unittest discover -s tests -p test_host.py
& $python -X utf8 -B tools/host_baseline.py fetch
& $python -X utf8 -B tools/host_baseline.py verify
& $python -X utf8 -B tools/host_baseline.py build --disc $disc --jobs 2
~~~

Only **fetch** uses the network, fetching individual files by exact commit, size, Git blob and SHA-256 from the allowlist. It requires no checkout under references, no Git submodules, and no existing Astra audit files. Build and verify fail on missing/edited dependencies; a hash mismatch is not repaired silently. For a first build from an empty checkout, do not manually copy deps, generated code or objects from another build. The Windows build uses its own commands, does not execute upstream shell/build scripts, and refuses prebuilt inputs or test stubs. The donor executable icon and its resource script are intentionally excluded.

The input gate checks the disc magic, ID **GM5E7D**, disc number 0, rev 0, size, full image SHA-256, FST extent, bounded DOL text/data/BSS/entry, and exact DOL SHA-1/SHA-256. Only the exact validated raw image is accepted currently; this does not assert that every other dump with the same DOL is bad. The original image is opened read-only. The runner reuses the already validated ignored main.dol, or creates that single DOL when necessary. The game reads assets from the original ISO at runtime, with no extracted data tree.

Generated source, manifest, and build receipts live in generated/host and build/host, both ignored. Build produces **metalarms.exe**, **metalarms.pdb**, **metalarms.map** and **manifest.json**. The receipt includes input/generator/source-lock hashes, native toolchain and flags, exact object and artifact hashes, and the checkout/dirty state. The runner checks actual PE32+ AMD64 identity, not just file existence. Per-object stamps key rebuilds to source, generated headers and compiler inputs; a large first optimized build may take considerably longer than incremental verification. See build/host/logs for individual compiler/linker commands and exit diagnostics, and reports/host/codegen.log for static lowering results. The regular workspace.ps1 build/deploy remain separate and do not build or install anything on Switch.

If using config/workspace.local.json, set game.platform to gamecube and game.input to the path above; then --disc is optional. No private config is created by these commands.

## Bounded QA

~~~powershell
& $python -X utf8 -B tools/host_qa.py title --disc $disc --seconds 50
# Controller sequences specify guest VI retraces; exact routes are recorded with actual results.
& $python -X utf8 -B tools/host_qa.py first --disc $disc --seconds 75 --script '2400:START,2520:A'
~~~

The example sequence is illustrative, not a proven mission route. Every run creates a unique ignored runs/host directory and fresh QA card. An explicit --profile-from can reuse a previous QA run's card for restart/load checks. This never selects an ordinary player profile. The runner records exact artifact hashes, frames, fatal/unsupported logs, retrace and input counts, AI PCM/underrun/peak counters, and the donor's Present call rate. It does not silently skip movies, force levels, claim display success from a call counter, or label elapsed time as a pass. --diagnostic-shorten-movies uses the existing donor one-frame movie switch for a separately identified gameplay probe only; do not claim a normal FMV transition from it. --level is an explicit QA-only load override, not natural campaign progress. --trace-frame and --copy-dump are narrow GX diagnostics, not representative performance samples.

Normal gameplay observations require visual evidence and progression, not just a successful link, growing heartbeat or screenshots during intro. Actual gameplay update, guest VI, D3D Present construction/returns, displayed frames and audio DMA/out are separate evidence. Pixel dumps are pre-Present host backbuffer or texture staging readbacks, not a proof of guest EFB/XFB memory or display/physics parity. Logs and captured gameplay remain local and are not for Git/releases.

## Source-observed limits to compare against runtime

- PE is not proof of guest coverage. The exact disc FST has 212 entries (210 files, including 39 Bink videos, one MST and **Loader.rel**). The latter is a 1048-byte GameCube REL v3 with a 716-byte executable section, a 4-byte BSS and its own import table. It was parsed in place, not extracted or assumed needed by the boot route. A scenario can report DVD HLE reads overlapping the REL extent (or an observed absence in that log); it cannot establish that an entire campaign never loads it. Static DOL lowering is not REL support.
- The donor's GX FIFO passes BP 0x52 to its host copy handler. The XFB branch draws a blit from host EFB to the swapchain and calls Present; it is not pack-and-write of guest XFB memory. The texture branch converts EFB color/depth to a GPU resource associated with the guest destination; reuse checks at most the first 4096 bytes of guest backing memory. The optional screenshot/texture dump performs D3D staging Map readback, not guest EFB readback. The donor's CPU EFB 32-bit read synchronizes GX and returns 0. No claim of GX parity follows from a visually good host frame.
- The source services guest VI at 60000/1001, puts AI PCM into a 32 kHz stereo output ring when WinMM opens successfully, and reports separate audio underrun counts. The host increments its frame counter after calling D3D Present without checking HRESULT; neither a VI interrupt nor a Present call counts a proven game logic update or displayed frame. None of these source observations certify a refresh/display rate or audible game output.


## Repeat a known first-gameplay diagnostic

The already observed first-stage input route is reproducible with a fresh isolated QA card and the same executable:

~~~powershell
$first = '300:START,450:START,600:START,750:START,900:A,1000:DOWN,1100:A,1250:A,1400:A,1650:A,1900:A,2100-2400:SU,2420:R,2470-2580:CR,2600-2740:SL,2850:A,2890-3100:SU,3150-3200:R,3270-3400:SR'
& $python -X utf8 -B tools/host_qa.py mines-smoke --disc $disc --seconds 63 --diagnostic-shorten-movies --script $first --camera-trace
~~~

On the reference PID this booted **Hero Training** (`WEDMmines01`, internal loader title `1 Seal the Mines`) with on-foot movement, GPU frames and audio. For an explicitly different QA start, the same route with --level 5 (RAT race), --level 13 (Hold Your Ground) or --level 21 (Reactor) loads that level in an isolated profile only. Do not copy such a profile into a normal campaign. For an unshortened transition take account of the original approximately 294-second story film; an explicitly bounded --extended-scenario allows longer natural playback without either diagnostic override and with sparser screenshots. No audio settings or foreground focus are required by the runner.

## Targeted gameplay follow-up

- On the same Win64 artifact, normal controller input reached the elevator in **Hero Training** (the `WEDMmines01` loading screen). After falling, the native `Back to Last Save` menu returned Glitch to the elevator, not the mission start. FMV was capped to one frame for this setup only; no level override or state injection was used. A separate process read that exact QA profile but `Continue Adventure` was disabled. This case verifies the checkpoint in memory, not a GCI continuation after mission completion.
- In isolated Hold Your Ground (explicit QA `MA_LEVEL=13`), enemies followed visible routes and the player's reticle recognized a moving target. Response to a confirmed hit and AI parity are unverified. No natural mission-to-mission transition was observed; do not infer it from initially redirected routes. For N02/N04, complete `WEDMmines01`, check the completion write and `WEDMmines02` gameplay/inputs, then separately verify what persists across game restart. Compare hostile detection, route and a witnessed shot impact before declaring AI parity.
- The earlier severe Bink cadence deficit was not reproduced in one bounded original-playback repeat. Both VI and AI delivery slowed in the bad interval; the exact shared scheduler/GX/I/O/decoder bottleneck is unresolved. The intermittent Windows exit exception was separately caught on the D3D11 renderer worker while reading its blend-state cache after WM_CLOSE. Windows renderer cleanup is deferred; do not use the reported smoother window or teardown diagnosis as Switch audio or graphics evidence.

Private QA receipts are locally indexed in `docs/reports/2026-12-29-host-gameplay-diagnostics.md`; captures, cards and active PDB traces are excluded from Git.
