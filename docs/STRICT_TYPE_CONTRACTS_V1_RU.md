# Reaper Strict Type Contracts v1

**Статус:** Reaper-native контрактная библиотека и C17 fixed-width boundary; интеграция со всем production compiler pipeline ещё не завершена.  
**Язык доменной логики:** Reaper (.rpr).  
**Нативный anchor:** C17.  
**Принцип:** несовместимые типы и эффекты отклоняются до dispatch; никакого усечения, неявной signedness-конверсии или скрытой выдачи полномочий.

## 1. Реализованные исходники

- selfhost/strict_contracts.rpr — Reaper-native strict contract engine.
- selfhost/strict_contracts_tests.rpr — положительные, отрицательные и граничные Reaper fixtures.
- include/reaper/strict_types_v1.h — C17 fixed-width integer ABI.
- src/strict_types_v1.c — bounds и checked cast без wrapping/truncation.
- tests/test_strict_types_v1.c — нативные регрессии.
- applications/lolo/domain.rpr, applications/pomni/domain.rpr, applications/omni/domain.rpr — явно типизированные новые доменные функции.
- .github/workflows/strict-type-contracts.yml — независимый CI-контур strict type tests.

## 2. Новый Reaper-native API

Все новые публичные функции в strict-контуре имеют явные параметрические и возвратные аннотации. Пример:

    export craft strict_type_unify(expected: list, actual: list, bindings: list) -> list {
        ...
    }

    export craft strict_contract_plan(signature: list, actual_types: list, granted_effects: list) -> list {
        ...
    }

Существующие untyped API не переименовываются и не ломаются. Строгие функции добавлены отдельными entry points.

### 2.1. Structural type identity

strict_type_equal(left, right) сравнивает:
- primitive descriptors;
- generic parameters и их bounds;
- вложенные generic applications;
- вложенные аргументы с сохранением порядка;
- ограниченные legacy TYPE_VAR/TYPE_APPLY descriptors.

strict_type_descriptor_valid(type, parameters) делегирует проверку базовой грамматике type-system и требует версионированный descriptor.

### 2.2. Generic unification

strict_type_unify(expected, actual, bindings):
- связывает generic-переменные с фактическими типами;
- рекурсивно проходит Option<T>, Result<T,E>, List<T>, Map<K,V> и другие generic descriptors, поддержанные type-system;
- проверяет Numeric/Copy/Eq/Ord/Display/Clone bounds через канонический type-system;
- отвергает повторное связывание одного T с разными конкретными типами;
- возвращает structured error вместо Any/coercion.

Результат — ["OK", bindings, ""] либо версионированная ошибка RPR-STRICT-xxxx.

### 2.3. Typed dispatch plan

strict_contract_plan(signature, actual_types, granted_effects) выполняет до dispatch:
1. проверку versioned FUNCTION_V1 signature;
2. проверку точной арности;
3. generic unification каждого аргумента;
4. специализацию параметров и возвращаемого типа;
5. отдельную проверку требуемых эффектов против выданного набора;
6. генерацию детерминированного specialization key.

На выходе — DISPATCH_PLAN_V1, но не исполнение host-функции. План не предоставляет filesystem/network/process/device полномочий.

### 2.4. Specialization cache

Bounded cache:
- максимум 256 записей;
- только непустые versioned keys;
- запрет дублирующих ключей;
- явный cache hit/cache miss;
- вставка только валидного dispatch plan;
- отсутствие автоматической перезаписи существующих специализаций.

В v1 cache — чистая Reaper-структура данных. Это не persistent cache и не компиляторная monomorphization implementation.

### 2.5. Result и Option payload contracts

strict_result_validate(value, Result<T,E>) различает:
- ok(value) — payload обязан соответствовать T;
- err(error) — payload обязан соответствовать E.

strict_option_validate(value, Option<T>) различает:
- some(value) — payload обязан соответствовать T;
- none — не несёт payload и использует Unit-маркер в контрактном дескрипторе.

Неверный tag, generic arity или payload type завершается ошибкой. Одна лишь форма ok(...) или some(...) не доказывает корректность полезной нагрузки.

### 2.6. Fixed-width range validation

Reaper API:
- strict_integer_range(type_name)
- strict_integer_constant_fits(type_name, signed_value)
- strict_unsigned_constant_fits(type_name, unsigned_value)
- strict_enum_values_validate(values)
- strict_enum_values_fit(values, underlying_type)

Поддерживаемые целые представления: i8/u8/i16/u16/i32/u32/i64/u64. Enum entries требуют уникальных имён, уникальных целых discriminants и соответствия диапазону underlying type.

## 2.7. Транзитивные эффекты графа вызовов

Новые функции `strict_effect_graph_validate`, `strict_effect_closure` и `strict_effect_closure_authorize` проверяют versioned FUNCTION_V1 signatures и CALL_EDGE_V1 edges.

- До 256 функций и 2048 рёбер.
- Неизвестные вызываемые функции и повторяющиеся рёбра отклоняются.
- Циклы вызовов обходятся через множество посещённых функций.
- Эффекты корневой функции объединяются с эффектами всех достижимых вызываемых функций.
- Авторизация проверяется для транзитивного множества, а не только для локальной сигнатуры.

