# Reaper UI/UX Builder v1

**Source language:** Reaper .rpr  
**Application:** applications/ui_ux_builder/  
**Semantic modules:** reaper/ui_ux_builder/  
**Desktop host adapter:** reaper/ui_ux_builder.py  
**Conformance:** applications/ui_ux_builder/checks.rpr, tests/test_ui_ux_builder.py

## Назначение

UI/UX Builder — визуальный конструктор интерфейсов с единым проектным форматом, редактируемым деревом компонентов, инспектором свойств, layout-планом и экспортом декларативного исходника Reaper. Семантика проекта, идентичность компонентов, допустимые свойства, адаптивные правила и проверка схемы принадлежат Reaper. Tk desktop host отвечает за пиксели, ввод, прокрутку и файловые диалоги.

Это не второй язык разметки и не второй parser. Экспортированный .rpr импортирует Reaper Builder domain и проверяет тот же проектный документ, который редактировался на холсте.

## Запуск

Из корня репозитория:

~~~sh
python -m reaper applications/ui_ux_builder/main.rpr
python -m reaper applications/ui_ux_builder/checks.rpr
python -m unittest tests.test_ui_ux_builder
~~~

Desktop: откройте **Внутренние продукты → UI/UX Builder** или используйте команду **UI/UX Builder** в палитре Ctrl+K. Проект сохраняется в *.uix.json. Экспорт .rpr создаёт декларативную программу, которая импортирует Reaper Builder domain, повторно валидирует дерево и получает layout plan.

## Проектная модель

Проект имеет versioned schema reaper.uiux.project.v1:

~~~text
[schema, project_id, title, viewport_width, viewport_height,
 revision, nodes, design_tokens, theme]
~~~

Узел:

~~~text
[id, parent_id, component, accessible_name, x, y, width, height,
 properties, binding, enabled]
~~~

Родитель обязан находиться в дереве раньше ребёнка. ID уникальны. Размеры, координаты, свойства, theme и binding ограничены и валидируются. Максимум — 256 узлов на проект. Удаление родителя запрещено, пока у него есть дочерние компоненты. Snapshot rollback сохраняет прежнее дерево, но создаёт новую ревизию.

## Реализованный вертикальный срез

Мышиный холст использует ту же Reaper project schema, а не отдельный формат из HTML/C-прототипа:

- Перетаскивание узла меняет только его логические координаты; операция фиксируется одной ревизией.
- Жёлтый уголок нижнего правого края включает resize. Размеры привязаны к сетке 8 px, если не отключить **Snap 8 px**.
- Для интерактивных компонентов сохраняется минимальная область 48×48 px; у Divider толщина остаётся не меньше 2 px.
- **Grid** управляет только видимостью сетки; **Snap 8 px** отдельно управляет округлением координат и размеров.
- Стрелки перемещают выбранный узел, Shift + стрелка — на четыре шага; Delete удаляет выбранный leaf-узел, Ctrl+Z/Ctrl+Y вызывают undo/redo.
- Escape отменяет незавершённый drag/resize без добавления записи в историю.
- Перемещение, изменение размера и клавиатурные операции проходят через тот же Reaper domain validator и history stack.


- **ReaperCore / ReaperAST:** канонический project/node record, проверка дерева, уникальных ID, родительских связей, ограничений и ревизий.
- **ReaperLayout:** logical-pixel placement plan, overflow reports, zoom bounds, snap contract и breakpoints 820/1280.
- **ReaperCompiler:** host exporter формирует .rpr, а Reaper повторно проверяет документ и выдаёт layout plan. Это declarative project compilation, не обещание AOT/JIT в машинный код.
- **ReaperTokens / ReaperTheme / ReaperMotion / ReaperTypography:** семантические темы, токены и motion budget; Reduce Motion имеет приоритет, Eco Visuals ограничивает длительность 80 ms.
- **ReaperPrimitives / ReaperInspector / ReaperCanvas / ReaperTreeList:** desktop host показывает компоненты на холсте, редактирует геометрию и accessible name, поддерживает выбор, перемещение, дублирование и удаление узлов.
- **ReaperA11yLint:** проверки accessible name, размеров touch targets и alt-текста изображений. Полное измерение контрастности и публикация OS accessibility tree остаются host gates.
- **ReaperSecurityUI / ReaperPlugin:** default-deny для незаявленных прав расширений и маскирование чувствительных полей.
- **ReaperDiff / ReaperPerf / ReaperUITest:** сравнение snapshot, ограничение количества узлов и Reaper-native conformance fixtures.

## Реестр 50 модулей и границы зрелости

Единый исполняемый реестр расположен в reaper/ui_ux_builder/registry.rpr. Он содержит все 50 имён из архитектуры. Поле maturity различает implemented, partial, policy_implemented, host_adapter_partial, host_adapter_required и planned. Регистрация не означает, что функция готова: collaboration transport, realtime subscriptions, shader compositor, rich-text editing, charts, media pipeline, full query cache и UX telemetry остаются отдельными задачами.

| Группа | Количество | Основные границы |
|---|---:|---|
| Core and compilation | 8 | проектная схема, AST records, layout policy, .rpr export |
| Canvas and UX | 8 | canvas/inspector host, wireframe and accessibility checks |
| Design system | 8 | themes, tokens, responsive and motion policy |
| Components | 9 | working primitives plus typed extension points |
| Data and sync | 7 | schema/binding/local project persistence; remote sync planned |
| Collaboration, tests and build | 10 | diff, quality gates, source export; collaboration planned |

## Безопасность и ограничения

Builder не загружает и не исполняет код плагинов. Для manifest admission проверяются локальный режим и точное совпадение запрошенных и одобренных capabilities. Создание компонента само по себе не выполняет действие. UI project JSON — данные, а не исполняемый код. Внешняя сеть, совместное редактирование, удалённые запросы, GPU shader effects и runtime event transport не имитируются.

Reaper semantic checks используют существующий reference runtime. Native C17 compiler/runtime, самостоятельный native compositor и production AOT/JIT backend в этой поставке не заявляются.

## Acceptance

- uiux_module_registry_valid() подтверждает ровно 50 уникальных модулей с разбиением 8/8/8/9/7/10.
- uiux_document_valid() отклоняет дубли ID, неизвестные компоненты, неверные размеры, неизвестных родителей, неверную тему и выход за лимит.
- Добавление, замена, удаление leaf-node и rollback меняют ревизию предсказуемо.
- Layout-план возвращает адаптивный класс и overflow для каждого видимого узла.
- Accessibility, plugin admission, motion policy и document diff проходят Reaper-native tests.
- Desktop host экспортирует исходник, который повторно валидируется через Reaper domain.
