# CACHALOTE · универсальный on-device AOT loader

[Olmectron/cachalote](https://github.com/Olmectron/cachalote) · [закреплённое дерево 15372b1d99ba5f78ff8945cce2736df2e0cf5184](https://github.com/Olmectron/cachalote/tree/15372b1d99ba5f78ff8945cce2736df2e0cf5184)

**Статус:** Пограничная технология / эксперимент: не маршруты desktop AOT Metalcomp.
 Использовано исходное локальное подмножество (17 текстовых файлов доступны; это размер выборки, а не число построчно прочитанных файлов).

Числа ниже принадлежат авторам/указанным тестерам, если явно не сказано иначе. Повторных запусков Switch в рамках этого аудита нет.

## Архитектура и уточнение renderer

Публичная документация описывает перед стартом PPC→native код на самой Switch; заявлено 1–2 с обычно для GC/Wii, отдельное утверждение производителя, имена тестового корпуса и режим кэша не приложены. Это не PC-generated AOT Metalcomp. В закреплённом источнике **есть конкретный Switch 1 deko3d backend**: src/gx/paint_dk.cpp, deko3d headers и uam (Switch2 DRako/UAM2 отделены). Есть sibling OpenGL/EGL painter. Build script Switch 1 линкует и libdk/uam, и glad/EGL/glapi/nouveau: наличие реализации и линк подтверждены, выбранный renderer для каждого анонимного замера неизвестен. [switch/build.sh](https://github.com/Olmectron/cachalote/blob/15372b1d99ba5f78ff8945cce2736df2e0cf5184/switch/build.sh#L13-L20) [README.md](https://github.com/Olmectron/cachalote/blob/15372b1d99ba5f78ff8945cce2736df2e0cf5184/README.md#L1-L10) [README.md](https://github.com/Olmectron/cachalote/blob/15372b1d99ba5f78ff8945cce2736df2e0cf5184/README.md#L60-L66) [src/gx/paint_dk.cpp](https://github.com/Olmectron/cachalote/blob/15372b1d99ba5f78ff8945cce2736df2e0cf5184/src/gx/paint_dk.cpp#L1-L26) [src/gx/paint.cpp](https://github.com/Olmectron/cachalote/blob/15372b1d99ba5f78ff8945cce2736df2e0cf5184/src/gx/paint.cpp#L1-L18)

GX decoder/feeder отделяет CP token/end signalling от чтения verts/texture на другом ядре; packet ops ordered for draw/copy/peek, uniform diffs вместо целой копии (~1/3 painter time на авторском 1500 draws по комментарию, no isolated timing). EFB dependency учитывается in copies/peek; A64 write-zero/streaming cache path guarded, texture decode and upload lifetime tied to packet. GPU-late DRS на окнах по ~130 ms меняет размер только на full clear, не пытается лечить CPU lowering resolution. [src/gx/feeder.h](https://github.com/Olmectron/cachalote/blob/15372b1d99ba5f78ff8945cce2736df2e0cf5184/src/gx/feeder.h) [src/gx/paint.h](https://github.com/Olmectron/cachalote/blob/15372b1d99ba5f78ff8945cce2736df2e0cf5184/src/gx/paint.h#L55-L96) [src/gx/sizer.h](https://github.com/Olmectron/cachalote/blob/15372b1d99ba5f78ff8945cce2736df2e0cf5184/src/gx/sizer.h#L1-L67)

[78da0739b9b7](https://github.com/Olmectron/cachalote/commit/78da0739b9b78f183bb0a0dfe552aa31a6b845a5) заявляет меньшую CPU цену и faster code generation без изолированного числа; [66f585929bed](https://github.com/Olmectron/cachalote/commit/66f585929bed9752a2b963b084a7165ccbdc3bb0) drop late picture и core0 instrumentation, не гарантированное увеличение unique game frames. [15372b1d99ba](https://github.com/Olmectron/cachalote/commit/15372b1d99ba5f78ff8945cce2736df2e0cf5184) float endian/split wait, тут недостаточно сведений о release coverage и CPU translator. [docs/wiki/What-works.md](https://github.com/Olmectron/cachalote/blob/15372b1d99ba5f78ff8945cce2736df2e0cf5184/docs/wiki/What-works.md#L14-L31) авторский Switch handheld 1020/307/1331, 1×, для **неназванной** выборки GC/Wii обычно 60, CPU3–13 и GPU1–6, старт гонки 43–57; dock notes 2× не matched baseline. Нет результата Metal Arms, source build не запускали. Для проекта: полезны bounds/packet deltas/DRS и frame counters, универсальный loader не заменяет Route D.

## Проверенная публичная история

- Git: 1 advertised heads (1 с прочитанным commit record), 1 tags, 16 записей commit в общей выборке по refs, включая унаследованную историю. У закреплённого HEAD: 16 достижимых записей в выборке; shallow-граница на этом пути не обнаружена в выборке. Границ по всем refs: 0.

<details><summary>Объявленные ветки и вершины (совпадающие SHA сгруппированы)</summary>

- main: [15372b1d99ba](https://github.com/Olmectron/cachalote/commit/15372b1d99ba5f78ff8945cce2736df2e0cf5184)

</details>

- [Issues](https://github.com/Olmectron/cachalote/issues): 0/0 видимых заголовков; [PR](https://github.com/Olmectron/cachalote/pulls): 0/0; открыты тексты 0/0 выбранных обсуждений по технической релевантности. [Releases](https://github.com/Olmectron/cachalote/releases): 1 карточек, примечания прочитаны как авторские заявления; никакие релизные файлы не скачаны.
- Для 7 из 7 дополнительно подтверждены имена файлов из публичного commit view; 0 выбранных деревьев/пинов проверены отдельно. Это выборка diff, не чтение всех строк каждого коммита.

Выборка имён файлов для технических изменений, упомянутых выше:
- [15372b1d99ba](https://github.com/Olmectron/cachalote/commit/15372b1d99ba5f78ff8945cce2736df2e0cf5184): docs/design.md, docs/wiki/Keys.md, docs/wiki/Speed-and-response.md, pc/main.cpp, src/disc/disc.cpp, src/disc/parts.h, src/disc/wad.cpp (выборка).

[Карта охвата и методика](../coverage.md).
