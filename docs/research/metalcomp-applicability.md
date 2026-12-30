# Metalcomp NX · применимость к реальному Route D

**Основа:** Git HEAD `86cf88345e04222a5809095a3113407fc473a3bf`, исходный Windows host D из [пофайлового lock](../../tools/host-dependencies.lock.json), [материал donor @ 782354560c177fbccc4306b04dd25540c52fe1db](https://github.com/matheussvml/Metal-Arms-Recompiled/tree/782354560c177fbccc4306b04dd25540c52fe1db), GM5E7D rev 0. Ни один Switch build/probe не выполнен в этой работе. [Обзор доказательств PC](../host-baseline.md) · [Решение по донору](../donor-audit.md) · [Сводка для Astra](research-summary.md).

## 1. Реальные точки сопряжения и ближайшее доказательство

| Контракт | Что найдено в D, а не в другом порте | Что надо доказать перед изменением |
| --- | --- | --- |
| AOT и ABI | `recomp/gen.py` эмитирует C, `runtime/ppc.h:PPCContext` содержит GPR/FPR pair, CR/XER, LR/CTR, FPSCR/MSR/GQR. `runtime/host.c:ppc_lookup` dense range 0x80000000–0x80400000 и sorted slow lookup, `ppc_call_indirect` normalizes physical alias; unknown fires abort. H01 есть. | H02: независимые Gekko vectors, Xbox/host pointers исключены. Bounds/BE/MMIO and side effects до fast math, register locals или microarchitecture. `Loader.rel` в FST, runtime reach/relocations не подтверждены. [Q01](knowledge-base.md#mkb-q01). |
| Timing и scheduler | `runtime/sched.c:tb_now,sched_poll` Windows QPC (_umul128) и fibers, `ppc.h:PPC_POLL` на backedges, `runtime/mmio.c:retrace_event,vi_start_retrace,ai_dma_event` VI/AI отдельно. | Native libnx/owner context stacks and scheduler clock proof H02; ordered IRQ, HLE and event observers. Замена QPC не ускоряет guest clock. Ни ARM64 runtime, ни NX multi-thread route не проверены. |
| GX и producer | `runtime/gx/gx_fifo.c:run_one,run_commands,gpu_drain,gx_sync,gx_retrace` уже разделяет producer/worker и inline/DL inputs. `g_completed` считает байты принятых декодером чанков, включая неполный хвост команды ([уточнение](../architecture-review.md)). Фактическое завершение GPU этим не измеряется; `post_pe` и `gx_poll_async` отдельные события. | Снять реальный GX event tape, доказать serial parser&state, точный owner и lifetime. Offload only when profiled; `gx_sync` Windows не переносить буквально. |
| Backend и shaders | `runtime/gx/gx_internal.h:GXVertex,gxb_draw,gxb_efb_copy`; `runtime/gx/gx_d3d.cpp:gxb_draw_impl` имеет vertex/state batching и runtime HLSL, D3DCompile. `runtime/gx/gx_tex.c:gx_decode_texture` CPU decoded texture/TLUT. | H03: tiny full deko path, CPU oracle or synthetic expected values, compile & cache key separation and cold path; Q03 UAM link/identity. Не нужен готовый D3D11 renderer как Switch dependency. |
| EFB/XFB | BP 0x52 invokes `gxb_efb_copy`; D textures registered at guest address with prefix check, CPU peek sync→0, XFB→host swapchain not guest writes, `present` counts attempted D3D call. | Count actual ranges/CPU reads/writers. Synthetic probe for clear-after/before, distinct guest XFB, depth & pixel format and ordered PE. H03 with own non-synthetic visible frame. No removing copies until dependencies bounded and proven. |
| Services | `runtime/disc.c:disc_read` reads owned image in place; `hle_dvd.c` callbacks; `hle_card.c` GCI; `hle_os.c:hle_PADRead,hle_Level_FindIndex,hle_BinkOpen`; `audio.c:audio_push_ai_dma` & DSP original MusyX path plus free ROM. | N02/N04/N05/N07: natural Hero Training→next mission, actual enemy hit reaction, restart GCI continuation after completion with true normal movie; HOME/audio/input. Current targeted in-session checkpoint != persistent campaign. |
| Build/tests | Host summaries exist with exact PE/visual/GCI/PCM; CLI `scaffold` not a renderer. H02/H03, N01–N08, R01 not run. | Don't retest host gratuitously. Preserve narrow quick checks and previously saved traces; update only affected scope. On authorized NX later run workload/telemetry at readback clocks (Erista/Mariko separate). |

**Prioritise if profile comes back…**

- **Game scheduled hot prior to GX:** first exact call/phase, only then bounded codegen R02/R04/R05 or independent high-level seam Q04. D already has dense dispatch; R03 first requires proof of a hot lookup, no borrowed amounts.
- **GP decode/render prep hot:** B01 comparable packet/state reuse; keep display-list side effects, texture/palette/matrix state, no unsupported global lookup assumptions. B03 can legitimately avoid pure list decode but not the CPU work already done before enqueue. Only independent high-level proof advances it earlier.
- **GPU busy/copy hot:** G02 consumer inventory → B04 eligible copies, B06 exact hot shader, B07 internal EFB scale last depending on quality. Compare CPU, GPU and real game cadence; avoid removing mandatory effects.
- **GPU queue/acquire, stalls, SD or audio:** map who waits; G05/B05 only when ownership clear; B08 targeted I/O and B09 buffer/wake evidence. Cold misses P03 separate from sustained gameplay. No default CPU overclock or divided simulation tick.

## 2. Где возможно переиспользовать исходник (только после проверки)

| Кандидат | Проверенная область и граница |
| --- | --- |
| **devkitPro deko3d / switchbrew libnx** | [Точный deko LICENSE](https://github.com/devkitPro/deko3d/blob/373bfd43d8b2d805fa2eb7d406dbb823032df958/LICENSE) Zlib и [точный libnx LICENSE.md](https://github.com/switchbrew/libnx/blob/846b36ed45ee65afaafc683edc77cb115b58c689/LICENSE.md) ISC. LM notice называет libnx Zlib; для Metalcomp брать текст реального пина, а не чужое сокращение. Предпочтительно линковать штатные API пакетов, не переносить внутренности. |
| **UAM / Mesa** | [Точный LICENSE](https://github.com/devkitPro/uam/blob/5a5afc2bae8b55409ab36ba45be63fcb73f68993/LICENSE) отделяет zlib вне `mesa-imported/`; Mesa default permission notice не заменяет заголовки отдельных файлов. При embed ARM64 библиотеки нужно отдельно сверить патчи, actual archive and runtime ABI. |
| **D tool/runtime и свободный DSP** | Проверенный локальный отбор в [lock](../../tools/host-dependencies.lock.json) и [нотисах](../../THIRD_PARTY_NOTICES.md), GPL-3.0-only D, Dolphin free DSP exact GPL-2.0-or-later blobs. Требуется решение о допустимом combining/distribution для каждого файла/таблицы; проектная инфраструктура не получила общую лицензию. Не распространять локальные binaries/codegen или мешать свободные файлы с proprietary DSP firmware/SDK DB. |
| **LM/Aurora/MK/MP/FZ/SSX** | MIT у соответствующих корней и upstream Aurora; рассматривать небольшой generic utility (layout/manifest/parser test harness/allocator helper) если точное авторство и dependency closure совместимы. [LM pinned THIRD_PARTY_NOTICES](https://github.com/StevensND/lm-nx/blob/65e5a7175a1d170f522aa12cf35ae4913afbf524/THIRD_PARTY_NOTICES.md) отдельно Plume MIT, Aurora MIT, inherited SwitchWaker/HD shims и translator MIT/MPL per file и uam/Mesa. Это не разрешение на whole LMNX-Deko3D, source-decomp или чужой game hook. |
| **Riders/Heroes/PSO; FBK/Scooby** | Для MPL 2.0 проверить file-level notices, соответствующий исходник изменённых покрытых файлов при распространении и реальную связку с D; для GPLv3 проверить exact scope и условия объединения. Предпочитать метод на этом этапе. Никаких bulk-import или новых runtime dependencies. |

Порядок допуска: определить файл/commit/путь и transitives → доказать применимость к D → проверить per-file license/notices/generated metadata → отдельно согласовать включение/распространение → после этого менять lock или код. Никаких таких изменений здесь не сделано.

## 3. Где брать только алгоритм

- **Bounded queue / last-reader retirement / DRS hysteresis / generic profiling / R/O cache:** дизайн по lifetime и количественным метрикам, а не по размерам memory blocks/числу кадров/чужим shader key.
- **Culling / pre-submit reuse / codegen ливнес / indirect guards:** переносится принцип «возврат к точной базе на неизвестном», не код диапазонов, targets, vertex declarations, Umbra и Engine hooks. Новый source pass на своих synthetic traces.
- **Runtime I/O/audio/IRQ:** идея read-ahead, result-before-notify, timer/wake proof, comparison-only PGO и cache stamping. Real GameCube pipelines remain DVD→ISO/MST/FST, AI/DSP/PCM, GCI, Bink; XMA/APC/.pak aliases не подходят.

## 4. Где необходима независимая реализация

- Код/заголовки/таблицы/коммиты **tvall43, julian-perge, cobblecorn/Vita, RangerXT** с непрослеживаемыми правами на Fang2/игру. Граница AI/geometry/renderer может быть изучена по разрешённому поведению собственного входа и своим трассам; не воспроизводить исходник. Ни один Cortex-A57/Win32 патч оттуда не получает автоматического допуска.
- Game-specific / protected / malformed-provenance assets, keys, SDK headers, generated guest code, symbol/signature datasets с неустановленными правами, сторонние binary shader packs. Для недоступных/ограниченных отчётов нет fallback к готовому zip. «Есть LICENSE» в Finding Nemo без кода не кандидат.
- GX/TEV/copy и Horizon service/lifetime adapters строить от установленных наблюдаемых контрактов; частично заимствованный permissive helper не разрешает импорт чужого рендера или смешение PC teardown с NX backend. [Антипаттерны](anti-patterns.md).

На текущем этапе нет основания читать все репозитории повторно: доказательства, неясные места и links из [карточек](knowledge-base.md) достаточно выбрать точечно по решению. Ничего из этой базы не считается одобренным патчем, релизом, прогнозом FPS или разрешением тестировать Switch.
