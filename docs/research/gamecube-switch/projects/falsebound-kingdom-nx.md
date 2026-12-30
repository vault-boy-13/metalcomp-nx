# Yu-Gi-Oh! The Falsebound Kingdom · FBK-NX

[bgabrielescobar/fbk-nx](https://github.com/bgabrielescobar/fbk-nx) · [закреплённое дерево df115af6a41d17709e89e0e713303d43b927366f](https://github.com/bgabrielescobar/fbk-nx/tree/df115af6a41d17709e89e0e713303d43b927366f)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (149 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура

GYFEA4 r0 → gc-recomp/gekko-recomp + dtk: US DOL и из архивов REL → C → native AArch64. prepare_rel кеширует по входным и выходным хешам; загрузчик REL вызывает скомпилированный код из встроенных модулей, отображает гостевые данные, события, OS and DMA отдельно. Starlet общий GX decoder/state, Switch renderer deko3d; PC GLES и deko-check simulated backend только контроль. Сборка game −O2, −ffp-contract=off/−fno-strict-aliasing; Switch build включает FB_SWITCH_LTO по умолчанию, без отдельного публичного PGO-counter результата. [README.md](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/README.md#L4-L38) [full-runtime/prepare_rel.py](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/full-runtime/prepare_rel.py#L153-L190) [full-runtime/rel_runtime.cpp](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/full-runtime/rel_runtime.cpp) [full-runtime/CMakeLists.txt](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/full-runtime/CMakeLists.txt#L90-L110) [scripts/build-full-switch.sh](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/scripts/build-full-switch.sh#L8-L14)

## Графика, память и оптимизации

В одной публичной native версии [df115af6a41d](https://github.com/bgabrielescobar/fbk-nx/commit/df115af6a41d17709e89e0e713303d43b927366f) есть несколько механизмов, отдельных исторических SHAs для них нет. Не путать историю 0.20.0→0.21.0 из README с видимой единственной Git-ревизией.

| Узел / код | Что доказано и чего нет |
|---|---|
| full-runtime/fb_native_hle.cpp, memory helpers | NEON матрицы (PSMTXConcat, inverse transpose, MTXScaleAdd) с BE read/write guards. Комментарии sampling ~18–21% core0 для Concat и ~5–6% для ScaleAdd — **вес до**, не доля экономии; SIMD требует проверок округления/alias и paired-single. [full-runtime/fb_native_hle.cpp](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/full-runtime/fb_native_hle.cpp#L1-L56) |
| prepare_gx, renderer adapter | Vertex/direct FIFO merge, EFB readback wrapper, кэш textures: strict validation vs once-per-frame, no-mip берёт base image, CMPR model и аппроксимация RGBA6 задокументированы. Rejected draw/copy в режиме совместимости логируется, но не доказывает правильный кадр; CPU-side instrumentation включает driver waits. [full-runtime/prepare_gx.py](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/full-runtime/prepare_gx.py#L58-L123) [full-runtime/renderer_adapter.hpp](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/full-runtime/renderer_adapter.hpp#L80-L126) [full-runtime/performance.hpp](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/full-runtime/performance.hpp) |
| program_pool, shader cache | Порт разделяет prewarm budget/max entries, compiled program и recipe; at runtime хранит checkpoint GX decoder, CP stream and EFB pending, bounded validation. Тесты restore decoder и FIFO, это воспроизводимость состояния, не выпуск save state. [full-runtime/program_pool.cpp](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/full-runtime/program_pool.cpp#L53-L84) [full-runtime/gx_decoder_checkpoint.cpp](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/full-runtime/gx_decoder_checkpoint.cpp) [tests/restore_gx_fifo.cpp](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/tests/restore_gx_fifo.cpp) |
| Dynamic resolution, THP | DRS уменьшает 3D внутреннее разрешение только при GPU-late; 0.21.0 исправила управление, **перепроверки на железе нет**. THP wrapper может сверять native decoder с guest. [README.md](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/README.md#L17-L27) [full-runtime/prepare_thp.py](https://github.com/bgabrielescobar/fbk-nx/blob/df115af6a41d17709e89e0e713303d43b927366f/full-runtime/prepare_thp.py) |

Авторский лог 0.20.0: 29,97 avg при 1080p internal и 2× MSAA, обычная скорость; Turbo x2 тяжёлые бои 14–20, не тот же target/нагрузка. Точные clocks не связаны с цитатой; V1/OLED лишь платформы проверок. Build test и renderer simulator не доказывают hardware performance. Metalcomp: независимый пример CPU SIMD, REL, dump-based validation и DRS по GPU, не повод брать executable memories или экспериментальные skip modes.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 0 tags, 1 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 1 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [df115af6a41d](https://github.com/bgabrielescobar/fbk-nx/commit/df115af6a41d17709e89e0e713303d43b927366f)

</details>

- [Issues](https://github.com/bgabrielescobar/fbk-nx/issues): 0/0 видимых заголовков; [PR](https://github.com/bgabrielescobar/fbk-nx/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/bgabrielescobar/fbk-nx/releases): 0 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 1 из 1 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [df115af6a41d](https://github.com/bgabrielescobar/fbk-nx/commit/df115af6a41d17709e89e0e713303d43b927366f): README.es.md, README.md, THIRD_PARTY.md.

[Карта охвата и методика](../coverage.md).
