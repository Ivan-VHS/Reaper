# Reaper Stream Processing v1 — потоковые стадии, компактная нотация и устойчивость

**Contract ID:** `reaper.stream-processing.proposal.v1`  
**Status:** `specified` — предлагаемый языковой профиль; не входит в действующую грамматику Semantic Core v1  
**Owner:** Reaper language/compiler  
**Native counterpart:** Pytyliki, через отдельный контракт вычислительных примитивов  
**Canonical source:** `.rpr`  
**Date:** 2026-12-02

## 1. Назначение и граница профиля

Stream Processing — профиль Reaper для описания детерминированных конвейеров обработки потоков, кадров, измерений и состояний. Он объединяет три поверхности записи:

1. многострочный pipeline с `|>`, привязкой результатов через `->` и блоками маршрутизации;
2. декларативный блок `stage / let / ensure / yield`;
3. компактную последовательность узлов `node -> node -> node` с именованными вызовами и условным выбором.

Все три поверхности должны понижаться в одну версионированную модель потока. Они не должны создавать три независимые семантики, три разные системы ошибок или три набора оптимизационных правил.

Этот документ является проектом расширения. Действующее Reaper Semantic Core v1 использует оператор `::` как pipeline operator и действующую grammar, описанную в `docs/REAPER_LANGUAGE_GRAMMAR_V1.md`. Операторы `|>` и `->`, а также ключевые слова `flow`, `stage`, `let`, `ensure`, `skip` и `break` не становятся частью действующего языка от присутствия в этом документе. До отдельного решения о версии grammar они являются зарезервированной поверхностью профиля Stream Processing.

Нельзя смешивать следующие уровни:

- **текстовый профиль** — как автор записывает стадии;
- **семантическая модель** — что означает вход, выход, переход и ошибка;
- **граф потока** — типизированные узлы и рёбра;
- **канонический compiler IR** — представление, прошедшее Reaper verifier;
- **native execution** — реализация выбранных операций на Pytyliki.

Наличие синтаксического примера не означает, что parser, compiler, VM или native backend уже его исполняет. Действие считается реализованным только после grammar, semantic contract, lowering, runtime/backend, diagnostics, conformance fixtures и CI.

## 2. Цикл и десять символьных триплетов

Повторяющийся шаблон содержит десять смысловых триплетов. Повторение шаблона обозначает многократное применение одного цикла обработки, а не создание новых операторов на каждое повторение.

| № | Триплет-ключ | Каноническая стадия | Назначение |
|---:|---|---|---|
| 1 | `(+ ^ |` | `split_sync` | Разделить входной поток на согласованные ветви и установить границу синхронизации |
| 2 | <code>(- $ \</code> | `window_reduce` | Проверить диапазон данных, безопасно прочитать окно и вычислить редуцированную метрику |
| 3 | `)+ # /` | `merge_hash_normalize` | Объединить ветви, вычислить версионированный digest и нормализовать значение |
| 4 | `)= ! ||` | `invariant_guard_reset` | Проверить инварианты; при нарушении сформировать fault и выполнить разрешённое восстановление |
| 5 | <code>)- @@ \\</code> | `snapshot_isolate` | Сохранить ограниченный snapshot и создать изолированный контекст обработки |
| 6 | `:' $ ??` | `safe_read_fallback` | Выполнить безопасное чтение и выбрать fallback при отсутствии/невалидности данных |
| 7 | `:= Z )(` | `bind_scoped_state` | Привязать состояние к типизированному локальному binding и ограничить его область жизни |
| 8 | `:(- V A&` | `lyapunov_check` | Оценить функцию Ляпунова и проверить доказуемое условие устойчивости |
| 9 | `:(+ U */` | `weighted_projection` | Выполнить проекцию на заданное подпространство и применить согласованную метрику весов |
| 10 | `&& A %^` | `output_gate_modular_map` | Проверить выходной predicate, пропустить/отвергнуть результат или выполнить явно определённое модульное отображение |

Символьная форма — это ключ составного дескриптора. Она не утверждает, что символ `$` всегда означает разыменование во всём языке, `#` всегда является hash, `|` всегда разделяет поток, а `^` всегда является shift. У такого утверждения возникли бы конфликты с выражениями и будущей грамматикой.

Триплет распознаётся как **единый зарегистрированный дескриптор**, например `stream.op.split_sync.v1`. Если пользователь вводит его в compact symbolic profile, front-end сопоставляет полную последовательность с дескриптором. Вне этого профиля те же знаки разбираются по действующей лексике или отвергаются. Неизвестная последовательность не угадывается по отдельным знакам.

### 2.1. Пустые резервные слоты

Пустые позиции между повторениями считаются резервом формата, а не скрытыми инструкциями. Если сериализованный шаблон должен сохранять пустые позиции, они представлены отдельным полем `reserved_slots` с устойчивыми идентификаторами и состоянием `reserved`.

