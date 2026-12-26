# Reaper Standard Library v1

**Статус:** первый подключённый, версионированный набор модулей поверх runtime API. Это рабочая база и начальная поверхность стандартной библиотеки, но не заявление о полной стандартизации языка или production-ready полноте всех backend.

## Принципы

Стандартная библиотека Reaper состоит из исходных модулей `.rpr`, импортируемых явно. Простое объявление импорта загружает и проверяет модуль; внешние действия выполняются только при вызове соответствующей функции. Namespace `stdlib/` зарезервирован: проектный файл с таким же именем не может подменить установленный модуль.

Runtime сохраняет ограничения шагов, глубины вызовов, размера текста, количества элементов, heap и числа открытых ресурсов. Модули не должны обходить эти пределы.

## Модули

| Модуль | Поверхность API | Эффекты |
|---|---|---|
| `stdlib/core.rpr` | kind, text conversion, finite values, checked parse results | нет |
| `stdlib/option.rpr` | Option: some/none, проверка, unwrap, fallback | нет |
| `stdlib/result.rpr` | Result: success/failure, map/bind/recover, zip | нет |
| `stdlib/numeric.rpr` | min/max/clamp, знак, целочисленные проверки, GCD/LCM, mean, Euclidean division | нет |
| `stdlib/collections.rpr` | bounded map/filter/fold, take/drop/chunk, flatten, unique, reverse, sort, partition | нет |
| `stdlib/text.rpr` | length, trim/case, split/join/replace, contains/prefix/suffix | нет |
| `stdlib/json.rpr` | строгий JSON encode/decode и файловые адаптеры | filesystem для файловых функций |
| `stdlib/io.rpr` | managed text handles, чтение/запись, закрытие через `with_text_file` | filesystem |
| `stdlib/path.rpr` | path join/name/stem/suffix, exists/is_file/is_directory | filesystem metadata |
| `stdlib/crypto.rpr` | SHA-256, HMAC-SHA256, constant-time equality, CSPRNG-backed random values | randomness |
| `stdlib/time.rpr` | Unix/monotonic nanoseconds, UTC RFC3339, bounded sleep, timestamp parse | clock |
| `stdlib/system.rpr` | budgets, reconciliation, guarded mutation, revision/latency helpers | host/system API |

Публичные exports и объявленная версия модулей перечислены в `reaper/stdlib/manifest.v1.json`. Этот manifest проверяется тестом против фактически загруженных exports.

Пример:

```reaper
import "stdlib/numeric.rpr" as numeric
import "stdlib/collections.rpr" as collections
import "stdlib/text.rpr" as textlib
import "stdlib/crypto.rpr" as crypto

emit numeric["greatest_common_divisor"](84, 30)
emit collections["take_items"]([10, 20, 30, 40], 2)
emit textlib["uppercase"]("Reaper")
emit crypto["sha256"]("hello")
```

## Сборка и backend

В проекте сейчас есть три разных пути, и у них разные границы поддержки:

1. Обычный Reaper runtime (tree-walk reference runtime и bytecode VM) — наиболее широкий исполняемый путь. Их семантика всё ещё нуждается в полном differential conformance corpus.
2. `reaper build app.rpr -O2` — host AOT backend. Он проверяет поддерживаемый поднабор Reaper, генерирует C17 и вызывает GCC/Clang-compatible compiler. Есть оптимизации 0/1/2/3/s, атомарная публикация бинарника и content-addressed cache с проверкой SHA-256. Unsupported syntax/types должны давать диагностику, а не молча переходить в интерпретатор.
3. `reaper compile app.rpr --emit-c out.c` или `--native out` — Reaper-authored CFG compiler. Это отдельный self-host path с пока ограниченным scalar/control-flow профилем; он ещё не является компилятором всего языка.

Native build использует предупреждения компилятора как ошибки там, где настроено, C17 strict flags и `-fstack-protector-strong`. Это повышает базовую защиту native stack, но не устраняет все классы ошибок и не делает генерируемый процесс изолированным.

### Измерение производительности

Запуск benchmark:

```sh
python benchmarks/reaper_runtime_bench.py --iterations 100000 --rounds 5 --optimization 2
```

Измеритель проверяет корректность результата и сообщает медиану tree-walk, VM, native build time и native execution time, а также фактические speedup ratios. Он намеренно не навязывает пороги CI: runner load и разные компиляторы делают абсолютные цифры нестабильными. Пока benchmark не запущен на целевых машинах, никакой конкретный коэффициент ускорения не заявляется.

## Границы безопасности

- Native build orchestration вызывает компилятор массивом аргументов, без shell-string интерпретации.
- C17 runtime проверяет signed/unsigned overflow, деление на ноль, размеры коллекций/строк/heap и шаги исполнения.
- Строки и коллекции имеют runtime ceilings; модули используют эти bounded API, а не отдельный неограниченный allocator.
- FFI выключен по умолчанию и требует явного `--allow-native-ffi`.
- Текстовые файлы открываются через resource manager; `with_text_file` закрывает handle через `finally`, в том числе при исключении callback.
- JSON codec отвергает duplicate keys и NaN/Infinity.
- SHA-256/HMAC используют стандартные host primitives; случайные токены используют системный CSPRNG через `secrets`, сравнение MAC/токенов может выполняться через `constant_time_equal`. Эти helpers не заменяют проверенный протокол аутентификации, KDF или управление ключами.
- `stdlib/` загружается только из package root, с проверкой выхода разрешённого пути; project-local shadowing запрещён.
- Typechecker маркирует файловые, clock и randomness эффекты, но на текущем этапе эти метки являются статической информацией/контрактами. Полная runtime capability allowlist и ОС-песочница для недоверенного кода ещё не реализованы.
- Ни stack protector, ни heap limit, ни managed IO по отдельности не означают memory safety, process isolation или доказанную безопасность компилятора.

## Что не считается закрытым

Эта ветка не заявляет готовность полной грамматики и семантики Reaper в каждом backend. Открытые направления: parity tree-walk/VM/native/self-host, полные generics и trait system в native codegen, полноценная ownership/borrow model, decimal/floating and rich collection lowering, object files/linker/loader и Python-free bootstrap, async/concurrency, сетевой стек и process APIs в стандартной библиотеке, универсальная capability sandbox, cross-compilation matrix, fuzzing и differential corpus.

Production-критерий для следующих релизов: одна спецификация поведения, conformance suite на каждый публичный builtin, differential tests на каждый backend, fuzz/property tests, wheel/sdist install tests на Windows/Linux/macOS, воспроизводимые benchmark baselines на целевом hardware и независимый security review.

