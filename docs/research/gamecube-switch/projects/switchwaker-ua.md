# The Wind Waker · SwitchWaker, форк rashevskyv

[rashevskyv/SwitchWaker](https://github.com/rashevskyv/SwitchWaker) · [закреплённое дерево 108051434f2f67437947e78015b3dd409be6e1c6](https://github.com/rashevskyv/SwitchWaker/tree/108051434f2f67437947e78015b3dd409be6e1c6)

**Статус:** Отдельный проект/ветка: результат родительского порта не дублируется и не приписывается форку.

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Что отличается

Source main/develop указывает на тот же 108051434f2f67437947e78015b3dd409be6e1c6, что у [основного SwitchWaker](switchwaker.md). Поэтому код декомпиляции, ARM64 Clang/devkitA64, Aurora, deko3d resource pipeline, TEV shader cache и CPU/GPU/lifetime выводы не считались вторым независимым результата. Локальный checkout намеренно не дублирован.

У форка есть уникальные advertised heads: feat/analog-camera, feat/file-mods и nro [85c6fcedf213](https://github.com/rashevskyv/SwitchWaker/commit/85c6fcedf213426ea5129f73398ee842a7b8d47e). Зафиксированы как отдельные метаданные/выпуск 1.0.3-ua.1, не измерение ускорения; NRO/образы не получали. Изменения камер/модов могут изменить нагрузку и игровой ввод, но matched performance/stock/OC и backend change для UA не опубликованы. Границы и проверка смежных коммитов перечислены ниже.

## Проверенная публичная история

- Git: 11 advertised heads (11 с прочитанным commit record), 18 tags, 897 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 513 достижимых записей в выборке; горизонт может быть урезан shallow. Границ по всем refs: 1.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- claude/fxaa-aniso-gamma: [d05014b27db8](https://github.com/rashevskyv/SwitchWaker/commit/d05014b27db8e90b5935d399bee99ee84a5a30f7)
- claude/ganon-mod: [dc2a174744e9](https://github.com/rashevskyv/SwitchWaker/commit/dc2a174744e96d56e2093421195b422f5740fe70)
- claude/mac-build-docs: [a77d42c6e4ee](https://github.com/rashevskyv/SwitchWaker/commit/a77d42c6e4ee81328ae27f1bf694a3aca754212f)
- debug-server: [71656e4d678e](https://github.com/rashevskyv/SwitchWaker/commit/71656e4d678e0c87fd4ff1f8e4ece7d4da4c1ec0)
- dev, main: [108051434f2f](https://github.com/rashevskyv/SwitchWaker/commit/108051434f2f67437947e78015b3dd409be6e1c6)
- feat/analog-camera: [34f245fb5740](https://github.com/rashevskyv/SwitchWaker/commit/34f245fb57405808559182ab6b2b7f423b7573e9)
- feat/file-mods: [d341ff39ceab](https://github.com/rashevskyv/SwitchWaker/commit/d341ff39ceab34ba36c294596debbaf8568bec41)
- feature/randomizer: [baa16a9e0407](https://github.com/rashevskyv/SwitchWaker/commit/baa16a9e0407551d614fdc23fa82a660f54a8768)
- nro: [85c6fcedf213](https://github.com/rashevskyv/SwitchWaker/commit/85c6fcedf213426ea5129f73398ee842a7b8d47e)
- study/randomizer: [9413dfc8c2b9](https://github.com/rashevskyv/SwitchWaker/commit/9413dfc8c2b96b667182cca8fb69b09c3e885e52)

</details>

- [Issues](https://github.com/rashevskyv/SwitchWaker/issues): 0/0 видимых заголовков; [PR](https://github.com/rashevskyv/SwitchWaker/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/rashevskyv/SwitchWaker/releases): 1 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 6 из 6 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

[Карта охвата и методика](../coverage.md).
