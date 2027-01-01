# SOVEREIGN ECOSYSTEM ROADMAP
**Единый источник истины для портфеля Ivan‑VHS**  
**ID:** ivhs.sovereign-roadmap · **Version:** 2027.1 · **Effective:** 2027-01-01  
**Authority:** Ivan-VHS/Reaper · **Machine contract:** sovereign-roadmap.v1.json

> Одна дорожная карта. Тринадцать владельцев репозиториев. Семь фаз S0–S6 и 86 задач с явными зависимостями и критериями приёмки. Оркестрация на Reaper; реализация остаётся у владельца соответствующей системы.

**Состав портфеля 2027.1:** Reaper — 15 задач; Pytyliki — 5; OPlague — 5; VentuSample — 13; DAK — 9; Kaskad — 7; SAM — 6; Kungen — 7; Potreby — 6; DIND — 9; Noi — 5; Builder-UPT — 6; HopeYouRise — 7. Всего 100 задач. Их машинные ID, зависимости, статус и приёмка находятся в `sovereign-roadmap.v1.json`.

## 1. Полномочия и порядок изменений

Этот документ и sovereign-roadmap.v1.json — единственная портфельная дорожная карта. JSON является машинным источником идентификаторов задач, владельцев, зависимостей, статусов и критериев приёмки; Markdown — её читаемым представлением.

В каждом репозитории хранится сгенерированный локальный срез и машинная привязка к каноническому источнику. Локальный срез не может вводить собственную шкалу приоритетов, самостоятельные фазы или конкурирующий backlog. Изменение портфельного объёма, порядка, зависимостей и критериев начинается в Reaper; локальные представления обновляются из канонического источника.

Границы владения обязательны: Reaper — язык, компилятор, семантика и оркестрация; DAK — привилегированное состояние ОС; HopeYouRise — переиспользуемый игровой движок; Potreby — отдельная игра-клиент; VentuSample — единственный владелец аудиопроизводства; Kaskad — математические исследования. Общие стандарты не означают копирование подсистем во все репозитории.

**Точные имена:** язык — Reaper; операционная система — DAK.  
**Граница аудио:** DSP, DAW, генерация битов, sample packs и прочие модули аудиопроизводства принадлежат только VentuSample. Остальные проекты могут использовать версионированные аудиоартефакты или игровые audio-event контракты, но не создают собственную производственную аудиоподсистему.

## 2. Общие правила

1. **Сначала доказательства.** Документ, схема, README, макет или наличие исходного файла сами по себе не подтверждают работающую функцию.
2. **Один владелец границы.** У каждой задачи один главный репозиторий и явно указанные потребители. Не дублировать ядро ОС, движок, компилятор, renderer, media pipeline, audio pipeline или merge queue.
3. **Участие всех репозиториев.** Каждый портфельный цикл содержит реальную задачу для каждого из 13 репозиториев: код, контракт, адаптер, тест, evidence, CI, документация или релизная работа по его назначению. «Неприменимо» не является статусом завершения.
4. **Reaper координирует, не подменяет.** Reaper задаёт типизированные контракты, порядок и проверки; нативная реализация остаётся у владельца домена.
5. **Least privilege.** По умолчанию — dry-run и read-only. Сетевые операции, изменения файлов, установка, действия с устройствами, привилегированные операции DAK и публикация требуют отдельного capability grant и одобрения.
6. **Воспроизводимость.** Фиксировать refs, версии контрактов, toolchain и хеши артефактов. Потребитель указывает точный commit производителя, который он проверил.
7. **Нет молчаливого продвижения.** Новый статус возможен только при свежих доказательствах PASS на точном commit. Пропуск, неизвестность, устаревший run или отсутствующий артефакт блокируют переход.
8. **Обратимость.** Работать в отдельных ветках и reviewable PR. Не переписывать историю. Удаление, релиз, операции с драйверами и привилегированное развёртывание требуют плана восстановления.
9. **Зрелость указывается по области.** Host test не равен QEMU, QEMU не равен физическому железу, контракт не равен адаптеру, движок не равен запущенной игре.
10. **SVG asset floor.** Каждый SVG во всех 13 репозиториях должен иметь размер не менее 209920 байт (205 × 1024). XML/SVG обязан оставаться валидным; визуальный результат, доступность и функции сохраняются. Увеличение допускается только полезным содержимым, метаданными, символами или реальными вариантами — бессмысленное padding запрещено. Контрольный владелец — RPR-014; локальные работы — RPR/PYT/OPL/VS/DAK/KAS/SAM/KUNG/POT/DIND/NOI/BUPT/HYR-asset tasks.

