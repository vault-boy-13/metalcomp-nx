# Mario Party 4 · PartyBoard-NX

[Yirr777/PartyBoard-NX](https://github.com/Yirr777/PartyBoard-NX) · [закреплённое дерево 66088c34e285e887b93f6181c0b6f83361f9fe74](https://github.com/Yirr777/PartyBoard-NX/tree/66088c34e285e887b93f6181c0b6f83361f9fe74) · [CSS-12](https://css101.ru/mario-party-4-switch-partyboard-port/)

**Статус:** Целевой source/исторический срез проверен; не сборка и не полное построчное ревью.
 Использовано исходное локальное подмножество (58 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и GPU

Decompilation GMPE01/GMPP01 через Party Board → native C/C++ ARM64; configure.py остаётся для исторического matching build, Switch вход CMake + devkitA64/build.sh и LLVM/SDL adapter. Замена platform SDK, card/file/audio/input; Aurora Dawn/Vulkan/NVK (наследует build packaging из Strikers), а не deko3d. Bundled pipeline DB и Dawn DB с console keys, без переноса чужих game assets. REL isolation script проверяет TLS и small-data state перед повторным выбором игрового режима; ARM64 workaround для emulator CHKFEAT, а не аппаратный speed fix. [README.md](https://github.com/Yirr777/PartyBoard-NX/blob/66088c34e285e887b93f6181c0b6f83361f9fe74/README.md#L12-L61) [CMakeLists.txt](https://github.com/Yirr777/PartyBoard-NX/blob/66088c34e285e887b93f6181c0b6f83361f9fe74/CMakeLists.txt) [tools/switch/build.sh](https://github.com/Yirr777/PartyBoard-NX/blob/66088c34e285e887b93f6181c0b6f83361f9fe74/tools/switch/build.sh) [tools/switch/package.sh](https://github.com/Yirr777/PartyBoard-NX/blob/66088c34e285e887b93f6181c0b6f83361f9fe74/tools/switch/package.sh#L16-L22) [platforms/switch/rel_isolate.sh](https://github.com/Yirr777/PartyBoard-NX/blob/66088c34e285e887b93f6181c0b6f83361f9fe74/platforms/switch/rel_isolate.sh) [platforms/switch/patch_chkfeat.py](https://github.com/Yirr777/PartyBoard-NX/blob/66088c34e285e887b93f6181c0b6f83361f9fe74/platforms/switch/patch_chkfeat.py#L1-L13)

## Эволюция и область чисел

- [723ee4937b71](https://github.com/Yirr777/PartyBoard-NX/commit/723ee4937b71ad13d1ea046e7195751d11653142) v0.2.0: 16:9, сохранённый shader cache, экран вне seed может hitch, загрузка новой сцены до ~0,5 с. CSS-12 относится к preview (18/61 мини-игр по старому срезу, ~60 без полной readback).
- [40141e4ec9e2](https://github.com/Yirr777/PartyBoard-NX/commit/40141e4ec9e22cc0db50a9ed0f562f267feeb132), [v0.4.0](https://github.com/Yirr777/PartyBoard-NX/releases/tag/v0.4.0): THP movies на core1, их intro/mode select, по автору, 37/45→60. Не ускорение всей платы/мини-игр. Auto shadows 4× dock/1× handheld и HD textures dock. [8282f9dba8b3](https://github.com/Yirr777/PartyBoard-NX/commit/8282f9dba8b3b6fc6e13f16b70fabf28a68e208f) mode/handheld GPU 460,8 официальный профиль, не 307,2. Release v0.3.0 одна full party 60, не все 61.
- [b452412c22aa](https://github.com/Yirr777/PartyBoard-NX/commit/b452412c22aa5240eeff31d390b0a9f9474938a6) raw sprite animation устранён roulette crash, не FPS. Нет отдельного проверенного LTO/PGO/NEON выигрыша в отчёте. [README.md](https://github.com/Yirr777/PartyBoard-NX/blob/66088c34e285e887b93f6181c0b6f83361f9fe74/README.md#L18-L49)

Metalcomp: movie decode thread — полезный изолированный паттерн, но THP не Bink, и выбирать priority/CPU budget надо по своей SD/I/O и audio очереди. Vulkan/NVK cache переносить нельзя, шейдерные рецепты и сборочные guard подходы применимы.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 4 tags, 14 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 14 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [66088c34e285](https://github.com/Yirr777/PartyBoard-NX/commit/66088c34e285e887b93f6181c0b6f83361f9fe74)

</details>

- [Issues](https://github.com/Yirr777/PartyBoard-NX/issues): 1/1 видимых заголовков; [PR](https://github.com/Yirr777/PartyBoard-NX/pulls): 0/0; открыты тексты 1/1 выбранных обсуждений по технической релевантности. [Releases](https://github.com/Yirr777/PartyBoard-NX/releases): 4 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.

<details><summary>Обсуждения, для которых открыт текст</summary>

- [issue #1](https://github.com/Yirr777/PartyBoard-NX/issues/1): Request.

</details>

- Для 7 из 7 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [8282f9dba8b3](https://github.com/Yirr777/PartyBoard-NX/commit/8282f9dba8b3b6fc6e13f16b70fabf28a68e208f): extern/sdl3on2/src/s3_switch_pad.c, include/port/settings.h, platforms/switch/nx_init.c, platforms/switch/nx_platform.h, src/port/portmain.cpp, src/port/settings.cpp, src/port/ui/graphics_tuner.cpp (выборка).
- [723ee4937b71](https://github.com/Yirr777/PartyBoard-NX/commit/723ee4937b71ad13d1ea046e7195751d11653142): README.md, docs/port-notes.md, include/port/settings.h, include/port/widescreen.h, platforms/switch/nx_init.c, platforms/switch/nx_platform.h, src/REL/m432Dll/main.c (выборка).

[Карта охвата и методика](../coverage.md).