Резервный слот не исполняется, не выделяет память, не создаёт поток или ветвь, не влияет на порядок стадий и не является no-op opcode. Он сохраняется при round-trip сериализации и может быть занят только новой версией контракта с явным назначением и миграцией.

Это отличается от `reserve_slots(count)`: последняя операция, если будет введена, является реальным запросом ограниченной ёмкости telemetry/output buffer и требует allocation/resource effect.

### 2.2. Семантика повторения

Один шаблон описывает один логический цикл \(k\). Повторение задаётся вызывающей средой или отдельным loop-control descriptor с максимальным числом итераций, cancellation policy и ресурсным бюджетом. Простое повторение текста в файле не увеличивает число стадий и не доказывает число выполненных циклов.

Порядок стадий фиксирован графом и явными control-flow edges. Исполнитель не может переставлять две стадии только потому, что названия выглядят независимыми: сначала проверяются effects, aliasing, ownership, dependency edges и observability.

## 3. Каноническая модель потока

Предлагаемый идентификатор модели: `reaper.stream-flow.v1`. Это отдельная версия source-level flow graph и не переименовывает существующий `reaper.ir.v1`.

Минимальный descriptor содержит:
- `schema`: точный идентификатор `reaper.stream-flow.v1`;
- `flow_id`: стабильный идентификатор pipeline;
- `source_id` и `source_span`: происхождение объявления;
- `input_type` и `output_type`;
- `state_type`, если цикл хранит состояние;
- `nodes`: типизированные стадии;
- `edges`: переходы данных и управления;
- `branch_table`: именованные маршруты и fallback;
- `iteration_policy`: максимальное число циклов, cancellation и политика завершения;
- `error_policy`: recover, skip, break либо propagate для каждого вида отказа;
- `effects`: объединение объявленных эффектов;
- `resource_budget`: memory, instruction, duration, output и concurrency ceilings;
- `reserved_slots`: только metadata-слоты, не исполняемый код;
- `provenance`: semantic profile, compiler и source revision.

Узел имеет стабильный `node_id`, canonical operation ID, входные/выходные порты, типы, эффекты, preconditions, postconditions, source span, resource budget и error routes. Ребро имеет источник, порт, назначение, порт назначения, тип значения и условие перехода. Граф может содержать циклы только через явные loop/control edges; произвольный цикл в data dependency graph не считается допустимым автоматически.

### 3.1. Поток и состояние

Поток данных и состояние цикла — разные типы. `Stream<T>` представляет последовательность элементов/кадров типа \(T\). `State<S>` представляет состояние между итерациями. `Metric<M, Unit>` несёт величину, единицу, способ измерения, число выборок и provenance. `Snapshot<S>` — ограниченная копия состояния или versioned handle с явной lifetime policy.

Поток не должен автоматически материализовываться целиком в памяти. Операция объявляет один из режимов: streaming, bounded-window, batch или materialized. Для каждого режима указываются максимальная ёмкость и поведение при backpressure.

### 3.2. Детерминированность

Для каждой стадии фиксируются стабильный порядок входных элементов, порядок объединения ветвей, правило обработки отсутствующих данных, единицы и точность чисел, seed при псевдослучайности, алгоритм и версия hash/digest, политика округления, правила NaN/infinity и время/порядок внешних событий, если они разрешены.

Если входная метрика зависит от workload или устройства, вместе с ней сохраняются provider identity, metric ID, unit, sample count, workload ID и provenance. Нельзя сравнивать значения с несовместимыми единицами или разными методиками как одну шкалу.

## 4. EBNF профиля Stream Processing

Ниже приведена предлагаемая грамматика отдельного профиля. Она намеренно не добавлена в действующую grammar v1 и должна быть проверена отдельным parser corpus до принятия.