## 3. Состояния и доказательства

Статусы задач: planned, ready, in_progress, blocked, verified, superseded. Для зрелости отдельного компонента используется unknown, если текущую реализацию или её качество нельзя подтвердить.

Цепочка продвижения: specified → implemented → compiled/built → unit-tested → integration-tested → target-verified → installable → released. Пропуск применимого этапа требует записанного объяснения и ограничения области.

Задача имеет статус verified только при наличии: ссылки на реализацию, свежих обязательных checks, точного commit SHA и результата/артефакта с хешем. Пустой CI не означает PASS. Ошибка превращается в конкретную диагностику, минимальное исправление, регрессионный тест и защитную проверку — без подавления исходной причины.


### SVG baseline audit (2027-01-01)

Git tree inventory found **701 SVG files**, of which **625 are below 209920 bytes** in the current branch snapshot. Per-repository baseline: Reaper 31/31 below; Pytyliki 0/30; OPlague 28/28; VentuSample 0/15; DAK 334/334; Kaskad 0/13; SAM 0/12; Kungen 112/112; Potreby 114/114; DIND 2/3; Noi 2/3; Builder-UPT 0/3; HopeYouRise 2/3. This is a byte-size inventory only; XML validity, rendering and accessibility still require dedicated checks. Remediation and non-regression are explicitly assigned to one task in every repository (RPR-015, PYT-005, OPL-005, VS-013, DAK-009, KAS-007, SAM-006, KUNG-007, POT-006, DIND-009, NOI-005, BUPT-006, HYR-007).

## 4. Единые фазы

### S0 — Инвентаризация, полномочия и консолидация
- Зафиксировать 13 репозиториев, default branches, исходные деревья, тесты, workflows, контракты, release targets и неизвестные зоны.
- Описать владельцев, producer/consumer связи и maturity evidence.
- Опубликовать канонический roadmap и schema в Reaper; добавить локальные срезы и binding-файлы во все репозитории.
- Добавить в Reaper детерминированную проверку задач, DAG-порядок, eligibility и правила продвижения с тестами.
- Удалить дублирующие портфельные roadmaps, общие implementation lists и generic release checklists после переноса уникальных требований в task IDs.
- Сохранить уникальные ADR, спецификации, security-модели, API-контракты, тестовые фикстуры, исходники, исследования/доказательства, учебные программы и GDD как подчинённые технические источники, а не самостоятельные дорожные карты.

**Выход:** все 13 репозиториев имеют владельца, binding и реальные задачи; старые документы перенесены или сохранены обоснованно; активных конкурирующих дорожных карт не осталось.

### S1 — Семантическое и инструментальное ядро Reaper
- Зафиксировать грамматику, единый AST и typed IR, source maps, diagnostics, Result/error semantics, module resolution и effect model.
- Согласовать reference interpreter и native C17 compiler/runtime с одной семантикой.
- Расширять parser, type-checking, invalid-input, fuzz, golden-IR, deterministic replay и backend conformance tests.
- Закрывать self-hosting, LSP/DAP, compiler и target gaps только при наличии исполняемых доказательств.
- Сохранять Python только как переходный compatibility host там, где он уже нужен; не объявлять его целевой production runtime.
- Выпустить версионированный task/evidence protocol для всех потребителей Reaper.

**Выход:** каждое стабильное обещание языка покрыто conformance-тестом; поддержка backend/target описана явно; parity измеряется, а не предполагается.

### S2 — Межрепозиторные контракты и безопасная автоматизация
- Создать версионированные контракты repo profile, task, dependency, acceptance, execution receipt и evidence bundle.
- Reaper проверяет уникальность ID, владельца, разрешённые статусы, DAG, циклы, переходы, свежесть доказательств и execution budget.
- Запускать только зарегистрированные adapters и allowlisted check IDs; по умолчанию dry-run/read-only.
- Для записи требовать чистую незащищённую topic branch, allowlisted paths, SHA-256 pin, лимиты patch/file/runtime/output, capability grant и audit receipt.
- SAM отвечает за PR eligibility, очередь, policy decisions и remote reconciliation; обязательные review/checks нельзя обходить.
- Подписанный multi-repository host adapter строить после тестирования key custody, branch rules, rollback и threat model.

