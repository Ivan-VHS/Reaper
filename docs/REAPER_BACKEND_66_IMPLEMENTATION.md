# Reaper: адаптация 66 инженерных правил backend/runtime

**Проект:** Ivan-VHS/Reaper  
**Назначение:** обязательное техническое задание для укрепления локального runtime, компилятора, сервисов разработчика и интеграционных адаптеров.  
**Статус:** implementation specification; это не отчёт о завершённой реализации.

## 1. Область применения и архитектурное решение

Reaper — локальный язык системного программирования и Windows Studio. Его основной контур состоит из языка \`.rpr\`, lexer/parser, reference runtime на Python, экспериментального native C17-контура, CLI/REPL, Studio, stdio LSP/DAP, локальных отчётов, системных профилей и внешних toolchain-адаптеров.

Поэтому эти 66 правил применяются к **runtime/backend-слою Reaper**, а не используются как повод добавлять веб-сервер, пользовательские HTTP API, облачные сессии, SQL-базу, CORS, публичные сокеты или кластер. Сетевые и распределённые механизмы внедряются только при появлении конкретного поддерживаемого сценария и отдельного versioned contract.

### Основные контуры ответственности

1. **Language core:** лексер, парсер, AST, семантические проверки, каноническая модель языка.
2. **Compiler core:** типизация, эффекты, HIR/MIR/LIR, верификация IR, lowering, генерация кода и ABI.
3. **Reference runtime:** вычисление программы, области видимости, квоты, ошибки, управление ресурсами и явные host effects.
4. **Native runtime and hardware adapters:** C17, MMIO descriptors, ABI, platform/HAL adapters; физический доступ остаётся за доверенным драйвером/host adapter.
5. **Developer services:** CLI, REPL, LSP, DAP, formatter, diagnostics и toolchain discovery.
6. **Studio and project state:** документы, профили сборки, настройки, отладочные сессии и безопасные файловые операции.
7. **Reports and governance:** JSON schemas, report envelope, local audit, security policy, CI и release evidence.

Python reference runtime остаётся compatibility oracle до тех пор, пока отдельный набор differential/conformance tests не подтвердит эквивалентность native backend для конкретного подмножества языка.


## 2. Требования интегрированы в Reaper System Core

66 backend/runtime-требований перенесены из линейного списка в шесть функциональных групп `.architecture/system-core.v1.json` и привязаны к владельцам подсистем: semantic core, compiler pipeline, runtime execution и developer services. Все ID, названия, технические формулировки и критерии приёмки сохранены. Статус каждой записи — `specified`: спецификация не считается доказательством реализации.

Для проверки текущей зрелости следует смотреть исходный код, conformance fixtures и тесты соответствующего модуля. Новое требование добавляется непосредственно в принадлежащую ему подсистему, а не в отдельный универсальный список.


## 3. Сопоставление с существующим фундаментом

Следующие элементы уже обнаружены в репозитории как код или документированные контракты; перед продвижением статуса требуется повторная проверка кода и тестов:

- \`reaper/transactions.py\` и \`tests/test_transactions.py\`: optimistic generation, snapshots, conflicts, rollback и миграционная модель состояния.
- \`reaper/audit.py\`: локальный JSONL hash chain, проверка последовательности и digest; это tamper-evidence, не подпись.
- \`reaper/lsp.py\`, \`reaper/dap.py\`: stdio protocol adapters; DAP read-only evaluate ограничивает выражения и глубину.
- Runtime quotas: steps, call depth, collections, text, heap estimate и open resources; heap estimate не является OS memory sandbox.
- \`tools/report_envelope.py\` и \`schemas/ivan-vhs.report.v1.schema.json\`: versioned JSON report envelope.
- \`include/reaper/hardware.h\`: проверяемый MMIO descriptor/adapter contract; не выполняет физическое отображение памяти.
- \`.architecture/resilience-policy.json\`: политика описана как \`contract_only\`; её поля не считаются доказательством runtime enforcement.
- \`SECURITY.md\` и \`security/beelzebul.v1.json\`: security scanning и governance catalog; автоматический скан не доказывает отсутствие уязвимостей.

## 4. Что не следует добавлять ради формального соответствия

Пока Reaper остаётся локальным инструментом, не внедрять без отдельного продуктового требования: публичный HTTP backend, SQL/NoSQL database, CORS, web sessions, JWT accounts, distributed queue/broker, cluster orchestration, sticky sessions, distributed tracing platform или горизонтальные health endpoints. Не добавлять парольное хранилище, если в продукте нет собственной account-системы. Не реализовывать реальный MMIO/IRQ/DMA без доверенного OS/HAL adapter, платформенного контракта и hardware qualification.

Применимость правила не отменяется: его локальный эквивалент должен быть закрыт в правильном контуре — например, bounded worker queue вместо distributed broker, operation_id вместо HTTP request_id, schema validation вместо database constraints, atomic file replacement вместо SQL transaction.

## 5. Очерёдность внедрения

**Этап A — контрактная основа:** единая error model; общие validators; versions для JSON/ABI/protocols; dependency boundaries; resource limits; source-aware diagnostics.

**Этап B — надёжные данные и операции:** atomic file writes; migrations/backups для persisted profiles; generation/version conflicts; path confinement; idempotent commands; audit redaction.

**Этап C — внешние процессы и отзывчивость:** timeout/cancellation/shutdown для subprocess и workers; bounded queues; strict framing; toolchain validation; cache invalidation; UI responsiveness.

**Этап D — безопасность:** capability checks на всех entry points; safe subprocess invocation; plugin isolation policy; secure defaults; secret scanning/redaction; native adapter boundary tests.

**Этап E — измеримость и выпуск:** benchmarks, operation IDs, phase timing, fuzz/differential tests, reproducible builds, release provenance, rollback drills и синхронизация документации.

Порядок внутри этапа можно менять только с указанием зависимости и риска. Не делать массовый rewrite до фиксации baseline и тестов.

## 6. Общие условия приёмки

- Все 66 пунктов получают статус \`implemented\`, \`partial\`, \`planned\` или \`not_applicable\` с кратким обоснованием и ссылкой на код/тест/схему.
- \`not_applicable\` допустим только для отсутствующей продуктовой поверхности и должен быть заменён корректным локальным эквивалентом там, где это нужно.
- Для каждого изменённого контракта добавляются позитивные, негативные и граничные тесты.
- Python reference semantics не меняются случайно; native C17 parity заявляется только для покрытого подмножества.
- Никакие новые capabilities не получают привилегии по умолчанию.
- Все долговременные операции ограничены ресурсами, отменяемы там, где это возможно, и не оставляют частичного corrupt state.
- Документация, feature registry и release notes не опережают реальное состояние кода.
- Финальный отчёт содержит список изменённых файлов, команды тестов, результаты, оставшиеся ограничения и точные commit/PR ссылки.

**Принцип:** внедрять не абстрактный веб-бэкенд, а надёжный backend Reaper — ядро компиляции и исполнения, локальные протоколы, адаптеры, состояние проекта и проверяемый жизненный цикл ресурсов.