```ebnf
stream_program       = { flow_declaration | stage_declaration
                       | compact_chain }, EOF ;

flow_declaration    = "flow", identifier, flow_block ;
flow_block          = "{", { flow_item }, "}" ;

flow_item           = let_declaration
                    | ensure_statement
                    | pipeline_statement
                    | expression_statement
                    | skip_statement
                    | break_statement
                    | yield_statement ;

let_declaration     = "let", identifier, [":", type_expr],
                      "=", expression, statement_end ;

ensure_statement   = "ensure", expression, "else", block ;

pipeline_statement = expression, { "|>", pipe_stage },
                      [statement_end] ;

pipe_stage          = call_expression,
                      ["->", target_list],
                      [route_block] ;

route_block         = "{", branch_arm, {",", branch_arm}, "}" ;
branch_arm          = identifier, ":", route_target ;
route_target        = identifier | call_expression ;

target_list         = target, {",", target} ;
target              = "$", identifier
                    | "(", target, {",", target}, ")" ;

stage_declaration   = "stage", identifier, "(",
                      [parameter_list], ")", block ;

parameter_list      = parameter, {",", parameter} ;
parameter           = identifier, [":", type_expr] ;

compact_chain       = compact_node, {"->", compact_node} ;
compact_node        = dotted_identifier,
                      ["(", [argument_list], ")"],
                      [guard_suffix] ;
guard_suffix        = "?", logical_or, ":", compact_node ;

skip_statement      = "skip", statement_end ;
break_statement     = "break", statement_end ;
yield_statement     = "yield", [expression], statement_end ;

block               = "{", {flow_item}, "}" ;
expression_statement= expression, statement_end ;
statement_end       = NEWLINE | ";" ;

expression          = conditional_expression ;
conditional_expression
                    = logical_or, ["?", expression, ":", expression] ;
logical_or          = logical_and, {"||", logical_and} ;
logical_and         = equality, {"&&", equality} ;
equality            = relational, {("==" | "!="), relational} ;
relational          = additive, {("<" | "<=" | ">" | ">="), additive} ;
additive            = multiplicative, {("+" | "-"), multiplicative} ;
multiplicative      = unary, {("*" | "/" | "%"), unary} ;
unary               = [ "!" | "-" | "$" ], primary ;
primary             = literal | call_expression | record_expression
                    | dotted_identifier | "(", expression, ")" ;

call_expression     = dotted_identifier, "(",
                      [argument_list], ")" ;
argument_list       = argument, {",", argument} ;
argument            = [identifier, ":"], expression ;
record_expression   = "{", [field_init, {",", field_init}], "}" ;
field_init          = identifier, [":", expression] ;
dotted_identifier   = identifier, {"." , identifier} ;
type_expr           = identifier, ["<", type_expr, {",", type_expr}, ">"] ;

identifier          = (letter | "_"), {letter | digit | "_"} ;
literal             = number | string | "true" | "false" | "nothing" ;
number              = digit, {digit}, ["." , digit, {digit}] ;
string              = '"', {string_char}, '"' ;
letter              = "A"-"Z" | "a"-"z" ;
digit               = "0"-"9" ;
```

Эта EBNF задаёт каркас, а не окончательную grammar. До включения в parser необходимо закрепить приоритет `->` относительно выражений; допустимые места `route_block`; синтаксис пустых/вложенных target lists; правила переноса строк; область видимости `let`; тип `$name`; значение `skip`/`break` при вложенных циклах; восстановление parser-а; комментарии и source spans. Неоднозначность устраняется grammar rule и тестом, а не эвристикой parser-а.

### 4.1. Правила разделения похожих конструкций

- `|>` вводит следующую стадию потока и передаёт текущий поток первым аргументом, если сигнатура стадии объявляет такой вход.
- `->` после `pipe_stage` привязывает один или несколько объявленных outputs к target names.
- `->` между двумя `compact_node` создаёт control/data edge компактной цепочки.
- `?\ expr\ :\ expr` внутри expression — тернарный выбор значения.
- `? condition : fallback_node` после compact node — guard перехода графа; condition здесь не может содержать незаключённый тернарный оператор. Для вложенного условного выражения используются скобки.
- `{ ok: primary, fallback: backup }` после pipeline stage — route table, а не record literal; парсер отличает её только в грамматически определённой позиции.
- Именованные и позиционные аргументы приводятся к одной упорядоченной структуре аргументов до type checking. Дублированное имя и недопустимое смешивание positional/named аргументов диагностируются.

## 5. Три формы представления

### 5.1. Многострочный pipeline

```reaper
flow stream {
    stream
      |> fork(barrier: true)
      |> measure_cost(window: bounded) -> $cost
      |> merge(normalize: true, tagged: true)
      |> guard_invariant(on_fault: reset_local)
      |> snapshot_isolate(checkpoint: cycle_state)
      |> safe_deref(data_ptr, fallback: fallback_value) -> $value
      |> bind_state(name: Z, scoped: true)
      |> lyapunov_check(state: Z, model: transition_model) -> ($V, $report)
      |> project(onto: U, metric: W)
      |> output_gate(stable: $report.stable)
}
```

Прочтение: «Объявить поток stream. Разделить поток на согласованные ветви; вычислить ограниченную метрику окна; объединить ветви, вычислить digest и нормализовать; проверить инвариант и выполнить локальное восстановление при отказе; сохранить ограниченный checkpoint и изолировать контекст; безопасно прочитать значение или выбрать fallback; привязать значение к локальному состоянию Z; проверить условие Ляпунова по явно заданной модели перехода; спроецировать результат на подпространство U в метрике W; пропустить результат через выходной guard».

Имена функций — проектный API профиля. Они не становятся автоматически функциями стандартной библиотеки. Их сигнатуры должны быть описаны в каталоге стадии и подтверждены реализацией.

