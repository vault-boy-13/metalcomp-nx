# Metalcomp NX

Start with [current state](docs/current-state.md), [donor audit](docs/donor-audit.md), [architecture](docs/architecture.md), [roadmap](docs/roadmap.md), [build](docs/build.md), [performance](docs/performance.md), [test matrix](docs/test-matrix.md) and [known issues](docs/known-issues.md). Apply owner-specific local rules in AGENTS.local.md if present; never publish that file.

Metal Arms: Glitch in the System for Nintendo Switch 1 (Erista and Mariko), native ARM64 with deko3d only. No original CPU JIT/interpreter or mandatory Vulkan/OpenGL/DXVK. Target sustained 60 FPS at stock, minimum validated sustained 30 FPS at stock. Overclocking, if considered as a last resort, is a separate measurement and never counts toward stock acceptance. Preserve gameplay logic, physics, AI, audio and saves.

- Current stage is just infrastructure. Do not select or import a game base prematurely. Distinguish original Xbox x86/NV2A and GameCube PPC/GX; use a platform-appropriate audit and verified tools. Do not transplant unrelated game-specific addresses or patches.
- Keep one immutable owned game input; no game data, generated guest code, proprietary SDKs, keys, firmware or ready-made builds in Git. Do not import code lacking a verified redistribution licence. Research checkouts are never build-time inputs. Record source and licence provenance.
- Work only in this project. Check disk requirements before large operations, preserve user files, and use ignored private local configuration. Device access and publication require owner authorization. Do not automate access to a shared device without its owner's approval.
- Fail explicitly for reached unsupported operations. Distinguish build, launch, gameplay, correctness and measured performance. Follow the [optimization registry](docs/optimization-registry.md): one mechanism at a time, compare against a compatible saved baseline, repeat control only when needed. Record exact artifacts, conditions and limits.
- Source/asset distribution boundaries: [third-party notices](THIRD_PARTY_NOTICES.md) and [licence inventory](LICENSES/README.md).