**Выход:** детерминированное планирование; stale/missing evidence блокирует; protected branch недоступна для автоматической записи; каждое действие имеет receipt и recovery.

### S3 — Нативная система, железо и доказательства
**Владельцы: DAK, Pytyliki, OPlague, Builder-UPT.**

- **DAK:** развивать экспериментальный x86_64 boot/kernel, память и address spaces, процессы, scheduler, syscall/DABI64, capabilities, VFS, driver lifecycle, IPC/services и Mora в порядке зависимостей.
- **Pytyliki:** укрепить C11 read-only systems workbench, bounded readers/workloads, CPU/memory discovery, parser/layout evaluator и воспроизводимый ELF relocatable output для конкретных target profiles.
- **OPlague:** сохранить read-only device inventory и bounded INF/ZIP/package inspection; сделать compatibility evidence объяснимым; installation/removal/firmware — только через отдельное подтверждение и recovery.
- **Builder-UPT:** укрепить manifest validation, DAG planning, ограниченное выполнение процессов, receipts, artifact hashes, package verification и паритет desktop/CLI.

**Выход:** host fakes, QEMU, физическое железо и Windows device evidence разделены; claims соответствуют реально проверенной среде; policy-only не объявляется привилегированной реализацией.

### S4 — Исследовательские и производственные workbenches
**Владельцы: Kaskad, VentuSample, DIND, Noi, Kungen.**

- **Kaskad:** поддерживать корпус Vyunenko Theory K3, exact finite base-1000 arithmetic, определения, assumptions, theorem/proof obligations, независимые проверки, citation provenance и воспроизводимые эксперименты. Численные тесты не доказывают теорему.
- **VentuSample:** сделать детерминированную генерацию битов и sample packs, bounded PCM/WAV, DSP parity, сохранение проектов/presets, cohesive packs, mastering/export и offline desktop flow воспроизводимыми. Это единственный владелец модулей аудиопроизводства.
- **DIND:** brief → project → scene → storyboard → shot → typed job DAG → authorized render/provider → QC receipt → delivery. Не форкать audio tools VentuSample.
- **Noi:** завершить local-first video playback и visual look-development на native media kernel; изолировать FFmpeg, bounded decode/cache, LUT/lens catalogs, review UI и packaging. Не копировать editorial planning DIND и audio production VentuSample.
- **Kungen:** сделать authored karate handbook traceable, teachable, multilingual и safeguarding-aware; curricula, instructor guidance и external recognition evidence вести раздельно.

**Выход:** provenance, bounds, regression evidence и user-facing scope для каждого продукта; научные и продуктовые заявления не преувеличены.

### S5 — Игровой движок и отдельная игра-клиент
**Владельцы: HopeYouRise (engine), Potreby (game), DAK (OS integration), Reaper (policy contracts).**

- **HopeYouRise:** укрепить reusable C17 engine: deterministic fixed-step simulation, entity/world lifecycle, collision/physics, CPU reference renderer, resource/scene serialization, input/animation, replay и rollback primitives.
- **Potreby:** владеет бойцами, правилами, тактикой, аренами, presentation, progression, UX и релизами. Использует HopeYouRise как движок; game-specific logic не переносить в engine core.
- **DAK:** владеет game-session, input/render/service и Mora launcher integration; запись игры в каталоге не доказывает её реальный запуск.
- **Reaper:** проверяет gameplay/policy/asset/session contracts и deterministic conformance fixtures.
- Multiplayer/online/rollback networking открывать только после локального deterministic parity и security gate.

**Выход:** consuming build реально использует engine API; replay deterministic; native launch, graphics, audio и input maturity измеряются отдельно.

### S6 — Релизы, совместимость и внешняя проверка
- Каждый репозиторий публикует свою release readiness, compatibility matrix, SBOM/license/provenance, artifact hashes и migration notes.
- Запускать clean-environment builds для объявленных targets; воспроизводить release artifacts, где это возможно.
- Включить security, fuzz, resource bounds, accessibility, localization, performance и recovery evidence согласно риску продукта.
- Выпускать только компоненты с пройденным собственным gate; PASS одного репозитория не сертифицирует весь портфель.
- Независимые consumer/reviewer результаты отслеживать до закрытия findings.