### 5.2. Декларативный stage-блок

```reaper
stage cycle_step(input: Stream<StateVector>,
                 model: TransitionModel,
                 space: WeightedSubspace) {
    let lanes = split_synced(input)
    let cost = measure_window(lanes.primary)
    let frame = merge_and_normalize(lanes)

    ensure frame.valid else {
        reset_local_channel(frame)
        skip
    }

    let checkpoint = snapshot(frame.state)
    let context = isolate(checkpoint)
    let sample = safe_read(context.data, fallback: context.fallback)

    let state_Z = bind_scoped(Z, sample)
    let stability = lyapunov_check(
        model: model,
        current: state_Z,
        candidate_next: context.next_state
    )

    let projected = weighted_project(
        state: context.next_state,
        subspace: space
    )

    ensure stability.accepted else {
        yield Err(StabilityRejected(stability))
    }

    yield Ok(projected)
}
```

Чтение: «Объявить стадию одного шага потока с входным векторным состоянием, моделью перехода и взвешенным подпространством. Разделить и измерить входные ветви, объединить и нормализовать кадр. При нарушении инварианта выполнить локальное восстановление и перейти к следующей итерации. Иначе сохранить checkpoint, изолировать контекст, безопасно получить значение, привязать его к Z, проверить устойчивость по модели перехода, спроецировать следующее состояние и вернуть результат только при успешной проверке».

`skip` пропускает остаток текущей итерации управляемого flow-cycle; `break` завершает ближайший разрешённый cycle; `yield` возвращает результат из текущей стадии/функции согласно контексту. Вложенная область не должна менять смысл этих команд неявно. Конкретные правила и диагностические коды должны появиться в отдельной семантической версии.

### 5.3. Компактная цепочка

```reaper
split.sync(stream)
  -> cost.window(mode: bounded)
  -> merge.norm
  -> guard.invariant(on_fault: reset_local)
  -> checkpoint.isolate
  -> read.safe(fallback: default)
  -> bind.Z
  -> lyapunov.check(model: dynamics)
  -> project.weighted(space: U, metric: W)
  -> output.gate(stable: true)
```

Компактная цепочка — альтернативный front-end для того же flow graph. Точка в имени обозначает квалифицированный символ/namespace, а не последовательную операцию сама по себе. Каждая стрелка передаёт типизированный результат предыдущего узла следующему; если у узла несколько outputs, они должны быть названы и согласованы с параметрами следующего узла.

### 5.4. Три формы — один смысл

Все три формы проходят один lowering: parse в профильный AST; нормализация call и binding; resolution стадий по registry; проверка типов портов; проверка effects/capabilities; построение `reaper.stream-flow.v1`; validation CFG, branch table и cycle policy; lowering в типизированный Reaper IR следующего совместимого профиля; verifier; execution только через backend, заявивший поддержку всех использованных операций.

Ни один front-end не вправе добавлять hidden fallback или обходить общий verifier. Текущий `reaper.ir.v1` имеет известные ограничения и не должен автоматически считаться готовым consumer полной flow-модели.

## 6. Семантика десяти стадий

### 6.1. `split_sync` — `(+ ^ |`

Вход — поток и политика ветвления. Выход — два или более типизированных lane-а с сохраняемыми sequence identity и правилом join. Порядок элементов каждой ветви определяется source sequence и split predicate.

`barrier` означает согласование участников в пределах явно созданной группы исполнения. Он не является обещанием, что runtime уже умеет создавать потоки. Требуются participants, deadline, cancellation, timeout и политика отсутствующего участника. Deadlock prevention — обязанность scheduler contract. До наличия scheduler-а операция может быть реализована как последовательное детерминированное разветвление без параллельного исполнения; режим обязан быть указан.

### 6.2. `window_reduce` — <code>(- $ \</code>

Вход — типизированный bounded window или slice. До чтения проверяются handle, поколение, offset, count, capacity, alignment и допустимая область памяти. Safe profile не принимает произвольный raw pointer и не выполняет unchecked dereference.

Для массива длиной \(n\) окно с началом \(i\) и размером \(m\) допустимо при:

\[
0 \le i \le n,\qquad m \le n-i.
\]

Читается: «Начальный индекс неотрицателен и не превосходит длину массива; размер окна не превышает длину, оставшуюся после начального индекса». Проверка использует вычитание после проверки порядка, чтобы не переполнить \(i+m\).

Reduction имеет имя и тип: sum, minimum, maximum, mean, RMS, peak, norm или другая утверждённая функция. Единицы и политика округления сохраняются. Пустое окно, NaN, infinity, переполнение и отсутствие входа имеют определённые outcomes.

### 6.3. `merge_hash_normalize` — `)+ # /`

Merge принимает только совместимые типы ветвей и определённый порядок объединения. Если данные сортируются, ключ сортировки стабилен и объявлен. Если ветви несут временные метки, правило equal timestamp и missing frame документировано.

