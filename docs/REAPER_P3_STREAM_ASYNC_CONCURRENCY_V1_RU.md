# Reaper P3 — настоящий streaming, async и concurrency

**Status:** target runtime contract. Existing bounded fused streams are implemented in the Python reference runtime; language-level async, structured concurrency and true producer/consumer scheduling are not yet a general Reaper runtime capability.

## 1. Развести четыре модели

1. Коллекции — конечные значения, обычно доступные для повторного прохода.
2. Fused stream — ленивый single-pass pipeline с ограничением элементов; текущая `reaper.streaming.StreamValue` выполняет map/filter в одном source loop.
3. Live stream — producer/consumer модель с очередью, backpressure, cancellation и lifecycle.
4. Concurrency — одновременное выполнение задач, синхронизация и память между задачами.

Успешная реализация второго пункта не означает готовность третьего и четвёртого.

## 2. Stream<T> runtime contract

У каждого stream есть:

- один объявленный item type;
- source identity и lifecycle;
- режим: batch, bounded-window или live streaming;
- предел элементов и размера буфера;
- политика закрытия source при completion/error/cancel;
- deterministic error route;
- backpressure policy;
- optional cadence/time metadata, если это действительно часть доменной модели.

Для live streaming очередь ограничена. При заполнении действует одна из явно выбранных политик: suspend producer, reject, drop-oldest или drop-newest. По умолчанию данные не теряются: producer приостанавливается либо получает явный отказ. Dropping никогда не происходит незаметно.

Потребитель не должен неявно материализовать бесконечный source в список. Сбор в коллекцию требует `collect(max_items)` или другого явного лимита.

## 3. Async и Task<T>

`Task<T>` — handle на вычисление, а не thread. `await` приостанавливает текущую task до результата и не гарантирует создание отдельного OS thread.

Правила:
- async function явно обозначена и имеет Task/async result contract;
- spawn выполняется только внутри structured task scope;
- child task не переживает scope без явной transfer/ownership операции;
- отмена кооперативна и распространяется от parent к children;
- ошибки дочерних задач агрегируются по детерминированному правилу;
- ресурсы закрываются при success/error/cancel;
- block-on operations и thread-affine adapters указывают свой эффект и поведение;
- sleep/clock/network/file эффекты требуют capability, не появляются от одного `await`.

## 4. Concurrency и memory model

Нужно определить до включения синтаксиса:
- модель владения данными между задачами;
- Send/Share или эквивалентные capability constraints;
- атомарные типы и memory order;
- правила channel send/receive;
- deadlock/cancellation behavior;
- fairness и scheduler budget;
- поведение panic/fault внутри child tasks;
- safe shutdown и join semantics.

Никакой общей shared mutable state по умолчанию. Первичная модель — ownership transfer и bounded message passing; shared memory вводится только с явным synchronization contract.

## 5. Детерминированность

Concurrency не обязана выдавать один межплатформенный порядок исполнения. Но observable contract должен быть точным:

- порядок элементов одного source;
- порядок результатов ordered collect;
- порядок обработки ошибок;
- политика merge;
- scheduler/replay trace при включённом deterministic test mode;
- случайные и clock-dependent inputs передаются явно.

Execution trace записывает события с task ID, parent ID, causal sequence, source span, operation и bounded payload metadata. Trace не должен удерживать весь payload или менять scheduling без объявления.

## 6. Schema и acceptance

`spec/language/stream_graph.v1.schema.json` определяет shape типизированного flow graph. Structural schema checks дополняются runtime checks:

- edges не ссылаются на отсутствующие nodes;
- графи без feedback не содержат cycles;
- типы портов совпадают;
- queue capacity и resource budget конечны;
- cancellation закрывает все дочерние scopes;
- producer backpressure подтверждён тестом;
- source закрывается ровно один раз;
- error route не теряет исходную причину.

## 7. Вертикальные фазы

1. Завершить typed Stream<T> и bounded source adapters.
2. Добавить bounded channel с producer suspension/reject semantics.
3. Ввести Task<T>, join и cooperative cancellation на одном scheduler.
4. Добавить structured task scopes и deterministic error aggregation.
5. Ввести async iteration и stream sinks.
6. Только после этого квалифицировать parallel native workers и атомики по каждому target/ABI.
7. Добавить stress, cancellation, backpressure, leak и replay tests.

Текущая single-pass/fused stream реализация и `ResultValue<T,E>` остаются полезной основой; native parity для stream/result пока не заявляется.
