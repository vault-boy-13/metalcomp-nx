# Metalcomp NX

Unofficial native porting project for **Metal Arms: Glitch in the System** on Nintendo Switch 1 (Erista / Mariko).

**Status: pre-development / infrastructure only.** No game code, NRO, playable build, device validation or benchmark is available yet. The original platform and implementation base have not been selected.

## Goals

- Native ARM64; no emulation of the original game CPU.
- deko3d graphics only on Switch.
- Sustained 60 FPS at stock clocks as the target; stable 30 FPS as the minimum acceptance goal. Neither has been demonstrated.
- Preserve gameplay, physics, AI, audio and saves.
- Reproducible source-based build requiring the player's own copy of the game.

## Getting started

This is not a playable release. The current CLI only inspects the workspace and runs offline infrastructure checks.

See [build instructions](docs/build.md), [current state](docs/current-state.md), [roadmap](docs/roadmap.md) and [donor audit](docs/donor-audit.md).

No game materials or third-party game source are distributed. See [Third-party notices](THIRD_PARTY_NOTICES.md) and the [licence inventory](LICENSES/README.md). This is an independent fan project, not affiliated with Nintendo or the original rights holders.

## Русский

Metalcomp NX — подготовка неофициального нативного ARM64-порта игры Metal Arms: Glitch in the System на Nintendo Switch первого поколения. Рендерер deko3d. Цели на штатных частотах: устойчивые 60 FPS, минимум 30 FPS; это цели, не результаты.

Сейчас готова только инфраструктура. Игрового кода, сборки NRO и подтверждённого запуска нет. [Начать с документации](AGENTS.md) · [Команды](docs/build.md) · [Состояние](docs/current-state.md).