Hash/digest рассчитывается над канонической сериализацией с указанными algorithm ID и version. Хеш подтверждает идентичность/целостность выбранного сообщения в данной модели; он не шифрует данные и не аутентифицирует отправителя сам по себе. Для security-sensitive применения нужен отдельный MAC/signature contract и управление ключами.

Normalize принимает явный диапазон и стратегию: reject, clamp, wrap или affine. Нужно отвергать вырожденный диапазон, неизвестную единицу и non-finite bounds. Нельзя выбирать clamp/wrap по умолчанию, если это влияет на смысл данных.

### 6.4. `invariant_guard_reset` — `)= ! ||`

Guard проверяет именованный инвариант. Инвариант имеет ID, входные данные, boolean/Result и diagnostic code. При false формируется fault record с source span, cycle ID, node ID, invariant ID и ограниченной причиной.

`reset_local` означает reset только управляемого локального состояния/канала. Он не даёт права сбрасывать физическое устройство, глобальную конфигурацию или чужую память. Сброс имеет атомарную границу, generation update и понятную судьбу checkpoint-а. При fault policy может быть skip, break, propagate или явно определённый recovery handler. Скрытое продолжение с повреждённым состоянием запрещено.

### 6.5. `snapshot_isolate` — <code>)- @@ \\</code>

Snapshot ограничивается размером, временем жизни и набором копируемых полей. Внешний side effect не становится обратимым только потому, что сохранена копия памяти. Snapshot может быть deep copy ограниченного value graph, immutable persistent version или generation-checked handle на versioned region.

Isolation отделяет контекст данных и временные ресурсы. Политика определяет, какие объекты разделяются read-only, какие копируются и какие запрещено захватывать. Restore разрешён только для объектов, принадлежащих snapshot transaction. Нельзя обещать rollback внешней сети, физического устройства или уже отправленного сообщения без отдельного transactional/compensation protocol.

### 6.6. `safe_read_fallback` — `:' $ ??`

Результат безопасного чтения имеет тип `Option<T>` или `Result<T,E>`, в зависимости от природы операции. Fallback применяется только для перечисленных состояний, например отсутствующего значения; ошибки повреждения, permission denial или out-of-bounds не превращаются в нормальное значение без отдельной политики.

Нужны точные различия между null/missing, stale handle, invalid range, denied capability и I/O failure. Нельзя разыменовывать pointer до проверки. Fallback должен иметь тот же совместимый тип или явно заданное преобразование.

### 6.7. `bind_scoped_state` — `:= Z )(`

Привязка создаёт типизированную lexical binding с идентификатором, временем жизни и scope. Имя `Z` в символьной нотации — обозначение слота/роли контекста, а не глобальная переменная. Binding не имеет права переживать конец scope, если тип или ownership contract не допускает escape.

Захваченные значения классифицируются как copy, shared immutable, mutable borrow или ownership transfer. Нельзя скрывать передачу владения под операцией bind. При выходе из scope выполняется определённая cleanup/drop policy, когда она введена языковой версией.

### 6.8. `lyapunov_check` — `:(- V A&`

Проверка Ляпунова — математическая проверка модели динамической системы, а не произвольное вычисление одной метрики и не эвристический флаг «стабильно». Для дискретной модели:

\[
x_{k+1}=F(x_k,u_k,w_k).
\]

Читается: «Состояние на следующем шаге равно функции динамики F от текущего состояния x, управляющего воздействия u и возмущения w».

Кандидатная функция \(V\) связана с равновесием \(x^\*\) и областью \(D\). Для положительно определённой функции требуются функции класса \(\mathcal K\), удовлетворяющие:

\[
\alpha_1(\|x-x^\*\|)\le V(x)\le\alpha_2(\|x-x^\*\|).
\]

Читается: «Значение функции V ограничено снизу и сверху функциями alpha один и alpha два от расстояния состояния x до равновесия». Это исключает ситуацию, когда положительное число V не связано с расстоянием до равновесия.

Для устойчивости по Ляпунову достаточно соответствующих условий положительной определённости и неувеличения V; для асимптотической устойчивости нужна строгая убываемость в заявленной области, например:

\[
\Delta V(x_k)=V(x_{k+1})-V(x_k)
\le-\alpha_3(\|x_k-x^\*\|).
\]

Читается: «Приращение функции Ляпунова — значение на следующем шаге минус значение на текущем — не превосходит отрицательного значения функции alpha три от расстояния до равновесия». Для систем с ограниченным возмущением используется отдельное ISS-подобное условие с функцией возмущения; невозмущённую теорему нельзя применять к модели с необработанными входами.

Для линейной дискретной системы \(x_{k+1}=Ax_k\) и квадратичной функции \(V(x)=x^\mathsf{T}Px\) типичная проверка задаётся условиями:

