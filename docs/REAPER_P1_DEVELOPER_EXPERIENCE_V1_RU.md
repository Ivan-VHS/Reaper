# Reaper P1 — авторский опыт, форматтер, IntelliSense и обучение

**Status:** implementation contract; existing formatter and language service are the baseline, full semantic IDE parity remains incomplete.

## 1. Цель

Писать Reaper должно быть быстро, спокойно и предсказуемо. IDE не должна создавать собственную грамматику и не должна запускать код ради completion. CLI, formatter, LSP, DAP и Studio потребляют одни language contracts.

## 2. Умный форматтер

Текущий `reaper.formatter.format_document` — намеренно узкий formatter: lexer-aware indentation, trailing whitespace, final newline, 2 MiB cap и 128 уровней вложенности. Он не является AST pretty-printer и не должен рекламироваться как таковой.

Целевой formatter должен работать в три безопасных этапа:

1. **Parse:** выбранный syntax profile, токены, comments/trivia, AST и ограниченный recovery.
2. **Format:** структурные правила отступов, пробелов, переносов, пустых строк и скобок. Никакого переупорядочивания выражений и скрытого рефакторинга.
3. **Verify:** повторный parse, сравнение canonical AST/semantic fingerprint и проверка сохранения comments/string payload.

Обязательные требования:

- idempotence: `format(format(source)) == format(source)`;
- semantic preservation: AST до/после эквивалентны, кроме разрешённых trivia;
- точное сохранение строк, комментариев, шаблонных/raw фрагментов и embedded DSL;
- стабильные правила для переносов pipeline `::`, вызовов, коллекций и вложенных блоков;
- локальные edits для форматирования выделенного диапазона, где поддерживается;
- явная политика LF/CRLF и финального newline;
- bounded source size/nesting/time; ошибки formatter не портят исходный документ;
- dry-run/check mode и diff preview перед массовым форматированием.

Нельзя сортировать импорты или переписывать имена по умолчанию. Это отдельные opt-in refactorings с собственными preview и тестами.

## 3. IntelliSense и язык-сервис

Существующий `LanguageService` уже даёт локальное completion, syntax-aware aliases, parser/type diagnostics, hover help через diagnostic catalog, открытые-buffer symbols, definition/references и ограниченный rename. Часть навигации остаётся lexical; cross-file semantic resolution и AST-safe refactoring не следует считать завершёнными.

Следующая версия строится на snapshot model:

- document URI + monotonically increasing version;
- cancellable analysis job, публикация только если version всё ещё актуальна;
- immutable syntax/typed snapshots;
- resolver-backed symbol identity;
- bounded workspace index открытых/разрешённых файлов;
- SourceMap с LSP UTF-16 projection.

Функции P1:

| Функция | Целевое поведение |
|---|---|
| Completion | типизированные члены, подходящие аргументы, локальные symbols, доступные module exports |
| Hover | тип, сигнатура, эффекты, документация, ссылка на определение |
| Signature help | параметры, default/label metadata и текущий аргумент |
| Definition/references | переходы по binding identity, а не совпадению текста |
| Rename | AST-aware edits по всем разрешённым reference sites; конфликт имён проверяется до применения |
| Diagnostics | те же IDs, spans, related locations и fix-its, что в CLI |
| Inlay hints | выведенные типы и effects только при уверенном анализе |
| Code actions | применимые fix-its, импорт/типовые подсказки, без запуска кода |
| Semantic tokens | один legend и canonical symbol/type data для всех профилей |

Анализ не должен читать произвольные файлы, сеть или запускать пользовательский код. Workspace discovery ограничен выбранным workspace, разрешёнными корнями и ресурсным бюджетом.

## 4. Учебная система

Обучение встроено в документацию, подсказки и runnable examples, а не в обязательный runtime модуль. Каждый урок содержит объяснение, минимальный пример, expected output, задачу, подсказку и negative example.

Путь:
1. значения, `make`, `emit`;
2. `craft`, параметры, `yield`;
3. списки, `map/keep/fold`, оператор `::`;
4. `when/otherwise`, `each`, `loop while`;
5. модули и экспорты;
6. ошибки, `Option/Result`, pattern matching;
7. типы, effects, ресурсы и потоки;
8. compiler/IR/backend для желающих углубиться.

Урок не должен вводить зарезервированную конструкцию как будто она работает. В примерах указывается профиль исполнения: reference runtime, VM или конкретный native subset.

## 5. Критерии качества P1

- Новый человек может проверить и запустить первый файл одной командой.
- Каждый пример из beginner path проходит check/run на заявленном reference backend.
- Форматирование сохраняет семантику и является idempotent.
- LSP не публикует устаревшие диагностики после изменения документа.
- Rename не меняет строковые литералы, comments или другие одноимённые, но несвязанные symbols.
- Completion/hover не выдумывают типы для `Any`.
- Документация точно маркирует supported/partial/specified/planned.
