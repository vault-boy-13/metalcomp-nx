# Metalcomp NX · инженерная база методов

Срез 29.12.2026 UTC. [Матрица решений](optimization-matrix.md) · [Архитектурные паттерны](architecture-patterns.md) · [Антипаттерны](anti-patterns.md) · [Привязка к D и лицензии](metalcomp-applicability.md) · [Краткая передача](research-summary.md).

Это дедупликация по **механизму, наблюдаемому контракту и условию разрешения**, не каталог донорских патчей. Один канонический MKB-ID на решение; стадии обозначают самое раннее разумное применение, но не разрешение на внедрение. Стоимость: **Н** — ограниченный инструмент/проверка; **С** — отдельный узел с fixtures; **В** — несколько узлов, новый backend/проверка паритета; **—** — не планируется. Риск: **Н/С/В** — возможная регрессия до проверки, не вероятность. **Код** — найдено на пине; **автор** — опубликованный узкий опыт (не независимый); **локально** — уже описанное наблюдение проекта; **н/д** — нет выделенного численного эффекта или части условий. Никаких новых сборок, замеров или независимого аппаратного прогона. Где пин исходного кода и проверенный бинарник различаются, цифра остаётся за указанным опытом, не за HEAD.

### Пины и обозначения источников

| Метка | Репозиторий / SHA кода, подробное наблюдение |
| --- | --- |
| D | [matheussvml/Metal-Arms-Recompiled @ 782354560c177fbccc4306b04dd25540c52fe1db](https://github.com/matheussvml/Metal-Arms-Recompiled/tree/782354560c177fbccc4306b04dd25540c52fe1db), проверяемый GPL-3.0-only scope; [host](../host-baseline.md) и [lock](../../tools/host-dependencies.lock.json) |
| NX / DK / UAM | [libnx @ 846b36ed45ee65afaafc683edc77cb115b58c689](https://github.com/switchbrew/libnx/tree/846b36ed45ee65afaafc683edc77cb115b58c689) ISC; [deko3d @ 373bfd43d8b2d805fa2eb7d406dbb823032df958](https://github.com/devkitPro/deko3d/tree/373bfd43d8b2d805fa2eb7d406dbb823032df958) Zlib; [uam @ 5a5afc2bae8b55409ab36ba45be63fcb73f68993](https://github.com/devkitPro/uam/tree/5a5afc2bae8b55409ab36ba45be63fcb73f68993) Zlib вне `mesa-imported/`, там пофайловая проверка |
| LM / AU | [StevensND/lm-nx @ 65e5a7175a1d170f522aa12cf35ae4913afbf524](gamecube-switch/projects/lm-nx.md), корневая MIT, адаптер/Plume и gitlinks отдельно; [encounter/aurora @ f77492f74b0a81895511220bafa6bdc7e8bb9734](https://github.com/encounter/aurora/tree/f77492f74b0a81895511220bafa6bdc7e8bb9734) MIT |
| MK / FZ / SSX | [digdat0/mkdd-nx @ 3fb1aa1b4f6e60a2ce978f7c4acb27e011be2b5b](gamecube-switch/projects/mkdd-nx.md), [Thaolia/FZeroGX-nx @ afa7facdc9706c3856bda2868e2c06e7472b82b9](gamecube-switch/projects/f-zero-gx-nx.md), [sBananz/SSXOnTourNX @ f2bdedfa2fec5c21b8783b2f6143f6770e01bc03](gamecube-switch/projects/ssx-on-tour-nx.md), корневые MIT, поддеревья отдельно |
| SR / SH / PSO | [Riders @ 51c2e8d4a6bb89b6bc410e277d5aa639946510e1](gamecube-switch/projects/sonic-riders-nx.md), [Heroes @ 7e9885fd112222a0dbe1a1af94780f6aa82503b2](gamecube-switch/projects/sonic-heroes-nx.md), [PSOPlus @ 92f0f7df20b5eaf4e01e1c12366a177738f54ee0](gamecube-switch/projects/psoplus-nx.md), одна родственная линия, MPL-2.0 для проверяемых покрытых файлов, свои карты/игровые патчи исключены |
| MP / SFA | [MP2 @ c1141e1fbaaf177fb2b9328a1ec851b97da16f34](gamecube-switch/projects/metroid-prime-2-nx.md) корневая MIT; [SFA @ a881b16aa05f719b15ee18d880b873b8ab4fb343](gamecube-switch/projects/star-fox-adventures-nx.md) CC0-1.0 только права авторов, встроенные компоненты отдельно |
| FB / SCO / RS | [FBK @ df115af6a41d17709e89e0e713303d43b927366f](gamecube-switch/projects/falsebound-kingdom-nx.md), [Scooby @ 761b17f5b91905f290370342e81b5fcd0b8c2e36](gamecube-switch/projects/scooby-doo-no100f-nx.md), [Rebel Strike @ 13be7be04eaf404ce384ddb310b447a98ade35c3](gamecube-switch/projects/rebel-strike-nx.md), корневой текст GPLv3; вложенные части отдельно |
| RK / TT / MGS | [ROTK @ c2fd71abb8be9ed80600004890d18dc1a059fe35](gamecube-switch/projects/return-of-the-king-nx.md), [TTT @ c073f9612ca02db7757441f2f9a92251dbddff2c](gamecube-switch/projects/two-towers-nx.md), [MGSTTS @ b73beded9122745c3e8420bb3c375ca98ed4bbe9](gamecube-switch/projects/twin-snakes-nx.md); пофайловое происхождение (не общий допуск) |
| X360 | [Пины, файлы и авторские прогоны, Palaven/Lazarus/Dunwall/Dante/Blume/FNV и др.](cross-platform/splatterhouse-research.md#значимые-доноры-и-вес-результатов); [ссылки на конкретные реализации и гейты](cross-platform/transferable-techniques.md). Только метод или антипример, никакого источника runtime по умолчанию. |

Полный [реестр GameCube](gamecube-switch/sources.md), [карта охвата/поправок](gamecube-switch/coverage.md#deep-technical-audit), [150 ID X360 A–F](cross-platform/platform-specific-techniques.md#полная-карта-150-карточек-и10). Один репозиторий может содержать код с разными условиями; корневая лицензия не распространяется автоматически на игру, generated, patches, gitlinks и вложенные компоненты.

## Спроектировать заранее

<a id="mkb-a01"></a>
### MKB-A01 · Сборка · идентичность входа и результата

**Проблема → принцип.** Случайно совместимая ревизия даёт правдоподобный неверный runtime. Хешировать вход, схему секций, emitter, map, flags и итоговый объект; закрепить воспроизводимый manifest.

**Пин, место и эффект.** D `recomp/gen.py`, активный `main.c:load_dol_from_disc,setup_boot_info` ([сверка](../architecture-review.md)), `host.c:ppc_load_dol` отдельный helper; собственные `tools/host_baseline.py`, `tools/host-dependencies.lock.json`. Локально 30 pinned файлов/47 TUs в Win64, не A64. FB `full-runtime/prepare_rel.py`; XPT-M03 — Palaven `check_switch_build.py`, не FPS.

**Требования / предел.** Read-only диск, bounded FST/DOL, явные коды отказов, pinned actual toolchain, lazy fetch выключен при сборке; не требовать донорский checkout. **Права.** Свои host tools; D только локально по lock; иной донор не нужен.

**Metalcomp • цена/риск Н/Н.** Уже есть host gate; расширению нужен exact NRO/ELF/map manifest и контроль linked backend. **Проверка.** Отрицательные случаи wrong region/rev/hash, truncated/overlap; из чистого allowlist без reference; нативная архитектура readelf и reached gate отдельно.

<a id="mkb-a02"></a>
### MKB-A02 · AOT · покрытие и явный отказ

**Проблема → принцип.** Статически разрешённые функции не гарантируют реальный маршрут; хранить данные статического lowering/event независимо от reached targets, fail closed.

**Пин, место и эффект.** D `host.c:ppc_lookup,ppc_call_indirect,ppc_unimplemented,ppc_trap`; LM `docs/RECOMPILER.md` — middle entry; Gears `docs/codegen-crash-fixes.md` @ `8927255487e20810844203e63d2d6ec4eac3bff6` — split-tail. Correctness, FPS н/д.

**Требования / предел.** Проверить HLE/callback/tail/exception; диагностировать address, caller, LR/CTR, context, phase, artifact. Известно, что D `ppc_syscall` заглушен для предполагаемого SDK sync; её предположение ограничено достигнутым случаем. **Права.** D/GPL по lock; чужие адреса и exception patches не брать.

**Metalcomp • цена/риск С/В.** Сохранить direct table + разрешённый fallback в собственную таблицу; не превращать неизвестный адрес в успех/JIT. REL отдельно MKB-Q01. **Проверка.** Негативный callback/unknown/unaligned target, прямой/косвенный/tail trace, сравнение состояния и ordered writes; у каждого reached stop воспроизводимая сцена.

<a id="mkb-a03"></a>
### MKB-A03 · Guest ABI · Gekko и память

**Проблема → принцип.** Linux/Windows ABI и Gekko BE не взаимозаменяемы. Фиксировать guest widths, signed/unsigned доступы, aligned/unaligned, alias и порядок MMIO прежде native fast path.

**Пин, место и эффект.** D `ppc.h:ld16/ld32/ld64,st64,psq_l,psq_st,rotl32,cntlzw`; `sched.c:tb_now`. В donor audit воспроизведены MSVC-only intrinsic failures при A64 syntax, отдельная арифметическая asm-проба, не игровой проход. SR `runtime/include/ppc.h` — отдельный MEM1/locked contract.

**Требования / предел.** Нельзя принять выделенную D 32 MiB маску + tail padding за физические MEM1 или оставлять C alias/UB. CR/XER, FPSCR/rounding, PSQ/GQR, 64-bit MMIO чтение порядок явно, DMA/IRQ. **Права.** D GPL scope отдельно; переносимые helpers и synthetic vectors свои.

**Metalcomp • цена/риск В/В.** Зафиксировать ABI версию, не менять состояние игры. Позже сравнивать safe RAM пути только с доказанным адресным классом. **Проверка.** Host O0/O2 + независимые Gekko vectors + AArch64 artifact/run отдельно: edges, aliases, NaN/±0, saturation, carry и отпечаток RAM/MMIO.

<a id="mkb-a04"></a>
### MKB-A04 · Runtime · один владелец, scheduler и события

**Проблема → принцип.** Перевод guest fibers в независимые host threads меняет семантику. Разделить scheduler/clock/events и платформенную реализацию стека, не терять wake в ожидании.

**Пин, место и эффект.** D `sched.c:sched_poll,hle_OSCreateThread,hle_OSSleepThread,hle_OSWakeupThread` и `host.c:ppc_poll` (счётчик reset 1024). SCO `switch/runtime/horizon_tls.c` и retrace case: 2/5→8/8 loads, patrol 31,55→31,55 ms, author 1020/384/1331,2.

**Требования / предел.** Guest priority, alarms, reentrancy, IRQ mask и порядок callback; стеки отдельно, действительная core mask; не удалить polls до trace. **Права.** Сохранять семантику D с GPL scope; Horizon scheduler adapters независимые, NX/ISC.

**Metalcomp • цена/риск В/В.** Главный блокер A64, Windows fibers/Win32 waits заменить на контракт, а не на копию механизма. **Проверка.** Повтор sleep/wake, permit levels, nested IRQ, cancellation и lost wake schedule; long-wait watchdog и сравнение clock/callback trace.

<a id="mkb-a05"></a>
### MKB-A05 · Timing · несвязанные шкалы кадров

**Проблема → принцип.** Present, VI, sim и audio DMA разные наблюдения. Монотонная timebase, одинаковая скорость мира при разных cap, никаких «догоняющих» тиков вместо доказательства.

**Пин, место и эффект.** D `mmio.c:retrace_event,vi_start_retrace,ai_dma_event` (60000/1001, guest TB 40,5 MHz), `gx_d3d.cpp:present` (не проверяет HRESULT). MK `switch/prof_switch.c`, RTGP 60 screen против 37–59 unique (автор); SwitchWaker interpolation — отдельно.

**Требования / предел.** Latency input→new frame, duplicates, dropped, display mode/HOME clock delta; 30/60 deadlines отдельны от NTSC. **Права.** Свои counters/pacer, не заимствовать патчи tickrate/FG от игр.

**Metalcomp • цена/риск С/В.** Определить формат trace и acceptance заранее; измерять физический режим отдельно от desktop. **Проверка.** Длительный matched playback/игровой таймер, VI/AI/unique/present rates, фиксированные действия/коллизии/сохранение; cap и suspend независимо.

<a id="mkb-a06"></a>
### MKB-A06 · Диагностика · workload и совместимый baseline

**Проблема → принцип.** Измеритель и режим могут менять работу. Bounded trace + on-demand capture, fingerprint сцены и «функция реально сработала», один кандидат против сохранённого контроля.

**Пин, место и эффект.** MK `switch/prof_switch.c`, `tools/prof_report.py`; LM `docs/performance-history.md` — mallinfo около 10 ms, per-GX timers 2 ms (автор). XPT-M01/M02, Palaven `tools/switch_profile_report.py`, Lazarus `me2_ab_cycle.cpp:Me2AbTick`.

**Требования / предел.** Одна шкала CPU→GX→submit→GPU→display/I/O/AI, wall/scheduled/wait, не суммировать overlap. Clocks actual, mode, cache temperature, p95/p99, misses, latency, hits/fallback. **Права.** Свой формат и scripts, только аудируемые permissive tooling candidates.

**Metalcomp • цена/риск С/Н.** Спроектировать до NRO; Start/Stop/Mark/Save, requested/effective и restart-only labels. Дешёвые guards не удалять. **Проверка.** Синтетический trace с known ordering/drops; сравнить profiler-off/on; baseline replay fingerprint; A2 только при шуме/разной работе.

<a id="mkb-a07"></a>
### MKB-A07 · Память · инвентарь владения и пределов

**Проблема → принцип.** Virtual/mapped, resident и GPU memory не одно. Бюджетировать долгоживущие allocations, peak load, queues и child workers по владельцам/поколениям.

**Пин, место и эффект.** D `host.c:ppc_mem_init,ppc_lookup` (32 MiB mirror + 2 MiB tail; dense table FAST_WORDS), MK `switch/render_dk.c` rings, MP `docs/progress-log.md` Dawn Null дублировал около 270 MiB буферов; 1700/1950 MiB в разных сценах, не A/B.

**Требования / предел.** Раздельно MEM1/ARAM, code, stacks, transient assets, target/texture/upload/command/shader memory, pinned/live/retired, high-water vs total; guest limits не расширять host malloc. **Права.** Свой ledger; NX и DK APIs, исходный код пулов не обязателен.

**Metalcomp • цена/риск Н/С.** Не тащить произвольные чужие размеры, allocations/fence data с первого backend. **Проверка.** Synthetic overflow/fragmentation, холодный старт→игра→reload→выход, stalled GPU и high-water, cleanup audit.


## При создании Switch backend

<a id="mkb-g01"></a>
### MKB-G01 · GX · разделить декодер и бэкенд

**Проблема → принцип.** Точка соединения на typed GX state/draw/copy, не на D3D11 calls. Сначала один последовательный reference replay; типы без Windows/guest runtime зависимостей.

**Пин, место и эффект.** D `runtime/gx/gx_internal.h:GXVertex,gxb_draw,gxb_efb_copy`; `gx_fifo.c:run_one,run_commands`, `gx_d3d.cpp:gxb_draw_impl`. MK `runtime/gx.c,switch/render_dk.c` (автор same-course 1P handheld 1,5× GL42→deko53 screen; clocks н/д, это вся миграция, не seam gain). LM `docs/native-renderer.md` Aurora без Dawn-device.

**Требования / предел.** CP/VCD/VAT, indexed XF, BP masks, inline/display list, matrices, primitive topology/winding, render state; расход изменения формата или доступ к guest pointers через явный reader. **Права.** D по GPL scope; DK/Zlib, MK и LM/MIT только после пофайловой сверки; без copy CDevice.

**Metalcomp • цена/риск В/В.** Выбрать минимальный узел GX→deko; Aurora/Tint оценивать как альтернативный семантический слой, не обязательную зависимость. **Проверка.** Одни synthetic raw bytes → одинаковое decoded state/draw/copy; first real tape на своём входе; отсутствующие операции fail visibly.

<a id="mkb-g02"></a>
### MKB-G02 · GX · EFB, XFB, depth и PE как наблюдаемые эффекты

**Проблема → принцип.** RT→texture, CPU peek, CPU guest XFB, screen blit и IRQ не взаимозаменяемы. Реестр последних записей и consumers по диапазону/формату/поколению; publish PE и копию в соответствующей фазе.

**Пин, место и эффект.** D `gx_d3d.cpp:gxb_efb_copy,present`, `mmio.c:mmio_read32,mmio_read16`, `gx_fifo.c:post_pe,gx_poll_async,gx_sync`. Локально команда XFB с исходным прямоугольником 512×464, отдельный backbuffer readback и EFB texture 128×128; D3D staging не guest RAM. MK `switch/render_dk.c:xfb_blit`, FB `renderer_adapter.hpp`, корректность важнее FPS.

**Требования / предел.** Source/region/stride, clear order, pixel/depth format, quantization/filter/gamma, BE packing, overlapping ranges, stale cache; byte completion CPU decoder ≠ GPU fence. **Права.** D как evidence; реализовать точный NX synchronization policy самостоятельно поверх DK.

**Metalcomp • цена/риск В/В.** Снять наблюдателей перед оптимизациями. Windows возвращает 0 на CPU EFB peek и не записывает guest XFB; это пробел эталона, не контракт. **Проверка.** Синтетическое clear→draw→copy→sample и peek/read; depth/alpha/CPU-visible bytes, token/DONE order, write beyond 4 KiB, replay конкретного кадра.

<a id="mkb-g03"></a>
### MKB-G03 · Shader · структурный TEV и ключ состояния

**Проблема → принцип.** Убрать из program identity значения, которые корректно идут через uniforms/динамическое state; structural различия оставить. Считать отдельно program, pipeline recipe и запрос; не пропускать кадры при miss.

**Пин, место и эффект.** D `gx_d3d.cpp` generated HLSL/D3DCompile; SR `runtime/shaders/gx.frag`, MK `switch/tev_gen.c`, LM `LMNX-Deko3D/src/shader_cache.cpp`. XPT-G04/Dunwall `draw.cpp` — перерождение ключей depth bias, 3–7 FPS до фикса, нет isolated after.

**Требования / предел.** TEV combiner order, clamp + precision, alpha, indirect, fog/depth, texture/sampler, target/vertex layouts, bindings и shader stage. Dynamic bias лишь если deko и semantics позволяют. **Права.** D GPL evidence, UAM license split, чужой generated shader и Xenos key не подходят.

**Metalcomp • цена/риск В/В.** Собственный K/V contract для GLSL→DKSH или доказанный Aurora-bound вариант; первые фиксированные программы собирать отдельно. **Проверка.** Попарные state perturbations (layout vs uniform), target readback, depth/alpha/indirect and negative key tests; report cardinality/hits and key coverage.

<a id="mkb-g04"></a>
### MKB-G04 · Shader · безопасный холодный путь и кэш

**Проблема → принцип.** Distinguish recipe and compiler-specific binary; identity включает source/gen/compiler build/flags/driver contract/stage/layout. Invalid records отвергать, miss обслуживать корректной компиляцией или семантически полноценной базой.

**Пин, место и эффект.** LM `LMNX-Deko3D/src/shader_cache.cpp`: автор 6110 requests, 2028–2051 compiled entries, 772–778 s console preparation, warm read ~3,6 s; SFA `switch/tools`/компилятор-identity, DB merge ~32/~6 s removed (startup). MP `switch/deko/shader_translate.cpp` + Agon cold ~20 s freeze/515275 skipped draws (автор; дефект).

**Требования / предел.** UAM tool и ARM64 runtime lib различны; отдельный pinned build/library/link probe; bounded compiler queue/stack, atomic file, fail safe/corrupt, tests without PC seed. Foreground hitch telemetry не скрывать. **Права.** Никаких чужих DKSH/archives; source adapters только разрешённые file/third-party notices.

**Metalcomp • цена/риск С/С.** Решить формат и correctness fallback сейчас, mass prewarm/worker tuning MKB-B06 позже. **Проверка.** Fixed artifacts: cold/warm/corrupt/new area/cache read errors, counted misses/skips = 0 валидной приёмки, startup and frame metrics separately.

<a id="mkb-g05"></a>
### MKB-G05 · GPU memory · staging, fence retirement и lifetime

**Проблема → принцип.** Async GPU может читать данные после метода enqueue/submit. Record references и immutable uploads, bound slots, cache flush/barrier only around data ownership, retire after last fence.

**Пин, место и эффект.** DK `source/dk_queue.cpp`, libnx `svcGetInfo`; MK `switch/render_dk.c`; LM `LMNX-Deko3D/src/aurora_gpu.cpp` показывает сохраняемые refs, автор 4→32 slots 15,7→17,7 в раннем опыте без полного clock passport; XPT-T06 Palaven `UploadRing:Publish/HandOff`.

**Требования / предел.** Fence order, alignment/padding/cache-coherency, command memory + hardware channel отдельно, не глобальный wait every draw. Avoid resource cycles and ABA. Слоты/размеры не брать из доноров. **Права.** DK public API/Zlib, LM/Plume полифайловая проверка; свой allocator.

**Metalcomp • цена/риск С/В.** Сделать корректные базовые слоты при первом backend, увеличивать только при доказанном backlog/pressure. **Проверка.** Overrun/wrap under delayed fence, update/rebind old generation, EFB copy hazard, reset/stop/join, upload bytes + stall/fence age.

<a id="mkb-g06"></a>
### MKB-G06 · GX · текстуры и TLUT с поколениями

**Проблема → принцип.** Ключ адрес+частичный hash недостаточен при DMA/палитрах/копиях. Трекать image vs sampler, write ranges, mip, palette, render target and upload generations.

**Пин, место и эффект.** D `gx_tex.c:gx_decode_texture,gx_texture_size`, `gx_d3d.cpp:gxb_efb_copy` (валидация backing до 4096 bytes); SR `runtime/src/gx_texture.c`; MK PR45/46; FZ `src/platform/gx/gx_texture.c` NEON hash, isolated FPS н/д.

**Требования / предел.** Tiled BE/CI/TLUT/CMPR, alignment, actual sampler alias, dirty ranges from all writers incl EFB/DMA, resource hold MKB-G05. No prefix-only reuse or white substitution. **Права.** D GPL decoders conditional, own conformance fixtures; commodity API permissive under notices.

**Metalcomp • цена/риск С/В.** Первые caches корректные; packed format, SIMD, residency budget после pressure profile (MKB-B07). **Проверка.** Palette-only update; same address changed beyond first page; non-POT mip/wrap; CPU write then EFB alias then sample; compare decoded bytes/target readback.

<a id="mkb-g07"></a>
### MKB-G07 · Debug · trace, replay и честный oracle

**Проблема → принцип.** Последний чёрный кадр не объясняет первый разъезд. Capture адресуемых событий и минимальных ресурсов через несколько кадров без скрытого rewrite; compare first mismatching state/pixel.

**Пин, место и эффект.** RK `runtime/src/gx_dff.c`, commit `d1438267af8f4f801f71aad3daa2a16ad9b00d6b`, TT `gx_dff.c`; FB `gx_decoder_checkpoint.cpp`, `tests/restore_gx_fifo.cpp`. Код/исправления copy-clear; вне FPS. D `MA_GX_TRACE,MA_COPY_DUMP` — настоящее staging, ограниченный Windows oracle.

**Требования / предел.** Своя game capture local only; публикуемые fixtures synthetic; start cache/writes, previous EFB textures, CPU consumers, I/O metadata bounded. Изолированный rendering replay не доказывает игру. **Права.** Схема trace/fixtures свои; RK/TT provenance по файлу, no copy.

**Metalcomp • цена/риск С/Н.** Первый synthetic replay до штатного startup. D3D/dolphin для сравнения, но XFB/peek — независимая GC/векторная проверка. **Проверка.** Real checkpoint → replay two backends same event order, image thresholds/CRC and EFB bytes; error offset/first diff, capture off for rate.

<a id="mkb-g08"></a>
### MKB-G08 · Horizon · жизненный цикл окна, ввода и очередей

**Проблема → принцип.** Неправильный переход dock/sleep/exit ломает swapchain, callbacks или GCI. Сначала один owner каждого GPU/handle, stop accepting, drain/cancel, join, invalidate generations, recreate before resume.

**Пин, место и эффект.** D `gx_d3d.cpp:gxb_pump_messages,gx_frame_pump`, `hle_os.c:hle_PADRead,hle_PADControlMotor`; локально MC-07 Windows teardown stack read blend cache. Rogue Leader [отчёт](gamecube-switch/projects/rogue-leader-nx.md) vblank teardown; HayatoG [отчёт](gamecube-switch/projects/dusklight-hayatog.md) swapchain recreation crash, fixes не FPS.

**Требования / предел.** NX lifecycle events, real acquire/present errors, stop rumble, clock reset, outstanding DVD/card/audio completions; не join собственного worker. **Права.** Timeline алгоритм, свои adapters под NX/ISC; Windows bug/GL/Vulkan paths не портировать.

**Metalcomp • цена/риск С/В.** Первая рабочая сессия не проходит N07 без испытания lifecycle; не переписывать host baseline ради NX. **Проверка.** Ручные/скриптовые suspend/dock/reconnect, exit during copy/save, repeated launch; counters owner IDs/leaks/waits; no live profile destruction.

<a id="mkb-g09"></a>
### MKB-G09 · Audio/DVD/Card · корректный платформенный I/O

**Проблема → принцип.** Переносить интерфейс и наблюдаемый порядок, а не XAM/WinMM. Отдельно native DVD positional reads, callbacks и status; GCI commit+rollback; DSP/AI/PCM перед audio driver.

**Пин, место и эффект.** D `disc.c:disc_read`, `hle_dvd.c:hle_DVDReadAbsAsyncPrio`, `hle_card.c:hle_CARDWriteAsync`, `mmio.c:ai_dma_event`, `audio.c:audio_push_ai_dma`. Локально PCM32 kHz и profile read, но не persisted post-completion; TT original recompiled Bink, author movie/menu not gameplay FPS.

**Требования / предел.** Immutable source disk, alignment/bounds, correct transfer event deadlines/error/short read, DSP free ROM provenance vs original microcode local, resample at host boundary, async save result not queued success. **Права.** D GPL-only; Dolphin free DSP GPL-2.0-or-later exact pair verified, no console dump; NX/ISC. Original content and firmware remain excluded.

**Metalcomp • цена/риск В/В.** Реализация для NX назначается отдельно; normal Bink and game audio никогда не заменять mute/skip. Streaming changes MKB-B08. **Проверка.** Bounded DVD+FST and card fault tests, PCM/cadence/underrun, original FMV to gameplay; NATURAL mission progression and cold reload in isolated GCI.


## ARM64 runtime: только если совпадает механизм

<a id="mkb-r01"></a>
### MKB-R01 · Build · семантически нейтральный A57 baseline

**Проблема → принцип.** Реальный linked ARM64 build и code patterns важнее «флаг включён». Разделить generated/runtime, сначала strict FP/no contraction, compare GCC/Clang, tuning vs ISA.

**Пин, место и эффект.** D `ppc.h` MSVC intrinsics, `host.c` baseline PE; MK `switch/CMakeLists.txt` generated −O2/runtime −O3; SSX в [отчёте](gamecube-switch/projects/ssx-on-tour-nx.md) сравнение GCC 15 / Clang 16: меньше spills у Clang не гарантировало более быстрый прогон; XPT-C01 Palaven `switch-devkitA64.cmake`.

**Требования / предел.** Cortex-A57 ARMv8 target; не требовать LSE/SVE; fixed-width, reproducible flags, stack/I-cache + linker map. Mixed compiler and ABI only with proof. **Права.** Своя build config, точечные библиотеки с notices.

**Metalcomp • цена/риск С/С.** Сначала gate P2/H02, не флаг в текущем Win64. Анализ O2/O3/Clang как отдельное сравнение. **Проверка.** ELF readelf/link/relocs, disasm hot blocks, identical instruction state/output, asm code-size/spills; paired actual frame proof позже.

<a id="mkb-r02"></a>
### MKB-R02 · Codegen · материализация register state по наблюдателям

**Проблема → принцип.** Уменьшать context loads/stores в доказанном hot region/local leaf, materialize GPR/FPR/CR/XER на exit/callback/poll/unknown.

**Пин, место и эффект.** D `recomp/gen.py` и `ppc.h:PPCContext,PPC_POLL`; MK `tools/gen_c.py`; Dante `patch_local_regs.py` @ `fad1e7e0202c98425a6dc6d267d22f06b53f47f2` автор пакет 38,2–38,3→44,3–45,8 FPS 1020/307, 10 s ≥500 draws, GPU почти без сдвига, resolution/EMC н/д; XPT-C03 также 4650 ложных слияний у U.

**Требования / предел.** Dynamic weight on own AOT, REF/MOD flow, named/indirect/tail/exception call sites, IRQ, state aliases and paired lanes independent. **Права.** Алгоритм, собственный pass D с теми же условиями D GPL; Xenon source не применять.

**Metalcomp • цена/риск В/В.** Только после flat guest-hot profile; по одному листу, нет глобального replacement pass. **Проверка.** Differential PPC state+ordered RAM/MMIO for same schedule; compare enabled coverage, spills/text and p95 on identical workload.

<a id="mkb-r03"></a>
### MKB-R03 · Codegen · условно быстрый indirect dispatch

**Проблема → принцип.** Hot monomorphic call можно направить на точный target под guard, сохраняя исходный общий lookup и side effects.

**Пин, место и эффект.** D `host.c:ppc_lookup,ppc_call_indirect`, уже dense word-address table, binary search outside. LM mid-function entry in `docs/RECOMPILER.md`; XPT-C04 U `tools/indirect_calls.py` @ `4618885d51af913d13ec39c08fdf6164107ed415`; isolated FPS н/д.

**Требования / предел.** Sort/table equivalence, executable exact entry generation, normalized physical alias, tail/partial/REL and unknown. Native cache is not function table widening. **Права.** Свои guards, D GPL code existing, no address tables from others.

**Metalcomp • цена/риск С/В.** Низкий приоритет, только если текущий lookup hot; REL probe independently Q01. **Проверка.** Target hit/miss histogram; wrong-generation/wrong-target tests; compare side effects and cost vs dense baseline no double lookup.

<a id="mkb-r04"></a>
### MKB-R04 · Codegen · доказанный RAM fast path

**Проблема → принцип.** Для known stack/SDA/RAM effective address заменить универсальную MMIO проверку более дешёвой, не доказывать память путём удаления проверок.

**Пин, место и эффект.** D `ppc.h:IS_MMIO,host_ptr,ld32,st32`; SSX [PORTING_PLAN и профили](gamecube-switch/projects/ssx-on-tour-nx.md) RAM-only stack/SDA 25,48→27,08 FPS автор, normal clocks named, actual readback/resolution n/d; blanket restrict almost unchanged. MK `tools/gen_c.py` FPR+MMIO census .text 51,1→44,8 MB, FPS н/д.

**Требования / предел.** Происхождение адреса, offset width/overflow/alias, interrupters, PAGE/MMIO boundary and access width; no unproven restrict. **Права.** Новый доказательный pass, не переносить keep-list другой игры.

**Metalcomp • цена/риск В/В.** Граница реальна, но частота таких accesses у D не снята. Оценивать instruction count and emitted code footprint. **Проверка.** First RAM/non-RAM diff, bytes and MMIO event order, hot checkpoint, separate code-size and actual A/B.

<a id="mkb-r05"></a>
### MKB-R05 · ARM64 · SIMD поверх эквивалентной математики

**Проблема → принцип.** BE load/pack, texture decode, stable matrix math, register copy можно ускорять после определения exact rounding/layout. NEON не замена Gekko GQR/PSQ или strict FP.

**Пин, место и эффект.** FB `full-runtime/fb_native_hle.cpp:PSMTXConcat` weighted ~18–21% core0 до, не saved time; PSO [progress](gamecube-switch/projects/psoplus-nx.md) register-copy 6,44→1,32 мс/кадр в конкретном GX replay (только этот блок, не время кадра целиком). FZ `gx_texture.c` hash; XPT-C05 NoXblivion commit `140386f1b8bd0715f99c725875324eeb20b4e05f` fixes FP flicker, FPS н/д.

**Требования / предел.** Alignment, alias/ref order, numeric conformance (NaN/±0/saturation), cache pressure and sign; no global FP contraction. Compare scalar baseline. **Права.** Независимая NEON реализация; original matrix layout and donor vectors not copied.

**Metalcomp • цена/риск С/В.** Найти свой hot kernel и actual cost (GX CPU decode/animated matrices). Не портировать PC SIMD исходников Fang2. **Проверка.** Random synthetic BE/FP cases and captured local inputs, differential energy/quality/cadence, exact fallback and cost per call/event count.

<a id="mkb-r06"></a>
### MKB-R06 · ARM64 · fixed guest base register

**Проблема → принцип.** Дешевле загрузить guest base, но тратит host GPR и затрагивает context switch/host ABI. Условно пробовать после sampling.

**Пин, место и эффект.** SR `configure.py,--no-base-reg`, `runtime/include/ppc.h`: x28 на guest entry, −ffixed-x28; PSO/RK/TT одна lineage. Separate x28 FPS н/д, bundled d4ef43 также менял GQR/liveness.

**Требования / предел.** AAPCS64 and actual generated/build/inline assembly, every transition/context/host worker, no x28 assumption in device threads; spill/BT tests. **Права.** Источник SR MPL scope отдельный; использовать свой entry contract, без копии чужого runtime.

**Metalcomp • цена/риск С/В.** D сейчас глобальный `g_mem` и один guest owner; fixed reg не «первый день», только если base loads реально дорогие. **Проверка.** Fast/no-base builds same workload; all entries/returns, thread startup/suspend; A64 disasm ADRP/LDR, stack/spills and time.

<a id="mkb-r07"></a>
### MKB-R07 · ARM64 · модель TLS и реальная core mask

**Проблема → принцип.** Выбор compiler TLS и доступных core не переносится между окружениями. Начать с поддерживаемой модели; ускорять только измеренный hot TLS/worker.

**Пин, место и эффект.** SCO `switch/runtime/horizon_tls.c` автор ≈35 instructions/3 calls для emutls (срез, не FPS). MGS `docs` случай uam TLS Data Abort. NX `nx/include/switch/kernel/svc.h:InfoType_CoreMask`; XPT-T01 Lazarus 13–16→26–30 с audio move + 4 cores, не изолированная affinity.

**Требования / предел.** Main, foreign callbacks, worker entry/exit, GCC/Clang/newlib/libnx, supported init/unwind; core3 not assumed; respect availability and priority, don't write TPIDR without configured model. **Права.** NX/ISC API; change per-file snapshots SCO/GPL and MGS unspecified not drop-in.

**Metalcomp • цена/риск С/В.** Базовая проверка ABI обязательна; platform tuning отдельно от тайминга Gekko, оффлоад MKB-B05. **Проверка.** Cross-TU/thread accessed TLS values and uam call path, actual masks/readbacks/runnable times; negative unsupported affinity; correct third-core-only profile.


## После первого корректного игрового маршрута

<a id="mkb-p01"></a>
### MKB-P01 · QA · расширить реплей от титула до штатного прогресса

**Проблема → принцип.** Direct-level spawn не тестирует state, checkpoint persistence, AI и natural transition. Сценарии разделить на обычный маршрут и размеченный диагностический вход, сохранить input events и playfield.

**Пин, место и эффект.** D `hle_os.c:hle_Level_FindIndex,hle_BinkOpen,hle_Pad_SampleCallback`; местный `tools/host_qa.py`, проверка Hero Training + in-session checkpoint; forced 5/13/21 не полномасштабный pass. [TTT](gamecube-switch/projects/two-towers-nx.md) подтвердил movie/menu/select, не бой; [MGS](gamecube-switch/projects/twin-snakes-nx.md) PAL 50 Hz ≠ 19–20 present автор.

**Требования / предел.** WEDMmines01→WEDMmines02 без override, отдельная isolated GCI, checkpoint fall/death/reload, combat hit/AI, vehicle, multiplayer и normal Bink. Game-specific captures local. **Права.** Свои scripts; не брать донорские механизмы save selector или game addresses.

**Metalcomp • цена/риск С/Н.** Не смешивать QA-перезапуск с разрешением менять progress in live profile. Это качественный gate, не новая оптимизация. **Проверка.** First meaningful frame + witness target damage, identical action timings, mission save and actual restart, mark synthetic/override separately.

<a id="mkb-p02"></a>
### MKB-P02 · Pacing · 30/60 выбор без смены скорости мира

**Проблема → принцип.** Если реальный кадр нельзя держать, cap display и задержку на уровне presentation, но не пропускать обязательные copies/draw observations и не ускорять simulation.

**Пин, место и эффект.** D `mmio.c:retrace_event`, `gx_d3d.cpp:present`; [SwitchWaker](gamecube-switch/projects/switchwaker.md) 30 sim / 60 interpolated presents, не 60 unique; SSX author catch-up 17–20 FPS (не стабилизировало).

**Требования / предел.** Безусловное render skip не безопасно; EFB/PE dependencies, input response and sustained frametime. Без FG/LSFG в принятом throughput; actual analog clocks/replay. **Права.** Свой cap; чужие physics patches excluded.

**Metalcomp • цена/риск С/В.** Реальный 60 — цель, 30 — минимально проверенный stock режим, не повод изменить тайминг оригинала. Отложить quality/wide/interpolation. **Проверка.** Лог real-time world, input latency, AI/physics checkpoints, sub-frames/unique/present across 30 vs 60 and 59,94; p95,p99, over-deadline windows.

<a id="mkb-p03"></a>
### MKB-P03 · Shader · покрытие прогревом из своих маршрутов

**Проблема → принцип.** После правильного cold path собрать собственные recipes/synthetic fixed shaders и контролировать новые локации, не стартовать исследование с гигантского binary cache.

**Пин, место и эффект.** SR `tools/gen_shaders.py` a261117…/8db1dc60…: забытый key file оставил generic в релизе; TT `339f928ff241a4cb1fdfa9c78f1d40e40bce5e8d` console-recorded shaders, FPS н/д. SFA `switch/tools/ryujinx-save-tour.py` emulator coverage, не скорость Tegra.

**Требования / предел.** G04 format+fallback, user-owned gameplay route only; cap installation work/time/storage, exact binary identity, new area boot tests. This is coverage/latency, specialization GPU cost is B06. **Права.** Local generated keys/artifacts not public; independently emitted recipes/tooling.

**Metalcomp • цена/риск С/С.** Graze menu/first mission/movie/second scene via same QA script, no PC shader list as prerequisite. **Проверка.** Deliberate seed deletion, unsupported and unseen key count, warm/cold startup/tails in separate cohorts, no skipped draw benchmark.


## Только при подтверждённом bottleneck

<a id="mkb-b01"></a>
### MKB-B01 · CPU/GX · reuse стабильного prep и привязок

**Проблема → принцип.** Повторный decode/setup стоит даже при том же draw count; revalidate vertex/index/matrix/material/texture/descriptor generations и пропускать только эквивалентный вызов.

**Пин, место и эффект.** MK `runtime/gx.c`, `docs/OPTIMIZATION.md`: RTGP Classic replay автор 72→92% reuse, decode busy 60→38%, worst 5 s 188→283 new frames, clocks n/d. MP `dk_encoder.cpp` `2fd9ca7d2606eb271135d69158f122733863bdb0` map 19,5→23,2, 6542/36510 state calls skipped.

**Требования / предел.** Owned snapshot with read and write generations, per-state vs dirty bits, eviction before free, equality incl offsets/immediates, copy/query barriers. Don't confuse state bind with resource write; one-site start. **Права.** MK/MP root MIT candidate for generic utility only; algorithms fit better than copying draw path or object model.

**Metalcomp • цена/риск С/В.** D `gxb_draw_impl` already has `MA_NO_BATCH/MA_BATCH_CHECK`, compare existing aggregation before proposing redundant optimization. **Проверка.** Trace expected draw order + no incorrect hit, count decoded lists/binds/reused bytes and p95/p99; compare stale texture/matrix and EFB ordering.

<a id="mkb-b02"></a>
### MKB-B02 · GPU · переупаковка геометрии, batching и instancing

**Проблема → принцип.** Если CPU строит варианты простого примитива/объекта, перенести только эквивалентное расширение/instancing на GPU; меньше draws не обязательно быстрее.

**Пин, место и эффект.** MP map `80fe58474de9b38106993d62d684eb5f09514906`/`e847f6d32b60eed46cf99fae6d979a509d01c2cd`: 6400→800 CPU batch 23,9→18,8 FPS при GPU 37→6,4 ms; real GPU expansion 23,7→60 в 3 s map windows, actual clocks n/d. DK `include/deko3d.h:dkCmdBufDrawIndexed`.

**Требования / предел.** Visible eligible ordered geometry, per-instance transform/material, shader/target match, no grouping through EFB/destination/ordered alpha; GPU duty and CPU upload measured. **Права.** DK API; независимый batching/proof, не брать map geometry/Palaven static hooks.

**Metalcomp • цена/риск В/В.** Только после GPU/CPU-submission evidence в своих эффектах. Не обещать применимость к движку Fang или к gameplay. **Проверка.** Compare primitive/VS inputs and draw/copy order, strict image/readback & fallback for complex shape; CPU/GPU/tails both immediately.

<a id="mkb-b03"></a>
### MKB-B03 · Visibility · ранние консервативные отказы

**Проблема → принцип.** Убирать доказанную render-only работу до GX decode/CPU prep, а не скрывать draw после расчётов. Unknown visible; не менять world, AI, collision, scripts, physics.

**Пин, место и эффект.** PSO `runtime/src/gx_fifo.c:dl_offscreen`, `gx_dlcull.h` (`37c5f64af6e04508aaa15bf15c20d3cfb75545fd` / pinned `92f0f7df20b5eaf4e01e1c12366a177738f54ee0`) [досье](gamecube-switch/projects/psoplus-nx.md): VR Temple 817/1520 cullable-only list skips, 27,6→30,1, GP 35,4→18,3 ms (автор); exact all clocks/readbacks not logged. Lazarus `Answer` (XPT-G02) mixed Umbra package not same mechanism.

**Требования / предел.** Proven pure lists, bounds/view generation and expanded conservative frustum for shadows/reflections/cuts; moving doors, translucency, portals and visibility transition. **Права.** Independent implementation; don't copy PSO game addresses or UE3/Umbra.

**Metalcomp • цена/риск В/В.** В D пока не установлена игровая граница раньше FIFO; GX-level cull не экономит уже выполненную CPU подготовку. **Проверка.** Stable saved battle/camera orbit + movement/door/mission triggers; visibility side-effects, selected/eligible/rejected counts, content diff and actual prep/draw/GPU changes.

<a id="mkb-b04"></a>
### MKB-B04 · GPU · убрать лишь ненаблюдаемую копию или лишний проход

**Проблема → принцип.** Перенести или убрать EFB copy/readback/лишний pass, если точные consumers отсутствуют либо есть эквивалентная выдача с тем же precision/order.

**Пин, место и эффект.** LM `docs/performance-history.md` corrected two-target one-pass 34,4→23,8 GPU ms; cache-invalidate-only readback −3,8 ms GPU; MK `switch/render_dk.c` `e8b6ee9cae1675a31168583703f527037f71096a` direct 14,60 vs 16,56 ms with copy; SH `ae1acbaf4e3c6418136a78ffc8bd671e95b65d9f` six fake locks removable, real CPU-written remains. Авторские отдельные тесты, exact clocks not for all.

**Требования / предел.** Dependence G02, strict compatibility depth/alpha/quantization/copy+clear; specialized eligible present target, opt fallback. Grouped 15 copies 9,35→5,4 in MK not this isolated effect. **Права.** Own algorithm + DK, no Xenos resolve/download or stage disables.

**Metalcomp • цена/риск В/В.** Измерить EFB consumption in game first; D Windows omissions не доказательство отсутствия наблюдателя. **Проверка.** Trace reader/write/IRQ chain and captured pixels incl fog/translucency/CPU distortion; compare copy counts and real GPU timestamps (not queue idle).

<a id="mkb-b05"></a>
### MKB-B05 · CPU/waits · мелкие независимые jobs и bounded overlap

**Проблема → принцип.** Измерить handoff; offload только pure work with frozen input/ordered commit, keep fast local fallback for tiny jobs, cap queue/latency.

**Пин, место и эффект.** D `gx_fifo.c:gpu_drain,gpu_main,gx_retrace` already a worker; RS `docs/CONSOLE_RUNS.md` same 68 s 720p/16:9 Ralltiir CPU1785/GPU460: author native FIFO fast 32,4→37,8 avg, GFX 25,0→19,1 мс; n=1 per variant, not stock. XPT-T02 Palaven `Helper::Run` threshold 150 μs unisolated; LM extra overlap 41,96→43,65 + races (no-go).

**Требования / предел.** Core mask actual (R07), deterministic publish, retained resources G05, no shared ownership / unsafe IRQ callbacks. No arbitrary worker count or borrowed threshold. **Права.** Coarse queue skeleton own; DK/NX; no cross-guest mutex or mutable frame packets.

**Metalcomp • цена/риск В/В.** Former Windows byte completion not fence; first try one serial owner, then only profiled pure GX/texture/I/O prep. **Проверка.** End-to-end critical path + peak queue, delayed consumer and lost-wake stress, work/latency/texture same frames, compare serial vs requested/effective worker.

<a id="mkb-b06"></a>
### MKB-B06 · GPU · specialize горячие TEV variants

**Проблема → принцип.** При GPU bottleneck/key-frequency census replace expensive generic path with semantically equal compiled variants, keep bounded miss path MKB-G04.

**Пин, место и эффект.** SH `runtime/src/platform/switch/render_deko.c`, `docs/HISTORY.md`, commit `3020e9de4ed02fcf120243756c90a4558dda79d0`: 17 keys/31 743 requests, Seaside Hill 30→59,4, GPU 19,9→4,37 ms; author OLED handheld app 384, effective sys-clk n/d, not same cold state. SR `runtime/shaders/gx.frag`: dynamic indexing uam spills/miscompile.

**Требования / предел.** One independently verified key, bit/threshold tests (TEV rounding/clamp/order, alpha/depth), code memory + compiler time. Distinguish variants from cache prewarm P03. **Права.** Keep licenses D/UAM; no recipes or shader source patch imported by default.

**Metalcomp • цена/риск С/В.** Profile own draw/phase, not copy counts 17 or stage order; build fallback accurate, never replace rendered output with debug color. **Проверка.** Per-key hit/pixel cost, дизассемблирование или статистика ресурсов DKSH when available, cold/warm matched, diffuse/alpha/fog/shadows, misses with real fallback.

<a id="mkb-b07"></a>
### MKB-B07 · GPU · разрешение по фактической пиксельной нагрузке

**Проблема → принцип.** Internal EFB vs output/VI/HUD independent; after fixed-scale sweep DRS based on GPU busy with hysteresis/cooldown and sane min/max.

**Пин, место и эффект.** FZ EFB1 author stock 60 sampled courses vs EFB2 busy 35–47, exact readback n/d; SSX selected fixed 2→1,5 31,0→32,9; FB `v0.21` GPU-only DRS corrected no rerun, previous 0.20.0 1080p 2× MSAA 29,97, clocks n/d.

**Требования / предел.** Proof GPU-bound incl EFB clears/viewport/targets, GPU busy excluding fences & CPU. Wide/frustum and texture packs separate, EFB visible semantics. **Права.** Own scaler; no hardcoded clocks/quality from other games.

**Metalcomp • цена/риск С/В.** Fixed modes after parity and FPS desired; don't default lower resolution to sidestep current unknown CPU cost. **Проверка.** 1×/higher fixed at same route/clocks, p95 & quality, move/dock toggle, image compatibility/feedback, DRS under CPU-flat branch unchanged.

<a id="mkb-b08"></a>
### MKB-B08 · I/O · позиционное чтение, bounded prefetch и асинхронный commit

**Проблема → принцип.** При хвостах SD убрать useless calls/lock hold; read windows/positioned reads & selective sequential prefetch; ACK write only when result known.

**Пин, место и эффект.** D `disc.c:disc_read`, `hle_dvd.c:hle_DVDReadAbsAsyncPrio`, `hle_card.c:hle_CARDWriteAsync`. MK `docs/OPTIMIZATION.md` split read-window/file locks verified PC only. XPT-I01–I02 FNV range cache 18→46%, XMA tail 63,9→10,9 ms with differing windows, not FPS. Splatterhouse 89 734,4→1961,2 ms mount Ryubing changes confounded.

**Требования / предел.** DVD queue/completion order, EOF/bounds/read zero fill not silent success; bounded useful vs prefetched bytes, no ISO duplication, source in-place. Separate SD save allocation from IRQ semantics. **Права.** Own GC reader/cache; don't reuse Xbox pack formats or XAM semantics.

**Metalcomp • цена/риск С/В.** Current D file path/Profile already synchronous pieces; choose one measured contention point only after load/cadence capture. **Проверка.** Verify exact byte order, callbacks/short read/cancel & GCI restart after interrupted write, compare cold/warm tail and PCM stalls at matched route.

<a id="mkb-b09"></a>
### MKB-B09 · Audio · buffer and wake measured before latency change

**Проблема → принцип.** Underrun may be upstream starvation; observe DMA/mixer producer and audout consumer separately, tune bounded PCM depth or offload only where causal.

**Пин, место и эффект.** D `audio.c:audio_push_ai_dma,audio_thread,fill` + `mmio.c:ai_dma_event`; local MC-08 slowed both VI/AI in severe episode, one normal repeat not reproduced. XPT-I03 Palaven `switch_audio_system.cpp:StartOutput/RetryUnappended`, reported mixer CPU −23–24%, separate FPS n/d.

**Требования / предел.** Source 32 kHz/stereo, drift/overrun/underrun, decoder/DVD/Bink sync, applet/suspend. Audio queue latency or affinity changes not free. **Права.** NX audio APIs with ISC notices, D GPL/DSP inventory; don't use XMA/Wwise parameters.

**Metalcomp • цена/риск С/В.** First diagnosis of issue on owned route before touch buffer; keep gameplay/audio timing. **Проверка.** Known-good PCM DMA fixture and long timeline, capacity/late recovery and invalid output; actual audible continuity where authorized, not nonzero PCM alone.

<a id="mkb-b10"></a>
### MKB-B10 · CPU · PGO/LTO/layout on training and holdout

**Проблема → принцип.** Broad optimizer only when hot CPU work proved; separate profiles, coverage metadata, exclude stale CFG, compare flags and code layout independently.

**Пин, место и эффект.** LM `tools/build_game_switch.py,platforms/switch/pgo_switch.cpp`: 54-min/214 profiles, bedroom ~26,5→29,4 avg grouped with LTO, low 21,5; 1020/460,8/1331,2 handheld report. SSX PGO 28,95→31,04 FPS separate case; F3NX XPT-C02 PGO+LTO+HOT_IN_PLACE grouped, historical pure diff unconfirmed.

**Требования / предел.** Exact compiler/emitter/input/flags and same work; own profile/holdout incl loading, movies, combat; CFI/tail/IRQ correctness; warning on missing profiles hard. **Права.** Own profile and tools or individually vetted generic pieces; no gcda/objects from donors.

**Metalcomp • цена/риск С/С.** After gameplay and CPU profile, not prerequisite for P2/H02. Compare image size, I-cache and startup as well. **Проверка.** A/O2 or reference vs PGO vs LTO staged; one holdout for negative, stale profile rejection, exact receipt + p95/p99 and frames.

<a id="mkb-b11"></a>
### MKB-B11 · GPU/RAM · upload residency и snapshots

**Проблема → принцип.** Передавать только реально прочитанные dirty slices, не снимок всего GX/MEM1; lifetime+descriptor revisions preserved. Reuse/EFB-resident when matching semantics.

**Пин, место и эффект.** LM `docs/performance-history.md` author dirty-page snapshot 1,68 MB→378 KiB/frame, 2,10→1,39 ms, foyer 17,9→19,2 without full clocks. FB `renderer_adapter.hpp` no-mip only when nonmip sampler; XPT-G06 Palaven texture mip 4096 KiB/frame default no isolated FPS.

**Требования / предел.** G05/G06, all writer ranges/generations, no stale cached EFB/DMA, hot/cold eviction, queue/backpressure and actual RAM bandwidth. No quality silently sacrificed. **Права.** Own policy; API-level DK code or vetted permissive utilities only.

**Metalcomp • цена/риск С/В.** Implement iff measured decoder snapshot copies, GPU uploads or residency bottleneck; existing D decode→D3D allocations not equivalent to NX. **Проверка.** Reuse hit+miss/dirty bytes/sizes, overrun/guest alias, texture identical check; actual CPU/GPU time and resident peak not cumulative requested bytes.


## Нужно доисследовать, не считать реализованным

<a id="mkb-q01"></a>
### MKB-Q01 · AOT · найти реальную потребность в Loader.rel

**Проблема → принцип.** Наличие REL на диске не доказывает его загрузку. История DVD extent reads → link/unlink and executable entry evidence; при reach отдельный deterministic AOT map, no JIT.

**Пин, место и эффект.** D `disc.c:disc_read`, `host.c:ppc_lookup` и [host source-observed limits](../host-baseline.md#source-observed-limits-to-compare-against-runtime): REL v3 1048 B, executable 716 B, BSS 4 B. [Позднейшая проверка](../architecture-review.md) не нашла пересечения в 19 логах HLE. Достижимость в целом открыта. FB `prepare_rel.py,rel_runtime.cpp`, SH 18 REL and long relocation correction in pinned report.

**Требования / предел.** Relocation width/range, imports/addends/section bounds, host pointers not module IDs, generation after relink, explicit unsupported stop. One missing route != dead module proof. **Права.** Game module/output only from local authorized own ISO; FB GPL scope not reuse default.

**Metalcomp • цена/риск С/В.** High-value narrow trace before implementing loader; when proof absent label unresolved, not no-go for all D. **Проверка.** Trace FST/MST reads incl real completion/transport/restart, log module lifecycle & target exact; fixtures synthetic relocation overflow/late callback.

<a id="mkb-q02"></a>
### MKB-Q02 · FMV · найти общий stall до замены аудио/декодера

**Проблема → принцип.** Когда VI и AI падают одновременно, PC Bink symptom сам не устанавливает причину. Разложить scheduler/GX wait/DVD latency/decode/music DMA на общей шкале с p95 tails.

**Пин, место и эффект.** D `hle_os.c:hle_BinkOpen`, `mmio.c:retrace_event,ai_dma_event`, `sched.c:sched_poll`; local MC-08 not reproduced once, missing cause. TT recompiled original Bink; [Party Board THP](gamecube-switch/projects/mario-party-4-nx.md) 37/45→60 only THP intro/menu with core1, not equivalent.

**Требования / предел.** Original path, actual film duration, CPU scheduled vs wait, route/audio output separate; diagnostic cap not verification, no use of protected music or asset dumps. **Права.** Keep authorized user-owned disc content local, no codec sourcing or third-party ROM transfer.

**Metalcomp • цена/риск С/С.** Don't choose Bink replacement/offload in advance, repeat capture only if bug occurs and PC evidence remains useful. **Проверка.** One bounded normal playback & transition+sound, timestamp first divergence, no blind time-scale change or multi-second duplicate trace unless necessary.

<a id="mkb-q03"></a>
### MKB-Q03 · Toolchain · независимый probe UAM/embedded ABI

**Проблема → принцип.** deko3d не компилирует GLSL. Нужно доказать конкретный ARM64 uam library/link identity и интеграцию либо минимальный другой корректный compile contract, не превращать пример backend в обязательную зависимость.

**Пин, место и эффект.** UAM `LICENSE`/ `mesa-imported/`, DK `include/deko3d.h`; LM native shader adapter uses Tint/uam, MK direct TEV GLSL/uam. Scrapcomp audit [donor notes](../donor-audit.md) `tools/uam/build.py,uam_bridge.cpp` uses isolated ABI; NV2A code doesn't apply. FP/GLSL compatibility and Metalcomp runtime library build not verified.

**Требования / предел.** Collision of C symbols/TLS, actual link and exported entry, compiler options/cache UUID, stack budget / bounds and mismatch; desktop compiler not proof A64. **Права.** UAM component audit (zlib outside mesa, inside by actual headers); direct choose unit not foreign patched fork.

**Metalcomp • цена/риск С/В.** Decision after minimal shader fixture; score cost proof vs Aurora/Tint alternate, no full backend-first build. **Проверка.** Tiny synthetic vertex/fragment DKSH cold/warm/miss on approved target later; compiler logs/runtime identity and bad shader errors, no mandatory PC seed.

<a id="mkb-q04"></a>
### MKB-Q04 · Engine · поиск безопасной точки high-level замены

**Проблема → принцип.** Engine-level direct draw/pose hooks могут убрать prep раньше FIFO, но путь D не даёт их автоматически. Сначала найти свою точку через адресную provenance, prove arguments/side effects/branch users.

**Пин, место и эффект.** D `recomp/gen.py` / `host.c:ppc_lookup`; XPT-G01 Palaven `me3_static_base.cpp:FirstDiffKind` author group ~6,8 ms incl helper, not Fang; XPT-C03 and [FNV validator](cross-platform/splatterhouse-research.md#значимые-доноры-и-вес-результатов) show coverage ≠ FPS.

**Требования / предел.** Verified exact function identity, fragments and callers, not proprietary Fang source; read/write/refcount/animation interactions, gating original fallback, at least two own scene types. **Права.** Independent implementation only; no proprietary headers/structures/tables/addresses from source leak or Xbox routes.

**Metalcomp • цена/риск В/В.** Optional late research if CPU before FIFO is measured and GX-only fixes cannot solve it. Don't promise hook exists. **Проверка.** Shadow execution/diff first mismatch ordered writes+draw packets, verify no change collision/AI/particles/physics/inventory, count pass hit and full measured work.


## Несовместимо: не применять

<a id="mkb-x01"></a>
### MKB-X01 · Guest · импорты ReXGlue/reNut/XboxRecomp и неподходящий GPU

**Проблема → принцип.** Не переносить способ исполнения другой платформы; только abstractions про callbacks, traces, queues.

**Пин, место и эффект.** X360 U `xboxkrnl_io.cpp,xevent.cpp`; Z `VdInitializeEngines` known stop; [классы E/F](cross-platform/platform-specific-techniques.md). D `ppc.h,mmio.c,gx_fifo.c` Gekko/GX; Xbox Original NV2A/x86 вне Route D.

**Требования / предел.** XEX/TU, VMX128/PCR, WinNT/XAM waits, PM4/Xenos EDRAM/XMA и NV2A не компоненты GX. **Права.** No source imports regardless root licence for this route; algorithms separate where contract proven.

**Metalcomp • цена/риск —/В.** Запрещено подменять PPC/GX ради готовых оптимизаций; E резерв по собственным gates, не параллель. **Проверка.** Manifest rejects wrong guest/generated APIs and dependency closure; no Xbox-specific symbols/addresses.

<a id="mkb-x02"></a>
### MKB-X02 · Guest · on-device translation/JIT/interpreter как обход

**Проблема → принцип.** Готовый frame из on-device loader не доказывает desktop AOT contract.

**Пин, место и эффект.** [Harry Potter](gamecube-switch/projects/harry-potter-gc-recomp-nx.md) `ba3aae49cb44396427da8c01fbc60b5dda57ac1a` libnx JIT pages; [Cachalote](gamecube-switch/projects/cachalote.md) `15372b1d99ba5f78ff8945cce2736df2e0cf5184` on-device ahead-of-time cache; exact backend in anonymized tests n/d.

**Требования / предел.** PPC CPU native static must suffice; DSP interpreter separately audited and not fallback to emulated PPC. Exact card code not portable. **Права.** Inspect idea only; no code/assets import.

**Metalcomp • цена/риск —/В.** H02 must fail if unsupported route needs emulated guest CPU. No default CPU fallback. **Проверка.** Reached DOL/REL calls resolve native functions; audit target imports/startup/logs; negative unsupported branch exits.

<a id="mkb-x03"></a>
### MKB-X03 · Provenance · реконструированный Fang2/игровые байты не донор

**Проблема → принцип.** Публично видимый код не разрешение. Сравнить поведение/баги, не брать оригинальные файлы, source layout tables, binary or extracted assets.

**Пин, место и эффект.** [Аудит](../donor-audit.md) tvall43 R167 `cd35be0b3346ae35891d1fea33515135706aad54`, julian-perge `bd281e0b9d3b17ad76ae1bc2c728a159857b7c16`, RangerXT `ae8acae1fdd4ba4f0e35995a450130ff6932ee5b`; ARM64 macOS and x86 Win observed, licence blocker precedes optimisation.

**Требования / предел.** Different platforms/paths and lack of redistribution grant. Decompression/DSP signal paths have separate licenses; PC build assets excluded. **Права.** Independent implementation from authorized behavior/specs; no cherry-pick or source-derived copy, even if a dependency licence is permissive.

**Metalcomp • цена/риск —/В.** Preserve source receipts, local own inputs only. No project-wide licence adopted in research. **Проверка.** Candidate lock provenance, git diff forbidden files/keys/assets/SDK/generated/NRO, rights gate before public use.

<a id="mkb-x04"></a>
### MKB-X04 · Renderer · desktop wrappers не целевая зависимость

**Проблема → принцип.** D3D11 reference or GL/NVK comparison can adjudicate a claim, cannot become NX mandatory/fallback backend; layered bridge only if deko device and measured value.

**Пин, место и эффект.** [Семейства](gamecube-switch/architecture-comparison.md): [Dusklight](gamecube-switch/projects/dusklight-souldbminerr.md) `83813840443154811bd50c383cbe6da247071282` Vulkan, [Melee](gamecube-switch/projects/melee-nx.md) old 55,4 NVK not current deko; LM no Dawn-device, MP Dawn Null (not Vulkan device), D `gx_d3d.cpp:gxb_init` creates D3D11.

**Требования / предел.** D3D semantics include producer limitations not suitable as backend spec. Xbox/GL fixed functions not GX protocol. Separate CUA/emulator/desktop diagnostics from primary hardware path. **Права.** APIs references; no DxVK/Vulkan/GL payload in NX; adapter files acquire actual licence if considered.

**Metalcomp • цена/риск —/В.** Strict deko3d target; retain existing standalone Windows, no host rewrite or reverse dependency. **Проверка.** ELF symbol/import inspection, runtime backend prove deko commands from actual game, reject any fallthrough.

<a id="mkb-x05"></a>
### MKB-X05 · Correctness · не выдавать вырезание поведения за «ускорение»

**Проблема → принцип.** Дефект, завышенная частота или смена нагрузки не оптимизация. Wrong/fewer game states, skipped missing shaders/CPU EFB, forced mission, synthetic fill, OC or interpolated display don't count.

**Пин, место и эффект.** MP Agon 515275 skipped draws; [SSX failed](gamecube-switch/projects/ssx-on-tour-nx.md) cull terrain erased snow and catch-up 17–20. Splatterhouse [NX probe](cross-platform/splatterhouse-research.md#фактические-результаты-самого-splatterhouse) 4 synthetic clears/exit 0 but game draw absent.

**Требования / предел.** Diagnostics must be isolated/tagged; no release benefit claims until parity restored. Cut-render-only experiments can reveal bottleneck separate from acceptance. **Права.** No copied fallbacks/hacks or bypassed assets.

**Metalcomp • цена/риск —/В.** Explicit requested/effective state, agreed stock conditions; emulator useful for functional checks only. **Проверка.** Restore identical correctness/workload, own hardware rates; reach all relevant effects/playability before comparison.