\[
P\succ0,\qquad A^\mathsf{T}PA-P=-Q,\qquad Q\succ0.
\]

Читается: «Матрица P положительно определена; транспонированная A, умноженная на P и A, минус P равна минус Q; матрица Q также положительно определена». Эта форма даёт строгое убывание квадратичной функции для указанной линейной модели.

Вход стадии должен содержать минимум: текущее state, прогнозируемое следующее state либо модель перехода F с параметрами, equilibrium, domain, кандидатную V, границы положительной определённости и допущения о disturbance. Переданная только пара `state, vector_A` недостаточна для общего доказательства устойчивости. Без полного набора данных результат называется `candidate_metric` или `insufficient_evidence`, а не доказанной устойчивостью.

Проверка имеет три исхода: `verified_for_declared_domain`, `rejected`, `insufficient_evidence`. Успешный численный тест не является формальным доказательством для всех состояний domain. При необходимости область и границы проверяются аналитически или доверенным proof checker-ом.

### 6.9. `weighted_projection` — `:(+ U */`

Пусть \(U\) — матрица столбцов базиса подпространства, а \(W\) — симметричная положительно определённая матрица веса. При условии W-ортонормированности \(U^\mathsf{T}WU=I\) взвешенный проектор равен:

\[
\Pi_U=UU^\mathsf{T}W,\qquad x_U=\Pi_Ux.
\]

Читается: «Проектор на подпространство U в метрике W равен произведению U на транспонированную U и W; проекция вектора x равна этому проектору, умноженному на x».

Если базис не W-ортонормирован, при обратимой матрице Грама используется:

\[
\Pi_U=U(U^\mathsf{T}WU)^{-1}U^\mathsf{T}W.
\]

Читается: «Проектор равен U, умноженному на обратную матрицу Грама, затем на транспонированную U и матрицу веса W».

До вычисления проверяются размерности, симметрия и положительная определённость W, ранг U и обусловленность матрицы Грама. Плохо обусловленная матрица должна давать диагностику или отказ, а не молча нестабильный результат. Применение дополнительных весов выполняется отдельной операцией с описанными единицами и формой матрицы.

### 6.10. `output_gate_modular_map` — `&& A %^`

Выходная стадия разделяет boolean gate и numeric transform. `&&` принимает совместимые булевы предикаты. Если предыдущая стадия выдаёт числовой вектор, выражение вида `stability && weighted_result` является ошибкой типов; сначала должен быть выбран результат по предикату, например `when stability { weighted_result } otherwise { safe_value }`.

Модульное отображение может быть определено как:

\[
y=(x+s)\bmod m,\qquad m>0.
\]

Читается: «Результат y равен сумме x и сдвига s по модулю m, причём модуль m строго положителен». Должны быть установлены signed integer semantics, floor-based remainder convention, overflow handling и диапазон результата.

Модульный сдвиг не является шифрованием, криптографической обфускацией, целостностью или аутентификацией. Он может быть арифметическим кодированием только в пределах явно указанного применения. Для конфиденциальности и подлинности нужны криптографические примитивы и отдельный security contract.

## 7. Общий цикл исполнения и отказные маршруты

Псевдокод семантической модели, не являющийся исполняемым кодом Reaper v1:

```text
while runtime.has_budget() and not runtime.cancelled():
    cycle = begin_cycle(stream, previous_state)

    lanes = split_sync(cycle.input)
    window = window_reduce(lanes.primary, bounded_window)
    frame = merge_hash_normalize(lanes, window)

    if not invariant_guard(frame):
        record_fault(frame, invariant_id)
        reset_local_state(frame)
        apply_fault_policy(skip | break | propagate)
        continue_or_exit

    checkpoint = snapshot_isolate(frame.state)
    sample = safe_read_fallback(checkpoint.context.data)
    state_Z = bind_scoped_state(sample)

    stability = lyapunov_check(
        model, state_Z, predicted_next,
        equilibrium, domain, candidate_V
    )

    if stability != verified_for_declared_domain:
        route_to_stability_failure(checkpoint, stability)

    projected = weighted_projection(
        predicted_next, subspace_U, metric_W
    )

    result = output_gate_modular_map(
        stability.accepted, projected, output_policy
    )

    commit_cycle(result)
    release_checkpoint(checkpoint)
```

Вызовы `continue_or_exit` и `route_to_stability_failure` обозначают control-flow переходы псевдокода. Реальный язык использует утверждённые statement forms. Внешний side effect фиксируется только после успешного commit barrier; если backend не предоставляет такой атомарности, поток маркирует возможный partial effect.

Порядок release/rollback checkpoint задаётся отдельно для каждого выхода: успех; отказ инварианта; отказ устойчивости; отмена; timeout; исчерпание памяти; native ABI failure. У каждого пути один определённый владелец cleanup.