**Выход:** воспроизводимый пакет и attestations; ограничения и неподдерживаемые targets опубликованы; нет критических блокеров семантики, ABI, безопасности, лицензий или потери данных.

## 5. Владельцы репозиториев и первый рабочий пакет

| Репозиторий | Каноническая роль | Первый пакет |
|---|---|---|
| Reaper | Язык, компилятор, семантика, .rpr governance и execution planner | 15 задач RPR-001–015: planner, language 0.3–1.0, semantic core/IR/VM parity, 66×5 catalogue, 48 quality gates, app suite и RIL ABI |
| Pytyliki | C11 processor/systems workbench | 5 задач PYT-001–005: hardware discovery, bounded readers, layout/ELF и provenance-backed measurements |
| OPlague | Windows device/driver evidence workbench | 5 задач OPL-001–005: PnP inventory, bounded INF/ZIP inspection, compatibility evidence и approval-gated mutation |
| VentuSample | Единственный владелец beat/sample generation, DSP и audio production | 13 задач VS-001–013: V7–V14, CRATE/MPC, synthesis, CINEFORGE packs, quality, sessions, VAS/VST3 и releases |
| DAK | Экспериментальная x86_64 ОС и Mora integration tree | 9 задач DAK-001–009: kernel/ABI, capabilities/services, Mora, mobile target, secure installer/recovery и source-linked maturity register |
| Kaskad | Vyunenko Theory K3 research corpus, Institute and book series | Formal proof obligations, exact computation, governance/independent review and reproducible book production (KAS-001–KAS-006) |
| SAM | GitHub delivery control plane | 6 задач SAM-001–006: fail-closed PR eligibility, signed/idempotent receipts, queue, guarded auto-merge и contract exchange |
| Kungen | Karate curriculum и methodology handbook | 7 задач KUNG-001–007: authored methodology, curriculum, safeguarding, publication, legal boundary и recognition contingency |
| Potreby | Fighting game, потребитель HopeYouRise | 6 задач POT-001–006: product scope, combat determinism, engine/DAK integration, renderer/assets и save/replay/modes |
| DIND | Reaper-native video/animation production | 9 задач DIND-001–009: editorial DAG, ingest/playback, compositing/render, provider execution, QC и VentuSample-only audio integration |
| Noi | Offline media player и visual look-development | 5 задач NOI-001–005: local playback, LUT/lens catalogs, bounded decode/recovery and offline review shell |
| Builder-UPT | Local build/release orchestration | 6 задач BUPT-001–006: manifests, DAG, bounded build runs, artifact/package receipts и HYR Studio/Zig release profile |
| HopeYouRise | Reusable C17 game engine, не отдельная игра | 7 задач HYR-001–007: public engine API, world/physics, CPU renderer, scenes/assets/input, replay и editor ABI |

## 6. Зависимости портфеля

