# Reaper — типизированные объявления и fixed-width значения v1

**Контракт:** `reaper.typed-bindings.v1`  
**Статус:** частично реализовано в reference frontend и двух reference engines  
**Grammar:** additive extension к grammar profile v1  
**Native C17 parity:** ограниченный scalar path не равен полной parity; полная эквивалентность не заявляется

## 1. Что поддерживается

Поверх существующих `make` и `vary` активированы аннотации фиксированной ширины:

~~~reaper
make packet_size: u16 := 1500
vary attempts: u8 := 1
change attempts := 2

make minimum: i8 := -128
make maximum: u64 := 18446744073709551615
~~~

Поддерживаются типы:

| Типы | Диапазон |
|---|---|
| `i8`, `i16`, `i32`, `i64` | знаковые целые соответствующей ширины |
| `u8`, `u16`, `u32`, `u64` | беззнаковые целые соответствующей ширины |

Аннотация является частью AST: `declare.value = (name, mutable, declared_type)`. У старых необозначенных объявлений третье поле равно `None`; это сохраняет совместимость старой формы объявления.

## 2. Лексика и грамматика

Лексер распознаёт `:` как ввод аннотации и `&` как маркер ссылочного типа. Сигнатуры функций сохраняют generic/reference type expressions:

~~~reaper
craft identity<T>(value: T) -> T {
    yield value
}

craft borrow(value: &Item) -> &Item {
    yield value
}

craft wrap(value: Result<List<i16>, Text>) -> Option<i16> {
    yield none()
}
~~~

`->` после закрывающей скобки сигнатуры `craft` токенизируется как разделитель возвращаемого типа. Flow-first arrow не меняется: он требует flow-профиль и сохраняет свои прежние правила.

Generic/reference type expressions сейчас являются metadata для статического анализа сигнатур. Это не означает, что появились пользовательские `struct`, `enum`, `trait`, `impl`, полноценный borrow checker или runtime representation произвольных generic types.

## 3. Семантика типов

Аннотированное значение в reference runtime хранится как `FixedInteger`, наследующий integer value и сохраняющий имя типа. Инициализация проверяет одновременно:

1. значение должно иметь точный целочисленный runtime type (bool и float не принимаются);
2. значение должно находиться в диапазоне объявленной ширины;
3. значение FixedInteger от другого fixed-width типа не приводится неявно.

Для `vary` эти правила действуют также при каждом `change`. Тип значения остаётся неизменным на протяжении жизни binding.

Числовые операции с фиксированными операндами выполняются с проверкой результата до его фиксации. Переполнение и смешение двух различных fixed-width типов завершаются ошибкой. В рамках reference engines целочисленные литералы, совместимые с диапазоном соседнего фиксированного операнда, могут участвовать в операции без отдельного cast. Присваивание между различными объявленными типами всё равно запрещено.

Необозначенные значения продолжают использовать прежнюю динамическую модель и не получают автоматически ширину `i64`.

## 4. Type checker и диагностика

Статический анализ проверяет аннотированные объявления, числовые литералы, соответствие типа при `change` и арифметику фиксированной ширины.

| Код | Значение |
|---|---|
| `RPR-T0010` | неизвестный или неподдерживаемый тип local annotation |
| `RPR-T0011` | литерал вне диапазона declared fixed-width type |
| `RPR-T0012` | несовместимые фиксированные типы или арифметические операнды |

Проверка остаётся консервативной для неизвестных host/module values. Она не доказывает корректность всех операций в программе и не заменяет runtime checks.

## 5. IR и исполнение

Lowerer передаёт третье поле в аргументе `DEFINE`:

~~~text
DEFINE (name, mutable, fixed_type)
~~~

IR verifier принимает только поддерживаемые fixed-width identifiers. Bytecode assembler сохраняет аргумент без преобразования. VM и tree-walk interpreter передают declared type в Environment. Environment валидирует значение при определении binding и при переназначении.

Обе reference engines обязаны выдавать одинаковый результат и одинаково отказывать на некорректной операции. Сквозные тесты покрывают AST, сериализацию IR, границы типов, смешение ширин, переполнение и tree-walk/VM parity.

## 6. Ограничения

- Аннотации локальных переменных, generic type expression parsing и fixed-width values не означают полной статической типизации всего Reaper.
- Runtime enforcement параметров функций, полнофункциональная generic monomorphization, пользовательские aggregate types, ownership/borrow checking и effect-aware IR остаются отдельными работами.
- Native C17 parser, typed IR lowering и AOT backend пока не заявляют parity с этими конструкциями.
- Пользовательские cast/bitcast и reinterpretation не вводятся; неявного сужения нет.

## 7. Проверки

~~~sh
python -m unittest tests.test_typed_bindings tests.test_typecheck -v
python -m unittest tests.test_compiler -v
python -m reaper --check examples/flow.rpr
~~~

Результаты общей CI-проверки PR являются окончательным gate. Наличие grammar, metadata или успешного структурного IR validation отдельно не считается доказательством backend parity.