## 8. Precondition / invariant / postcondition каждой стадии

| Стадия | Precondition | Инвариант во время выполнения | Postcondition |
|---|---|---|---|
| split_sync | Входной stream валиден, budget доступен | Нет потери или дублирования элемента без объявленной политики | Все lane-ы имеют sequence provenance |
| window_reduce | Slice bounded, offset/count корректны | Чтение остаётся в разрешённом region | Результат имеет type, unit и sample provenance |
| merge_hash_normalize | Совместимые типы/порядок ветвей | Digest использует canonical serialization | Нормализованный результат удовлетворяет range policy |
| invariant_guard_reset | Инвариант имеет ID и вход | Fault path не выполняет недопустимые effects | Успех либо fault с определённой recovery policy |
| snapshot_isolate | State принадлежит разрешённой области | Snapshot bounded и lifetime-valid | Versioned checkpoint и изолированный контекст |
| safe_read_fallback | Handle/region/capability проверяемы | Нет unchecked dereference | Typed value, fallback или typed error |
| bind_scoped_state | Значение соответствует type Z | Ownership/lifetime не расширены | Scoped binding с source identity |
| lyapunov_check | Модель, equilibrium, domain, V и bounds заданы | Условия доказательства относятся к одной модели | Verified/rejected/insufficient evidence |
| weighted_projection | Размерности согласованы, W положительно определена | Преобразования численно устойчивы в tolerance | Проекция с метрикой и residual |
| output_gate_modular_map | Boolean predicate и numeric value разделены | Нет смешения типов и переполнения | Допущенный output либо явный отказ |

## 9. Политика ошибок, отката и устойчивости

Ошибки делятся минимум на:
- `STREAM-E-SOURCE` — неверный source/profile;
- `STREAM-E-TYPE` — несовместимые типы портов/аргументов;
- `STREAM-E-EFFECT` — запрещённый effect/capability;
- `STREAM-E-BOUNDS` — нарушение диапазона;
- `STREAM-E-METRIC` — несовместимые unit/provenance;
- `STREAM-E-INVARIANT` — нарушение объявленного инварианта;
- `STREAM-E-SNAPSHOT` — неверная версия/lifetime checkpoint;
- `STREAM-E-STABILITY` — условие устойчивости отвергнуто;
- `STREAM-E-EVIDENCE` — недостаточно данных для утверждения об устойчивости;
- `STREAM-E-NUMERIC` — NaN, infinity, overflow или численная неустойчивость;
- `STREAM-E-CANCELLED` — отменённый цикл;
- `STREAM-E-RESOURCE` — превышение resource budget;
- `STREAM-E-ABI` — несовместимость native boundary.

Это предлагаемые имена кодов; перед внедрением они сверяются с глобальным каталогом диагностик и получают стабильные numeric identifiers. Текст сообщения не является частью машинного протокола.

Восстановление не должно превращать отказ в успешный результат без provenance. `reset_local` не восстанавливает внешний мир; `rollback` не отменяет уже переданный пакет; `skip` не скрывает количество отброшенных frames. Counters dropped, retried, recovered и partial outcomes сохраняются в отчёте.

## 10. Ресурсная дисциплина

Каждый flow declaration или вызывающая среда задаёт лимиты: максимальный размер входного frame; максимальный window size; число lane-ов; число стадий и branch edges; глубина route graph; memory/arena budget; число snapshot bytes/live snapshots; maximum cycle count или deadline; output bytes; retry/recovery attempts; concurrent workers; barrier wait; numerical tolerance и iteration budget для solver-а.

Отсутствие явно заданного значения означает документированный runtime default, а не бесконечный лимит. Значение выше host maximum отвергается до исполнения. Resource quota имеет единицу, источник настройки, diagnostic code и boundary test.

## 11. Сопоставление с Reaper и Pytyliki

Reaper реализует языковую сторону: grammar profile, resolver, типы портов, effect checks, canonical flow descriptor, CFG, diagnostics, source maps, verifier и lowering. Pytyliki предоставляет только native operations, определённые и реально доступные в его C ABI/native modules.

В Pytyliki уже существуют отдельные C11 механизмы для численных метрик, геометрии/квадратичных форм, bounded memory primitives, caller-owned ABI buffers и diagnostic records. Они могут стать строительными блоками, но их наличие не подтверждает готовность всех десяти стадий. Наличие atomic primitive не равнозначно готовому scheduler/barrier; fake MMIO backend не является физическим каналом; численная метрика не равнозначна доказательству Ляпунова.

Нативный контракт вынесен в `docs/REAPER_STREAM_NATIVE_PRIMITIVES_V1.md` репозитория Pytyliki. Он остаётся `specified`, пока соответствующие API, CTest, ABI и интеграционные тесты не пройдут проверку.

## 12. Этапы принятия профиля

