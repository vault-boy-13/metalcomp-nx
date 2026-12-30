# Mortal Kombat: Deception · MKDeception NX

[youlaX/mkdeception-nx](https://github.com/youlaX/mkdeception-nx) · [закреплённое дерево fda9ef724589aefe9517dbdd4cfd89160f40b197](https://github.com/youlaX/mkdeception-nx/tree/fda9ef724589aefe9517dbdd4cfd89160f40b197) · [CSS-06](https://css101.ru/mortal-kombat-deception-switch-gamecube-recomp/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (153 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Устройство

GQNE5D → WiiCompiled static PPC→C++ → native ARM64; собственный диск, generated private и web installer без игровой поставки. ResortCompiled-inspired platform loader и KartPadNX backend, deko3d. Source runtime split, cross-build/public products checked through CMake, артефакт от своей копии не public source. GX front end / pipeline shadows inherited, не независимый GL/WebGPU backend. DRS может снизить internal до 2× cap; deko3d shader/state path и native video/input/save отдельно. [README.md](https://github.com/youlaX/mkdeception-nx/blob/fda9ef724589aefe9517dbdd4cfd89160f40b197/README.md#L1-L36) [README.md](https://github.com/youlaX/mkdeception-nx/blob/fda9ef724589aefe9517dbdd4cfd89160f40b197/README.md#L70-L89) [source/port/runtime/CMakeLists.txt](https://github.com/youlaX/mkdeception-nx/blob/fda9ef724589aefe9517dbdd4cfd89160f40b197/source/port/runtime/CMakeLists.txt) [source/port/runtime/cmake/PublicProducts.cmake](https://github.com/youlaX/mkdeception-nx/blob/fda9ef724589aefe9517dbdd4cfd89160f40b197/source/port/runtime/cmake/PublicProducts.cmake)

## История и пробелы

Одна публичная ревизия [fda9ef724589](https://github.com/youlaX/mkdeception-nx/commit/fda9ef724589aefe9517dbdd4cfd89160f40b197) (версия 0.1.0 в документе, публичного GitHub release/tag нет). Это snapshot, а не наблюдение до/после применения DRS. В README заявлен недавний crash fix, проверенный **PC**, не переносить PASS на Switch; Konquest/Krypt/training/multiplayer не полностью tested. Узкое аппаратное измерение авторов: Arcade около 10 мин avg 59,8 при GPU 460,8 МГц, CPU/RAM названы stock, точных фактических readbacks и tail latency нет. Это не handheld 307,2. CSS-06 пересказывает данные, а не независимый run. [README.md](https://github.com/youlaX/mkdeception-nx/blob/fda9ef724589aefe9517dbdd4cfd89160f40b197/README.md#L19-L39) [issue #1](https://github.com/youlaX/mkdeception-nx/issues/1)

Нет проверенного отдельного A/B для LTO, PGO, register allocation, worker pinning, shader lifecycle и draw-count; местами только унаследованная реализация. Для Metalcomp полезен подход к разделению артефактов и runtime quality/clock readback; не переносить WGPU/Dawn wrappers если они не нужны нашему native deko backend.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 0 tags, 1 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 1 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [fda9ef724589](https://github.com/youlaX/mkdeception-nx/commit/fda9ef724589aefe9517dbdd4cfd89160f40b197)

</details>

- [Issues](https://github.com/youlaX/mkdeception-nx/issues): 1/1 видимых заголовков; [PR](https://github.com/youlaX/mkdeception-nx/pulls): 0/0; открыты тексты 1/1 выбранных обсуждений по технической релевантности. [Releases](https://github.com/youlaX/mkdeception-nx/releases): 0 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #1](https://github.com/youlaX/mkdeception-nx/issues/1): conquest.

</details>

- Для 1 из 1 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [fda9ef724589](https://github.com/youlaX/mkdeception-nx/commit/fda9ef724589aefe9517dbdd4cfd89160f40b197): NOTICE.md, README.md.

[Карта охвата и методика](../coverage.md).