Таким образом, `entry -> service -> network` не может скрыть сетевой эффект от вызывающего кода.

### 2.8. Resource lifecycle contract

Новые функции `strict_resource_create`, `strict_resource_state_validate`, `strict_resource_transition` и `strict_resource_ledger_validate` задают ограниченную модель состояний ресурса:

- OWNED, MOVED, DROPPED;
- несколько совместимых shared borrows;
- исключительное mutable borrow;
- запрет пересечения shared и mutable borrows;
- запрет move/drop при активных borrow;
- запрет use-after-move и use-after-drop;
- бюджет до 65 535 shared borrows на запись и до 512 записей в ledger.

Это Reaper-authored проверяемый контракт жизненного цикла, а не утверждение, что production borrow checker и deterministic drop уже интегрированы во все backend.

### 2.9. Typed record values

Новые функции `strict_record_construct`, `strict_record_get` и `strict_record_update` работают с envelope `TYPED_RECORD_V1`:
- schema identity проверяется при чтении и обновлении;
- набор полей должен совпадать с объявленной схемой;
- порядок полей не меняет проверку по имени;
- тип поля проверяется точно;
- обновление возвращает новый record value, не меняя входную запись.

## 3. Нативный C17 integer contract

C17 layer предоставляет:

    rpr_status rpr_integer_type_bounds(
        rpr_integer_type type,
        rpr_integer_bounds *out_bounds
    );

    rpr_status rpr_integer_cast_checked(
        rpr_integer_type target_type,
        rpr_integer_value source,
        rpr_integer_value *out_value
    );

Принципы:
- signed target принимает только значения в signed min/max;
- unsigned target отвергает отрицательные signed inputs;
- signed-to-unsigned и unsigned-to-signed выполняются только при доказуемом попадании в диапазон;
- никакого wrap, saturate или silent truncate;
- output tag отражает signedness целевого типа;
- invalid tag, invalid type и range overflow имеют разные стабильные ошибки.

Это отдельный нативный leaf API и regression target. Он не выдаёт себя за уже подключённый C-to-Reaper FFI adapter.

## 4. Новые функции приложений

### LoLo

- reply_permission_decision(text, bool) -> text
- outbound_decision_from_reply(text, bool, bool, bool, bool) -> text
- reply_delivery_decision(text, bool, bool) -> text

Разделяет неразрешённую пропозицию, известное отрицательное предпочтение и отдельное согласие. Даже resolved negative preference не превращается в согласие.

### Pomni

- task_candidate_decision(text, bool) -> text
- task_commitment_review(text, bool, bool) -> text

Не превращает пожелание в обязательство, не сочиняет due date и направляет реальные обязательства на review.

### Omni

- message_action_gate(text, bool, bool) -> text
- message_host_effect_gate(text, bool, bool, text) -> text

Разделяет intent, explicit command, capability и risk level. High/critical risk требует второго подтверждения; неизвестный risk level закрывает dispatch.

## 5. Проверка и CI

Изолированный workflow .github/workflows/strict-type-contracts.yml запускает:
- parser checks новых Reaper source/tests;
- Reaper strict contract conformance;
- existing typed-signature и generic-interface regressions;
- application decision-gate regressions;
- только C17 target reaper-strict-types-v1-tests, без линковки всего нестабильного reaper_core;
- только CTest native-strict-domain-types-v1.

Это позволяет отличить регрессию новых типов от известных ошибок посторонних компиляторных модулей.

## 6. Ограничения зрелости

В этой версии реализованы Reaper-native contract helpers и нативные fixed-width checks, но пока НЕ заявляются:
- автоматическое включение strict checker для каждой программы;
- полная soundness статической типизации всей грамматики;
- CFG definite-assignment и полный path-sensitive return analysis;
- полный borrow/move checker в каждом backend;
- trait coherence и orphan rules для произвольных пользовательских интерфейсов;
- generic struct/method compiler lowering и реальная native monomorphization;
- cross-backend Typed AST/HIR/MIR/LIR parity;
- прямой C17-to-Reaper runtime binding;
- полная ABI-классификация aggregate/function arguments на всех target profiles.

Эти границы остаются отдельными acceptance gates. Наличие функции или дескриптора не означает, что компилятор автоматически применяет его ко всем программам.

## 7. История восстановления удалённого

История Git показывает отдельный commit удаления каталога .github/workflows и последующий commit 715bfb446df8fbdf21ecd22e7bf55c58f2c1cb48 с сообщением "restore: recover 77 deleted workflow files from Git history". Эти 77 workflow-файлов уже присутствуют в базовом main, от которого создана эта ветка; в текущем PR они повторно не дублируются.

Некоторые старые duckos пути удалялись отдельными миграционными commit-ами как legacy path replacements. Они не возвращаются автоматически: их старые символы/пути несовместимы с утверждённой текущей структурой. Восстановление таких путей требует проверки исходного преемника, а не слепого копирования старого дерева.