\`\`\`
Reaper semantics + task/evidence contract
  ├─ Pytyliki → ELF/hardware evidence → DAK toolchain/system boundary
  │                                      ├─ Mora/services
  │                                      └─ OPlague inventory consumer
  ├─ Builder-UPT → reproducible build/artifact receipts
  ├─ SAM → PR evidence/guarded merge/reconciliation
  ├─ Kaskad → research provenance/reproducible computation
  ├─ VentuSample → deterministic audio assets/DSP/packs
  ├─ DIND → media-production DAG/render evidence
  ├─ Noi → local playback/visual review
  ├─ Kungen → curriculum/safeguarding/publication
  └─ HopeYouRise → engine contracts → Potreby consumer
                                         └─ DAK host/session integration
\`\`\`

Стрелки означают целевые contract dependencies, а не подтверждение наличия готового адаптера. Каждая связь имеет статус specified, implemented, integration-tested или verified в машинном реестре.

## 7. Механизм автоматической реализации в Reaper

В Reaper размещается sovereign_roadmap_engine.rpr и JSON-контракт. Engine выполняет детерминированное планирование с ограничениями:

1. Загружает версионированный roadmap snapshot и отклоняет неизвестную schema version.
2. Проверяет task IDs, owners, статусы, зависимости, циклы, acceptance fields и evidence requirements.
3. Вычисляет следующий ready batch в стабильном topological order, сохраняя справедливость портфеля — у каждого репозитория есть реальная задача в каждом цикле.
4. Формирует dry-run execution manifest: task ID, repo, pinned ref, capability, allowlisted adapter/check IDs, outputs, budget и rollback.
5. Принимает execution receipt только при совпадении task ID, source ref, contract version, result, checks, artifact hashes и времени.
6. Продвигает статус только при свежем PASS; failure/unknown не скрывает, а оставляет in_progress или blocked.
7. Передаёт side effects только отдельному аутентифицированному host adapter. Сам .rpr planner не имеет ambient GitHub, filesystem, device, network, installer или privileged DAK доступа.

**Текущая граница реализации:** в Reaper уже есть локальный .rpr evolution task agent с bounded snapshots, SHA-256-pinned whole-file proposals, dry-run по умолчанию, apply только на чистой non-main ветке, checks и compensating rollback. Но он ещё не является проверенным удалённым multi-repository host, OS sandbox или signed GitHub adapter. Поэтому S2 остаётся открытой до их реализации и тестирования. Нельзя называть текущий planner или локальный agent полностью автономной реализацией портфеля.

**Операторский цикл:** inspect → plan → apply-local (только allowlisted .rpr task + чистая topic branch + явное подтверждение) → verify → promote receipt. Apply-remote закрыт до прохождения S2.

## 8. Контракт приёмки

Каждая задача декларирует стабильный ID, одного владельца, contributors, фазу, точные входы/версии, dependencies, bounded outputs, implementation path, side-effect class, checks, target profile, artifact/evidence, rollback, status, last verified commit и CI receipt.

Verified допускается только на exact commit при PASS всех обязательных checks. Skipped checks, stale run, missing artifact, unsupported target, unbounded resources или отсутствие rollback блокируют продвижение.

## 9. Политика консолидации и удаления

Этот roadmap заменяет дубли портфельных roadmaps, generic next-10 forecasts, повторяющие друг друга evolution/automation backlogs и общие release checklists. Они удаляются только после переноса уникальных actionable requirements в канонические task IDs.

Сохраняются уникальные технические источники: language/API specifications, ADR, security threat models, architecture contracts, CI workflows, test fixtures, implementation code, feature-specific designs, research papers/proof obligations, Kungen curricula/safeguarding materials, Potreby GDD и asset workbooks, release records. Они являются доказательствами и доменными требованиями, а не отдельными портфельными дорожными картами.

Не удалять исходный код, тесты, рабочие спецификации или артефакты только потому, что имя файла содержит roadmap, plan или evolution. Удалённые дубликаты остаются восстанавливаемыми из истории Git; history rewrite запрещён.

## 10. Начальный порядок исполнения

| Порядок | ID | Владелец | Результат | Статус |
|---:|---|---|---|---|
| 1 | S0-REAPER-ENGINE | Reaper | roadmap schema, planner, dependency tests, dry-run receipt | in_progress |
| 2 | S0-PORTFOLIO-BINDINGS | Все 13 | локальные срезы и machine bindings | in_progress |
| 3 | S0-CONSOLIDATION | Каждый владелец | удаление generic duplicate docs после миграции | planned |
| 4 | S1-SEMANTIC-GATES | Reaper | grammar/IR/diagnostics/target gates | planned |
| 5 | S2-SIGNED-HOST | Reaper + SAM + owners | signed multi-repo host; до gate remote write запрещён | blocked |
| 6 | S3-OS-TOOLCHAIN | DAK + Pytyliki | DABI64, ELF и QEMU evidence | planned |
| 7 | S3-DEVICE-EVIDENCE | OPlague | bounded inventory/package evidence | planned |
| 8 | S3-DELIVERY-RECEIPTS | Builder-UPT + SAM | reproducible build/artifact и PR receipts | planned |
| 9 | S4-RESEARCH | Kaskad + Kungen | research/proof и curriculum evidence | planned |
| 10 | S4-MEDIA | VentuSample + DIND + Noi | отдельные production/playback pipelines | planned |
| 11 | S5-ENGINE-GAME | HopeYouRise + Potreby + DAK | deterministic engine и реальная integration | planned |
| 12 | S6-RELEASE | Все 13 | readiness и evidence-backed releases | planned |

Календарных обещаний нет. Этап стартует при готовых зависимостях и закрывается только по evidence.
