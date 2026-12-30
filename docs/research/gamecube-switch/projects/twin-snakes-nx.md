# Metal Gear Solid: The Twin Snakes · MGSTTS-NX

[ramonDias07/MGSTTS-nx](https://github.com/ramonDias07/MGSTTS-nx) · [закреплённое дерево b73beded9122745c3e8420bb3c375ca98ed4bbe9](https://github.com/ramonDias07/MGSTTS-nx/tree/b73beded9122745c3e8420bb3c375ca98ed4bbe9)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (18 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и ABI

Два PAL GGSPA4, проверка SHA-1 DOL и mgso_pal.rel. Pinned upstream alphanu1 runtime + DolRecomp C (25 DOL / 278 REL chunks) или LLVM 19/20 (2287/21594 objects), ModernGekko ABI, strict link devkitA64/libnx, NRO. Объём generated около 300 MB C / ~2 GB LLVM, LLVM NRO ~229 MB, ThinLTO там явно выключен переменной. Platform-native GX/OS/DVD/AX/CARD/PAD and REL registration, retained code gameplay. Relocatable pointer tables and RTTI moved into .data.rel.ro because .rodata protected before NRO call. Это failure ABI, не же «быстрый LLVM». [docs/build.md](https://github.com/ramonDias07/MGSTTS-nx/blob/b73beded9122745c3e8420bb3c375ca98ed4bbe9/docs/build.md#L1-L20) [docs/build.md](https://github.com/ramonDias07/MGSTTS-nx/blob/b73beded9122745c3e8420bb3c375ca98ed4bbe9/docs/build.md#L46-L60) [docs/estado.md](https://github.com/ramonDias07/MGSTTS-nx/blob/b73beded9122745c3e8420bb3c375ca98ed4bbe9/docs/estado.md#L7-L10) [tools/build.py](https://github.com/ramonDias07/MGSTTS-nx/blob/b73beded9122745c3e8420bb3c375ca98ed4bbe9/tools/build.py#L77-L96) [tools/relro_archive.py](https://github.com/ramonDias07/MGSTTS-nx/blob/b73beded9122745c3e8420bb3c375ca98ed4bbe9/tools/relro_archive.py)

## GPU, стадия и отказы

GX front end from upstream GXRuntime, custom GX and TEV GLSL через LMNX-Deko3D/plume, uam; точные texture/alpha/water material пути ещё не выверены. Thread-local uam TPIDR_EL0 был null → Data Abort; безопасное static state в patch, не глобальная рекомендация отключать TLS. GX worker не потреблял команды frame 0, GX вернули на game thread. Audio stereo mix goes straight final output из-за исчерпанных mix buffers. C diagnostics phase: log ring 256 KB и low-priority drain; game core1, mixer/present core0, jobs core2. Нет эквивалентного FPS по каждой мере. [docs/estado.md](https://github.com/ramonDias07/MGSTTS-nx/blob/b73beded9122745c3e8420bb3c375ca98ed4bbe9/docs/estado.md#L12-L34) [docs/referencias.md](https://github.com/ramonDias07/MGSTTS-nx/blob/b73beded9122745c3e8420bb3c375ca98ed4bbe9/docs/referencias.md#L5-L23) [app/switch/CMakeLists.txt](https://github.com/ramonDias07/MGSTTS-nx/blob/b73beded9122745c3e8420bb3c375ca98ed4bbe9/app/switch/CMakeLists.txt#L67-L105)

[e47f63426648](https://github.com/ramonDias07/MGSTTS-nx/commit/e47f63426648cc68ca9a70a7cd64a4f5d79190be) initial WIP и [c8e9c2f990e9](https://github.com/ramonDias07/MGSTTS-nx/commit/c8e9c2f990e9f61bfca58e1baa041c9c9722e390) фото/статус LLVM; [00341d8d25b1](https://github.com/ramonDias07/MGSTTS-nx/commit/00341d8d25b1e2685feea76a030d75c43d8e7a26) более поздние кадры, не FPS A/B. [Авторский тред](https://gbatemp.net/threads/wip-metal-gear-solid-the-twin-snakes-for-nintendo-switch-mgstts-nx.686817/) ~19–20 presented FPS при 50 Hz PAL, README 22 Nov ~42% скорости и нет воды. Исторический frame 1145 stalled in sd_stream_pump; Eden ничего пригодного не показал. [README.md](https://github.com/ramonDias07/MGSTTS-nx/blob/b73beded9122745c3e8420bb3c375ca98ed4bbe9/README.md#L1-L7) [Upstream PR #13](https://github.com/alphanu1/msg-twinsnakes-recomp/pull/13) про SI semantics не доказательство правильного Switch backend. Для Metalcomp: тест guest ABI, relocations, interrupt/worker lifecycle и FX correctness до первого speed claim.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 0 tags, 7 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 7 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [b73beded9122](https://github.com/ramonDias07/MGSTTS-nx/commit/b73beded9122745c3e8420bb3c375ca98ed4bbe9)

</details>

- [Issues](https://github.com/ramonDias07/MGSTTS-nx/issues): 1/1 видимых заголовков; [PR](https://github.com/ramonDias07/MGSTTS-nx/pulls): 0/0; открыты тексты 1/1 выбранных обсуждений по технической релевантности. [Releases](https://github.com/ramonDias07/MGSTTS-nx/releases): 0 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #1](https://github.com/ramonDias07/MGSTTS-nx/issues/1): Not an Issue - Sincere Thanks.

</details>

- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [e47f63426648](https://github.com/ramonDias07/MGSTTS-nx/commit/e47f63426648cc68ca9a70a7cd64a4f5d79190be): CONTRIBUTORS.md, README.md.
- [c8e9c2f990e9](https://github.com/ramonDias07/MGSTTS-nx/commit/c8e9c2f990e9f61bfca58e1baa041c9c9722e390): README.md.

[Карта охвата и методика](../coverage.md).