**S0 — semantic review:** утвердить смысл десяти стадий, error routes, типы, effects и резервные slots.

**S1 — grammar proposal:** зафиксировать lexical forms, precedence, associativity, statement terminators, diagnostics и source spans; добавить positive/negative grammar corpus.

**S2 — canonical flow descriptor:** определить schema, stable node/edge IDs, ports, source provenance, cycle metadata и deterministic serialization.

**S3 — Reaper frontend:** отдельный parser/profile, lowering и verifier; не менять поведение Semantic Core v1.

**S4 — reference semantics:** Reaper-authored модель для входов, ветвления, recovery, cancellation и resource budgets.

**S5 — mathematical validation:** определить конкретную модель динамики, candidate Lyapunov function, domain, bounds, disturbance assumptions, weighted projection и numerical tolerance.

**S6 — Pytyliki primitive qualification:** добавить только согласованные bounded kernels и ABI entry points; проверить размеры, владение, errors, target support и resource use.

**S7 — end-to-end conformance:** одинаковые fixtures для reference path и заявленного native subset; проверить output, diagnostics, event order и partial effects.

**S8 — stable language admission:** принять новую версию grammar/semantic contract только после review, CI и migration notes. До этого профиль остаётся specified.

## 13. Явные non-goals

Этот профиль не делает действующую grammar v1 совместимой с `|>` или `->` автоматически; не присваивает отдельное значение каждому знаку пунктуации глобально; не гарантирует реальную параллельность от слова `barrier`; не разрешает raw pointer access; не даёт доступ к физическим устройствам; не гарантирует rollback внешних side effects; не утверждает Lyapunov stability без модели и условий; не объявляет modular shift шифрованием; не превращает все стадии в реализованные функции standard library; не переименовывает `reaper.ir.v1` и существующий Pytyliki C ABI.

## Приложение A. Символьный реестр

| Символьная запись | Canonical ID | Типовая форма | Требуемый результат |
|---|---|---|---|
| `(+ ^ |` | `stream.op.split_sync.v1` | `SplitResult<T>` | lane set + sequence map |
| <code>(- $ \</code> | `stream.op.window_reduce.v1` | `Metric<M,Unit>` | bounded reduction |
| `)+ # /` | `stream.op.merge_hash_normalize.v1` | `Normalized<T,Digest>` | merged payload + digest |
| `)= ! ||` | `stream.op.invariant_guard_reset.v1` | `Result<T,Fault>` | accepted value or fault |
| <code>)- @@ \\</code> | `stream.op.snapshot_isolate.v1` | `Isolated<Snapshot<S>>` | checkpoint + isolated state |
| `:' $ ??` | `stream.op.safe_read_fallback.v1` | `Result<Option<T>,E>` | value/fallback/error |
| `:= Z )(` | `stream.op.bind_scoped_state.v1` | `Scoped<T,ScopeId>` | binding identity |
| `:(- V A&` | `stream.op.lyapunov_check.v1` | `StabilityReport` | verified/rejected/insufficient |
| `:(+ U */` | `stream.op.weighted_projection.v1` | `Projection<T,W>` | projected value + residual |
| `&& A %^` | `stream.op.output_gate_modular_map.v1` | `Result<Output,E>` | gated/encoded result |

Реестр является частью профиля, но компилятор дополнительно проверяет сигнатуру конкретной реализации и версии backend. Неизвестный ключ выдаёт unknown symbolic descriptor и не интерпретирует знаки независимо.

## Приложение B. Минимальный conformance matrix

Для каждой стадии нужны корректный минимальный вход; пустой вход; boundary capacity; значение за пределами capacity; несовместимый тип; отсутствие capability; неверная версия descriptor; malformed span/source identity; превышение resource budget; отмена в каждой безопасной точке; ошибка backend; детерминированный повтор; проверка output unchanged/partial on failure; provenance/unit; сравнение reference/native на поддерживаемом пересечении.

Для цикла дополнительно проверяются fault на каждой стадии, восстановление из checkpoint, отсутствие двойной обработки frame, skip/break, rollback boundary, output commit и cleanup на cancellation. Для математической стадии нужны аналитические положительные/отрицательные случаи и пример, где V положительна, но данных недостаточно для заключения о стабильности.

## Приложение C. Отчёт цикла

Отчёт содержит schema version, flow ID, cycle ID, source revision, target/backend identity, semantic profile, inputs provenance, node statuses, metrics with units, invariant results, stability evidence class, projection residual, resource counters, dropped/recovered counts, output status и diagnostics.

Состояние устойчивости различает `not_checked`, `candidate_only`, `numerically_tested`, `verified_for_declared_domain`, `rejected` и `insufficient_evidence`. Один enum `stable: true/false` недостаточен для выражения этих уровней. Численная симуляция и формальный вывод — разные свидетельства.
