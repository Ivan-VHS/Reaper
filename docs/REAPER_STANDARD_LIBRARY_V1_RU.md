# Reaper Standard Library v1

**Статус:** первый подключённый набор модулей над runtime API. Это не заявление о завершённой полноте всей стандартной библиотеки.

## Принцип

Стандартная библиотека Reaper — набор версионируемых исходных модулей `.rpr`, импортируемых явно. Импорт чистого модуля не должен открывать файл, сеть, процесс, FFI или другое внешнее право. Эффекты возникают только при вызове соответствующей функции; отказ capability должен происходить до host-операции.

Примеры:

```reaper
import "stdlib/numeric.rpr" as numeric
import "stdlib/collections.rpr" as collections
import "stdlib/text.rpr" as textlib

emit numeric["greatest_common_divisor"](84, 30)
emit collections["take_items"]([10, 20, 30, 40], 2)
emit textlib["uppercase"]("Reaper")
```

## Модули

| Модуль | Назначение | Внешние эффекты |
|---|---|---|
| `stdlib/core.rpr` | тип значения, безопасное преобразование числа, проверка конечности, разбор RFC 3339 | нет |
| `stdlib/option.rpr` | `Option`: создание, проверка, извлечение и fallback | нет |
| `stdlib/result.rpr` | `Result`: success/failure, map/bind/recover, zip | нет |
| `stdlib/numeric.rpr` | min/max/clamp, знак, чётность, GCD/LCM, mean, деление Евклида | нет |
| `stdlib/collections.rpr` | bounded map/filter/fold, срезы, chunk, flatten, unique, partition | нет |
| `stdlib/text.rpr` | размер, trim/case, split/join/replace, поиск префикса/суффикса | нет |
| `stdlib/json.rpr` | строгий JSON encode/decode и файловые адаптеры | filesystem для файловых функций |
| `stdlib/io.rpr` | управляемые текстовые файловые дескрипторы и гарантированное закрытие через with | filesystem |
| `stdlib/path.rpr` | абсолютный путь, join, имя, расширение и проверки типа пути | filesystem |
| `stdlib/system.rpr` | существующий системный набор: budgets, reconciliation, latency, guarded mutation | зависит от операции |

Все значения и коллекции проходят через текущие ограничения runtime: шаги, глубина вызовов, размер текста, количество элементов, heap и открытые ресурсы. Точные значения задаются параметрами Interpreter/CLI; библиотека не увеличивает их автоматически.

## Компиляция и исполнение

На 26 декабря 2026 года у Reaper есть несколько различающихся путей:

- `reaper run` / обычный запуск: reference tree-walk или bytecode VM;
- `reaper build app.rpr`: host AOT-путь для поддерживаемого подмножества языка; генерирует C17 и использует GCC/Clang-compatible компилятор;
- `reaper compile app.rpr --emit-c out.c`: Reaper-authored компилятор с текущим ограниченным CFG/scalar-профилем.

Это разные backend-профили. Успешный импорт в интерпретаторе не означает, что модуль поддержан native AOT. AOT обязан завершаться диагностикой на неподдерживаемом узле, а не подменять его другим исполнением.

## Safety baseline

- Нет shell-string запуска в native build orchestration: компилятор вызывается аргументным массивом.
- Native runtime проверяет целочисленное переполнение, деление на ноль, лимиты heap/string/array и шаги выполнения.
- FFI отключён по умолчанию и требует явного `--allow-native-ffi`.
- Файлы доступны через managed handles; `with_text_file` закрывает ресурс в `finally` runtime wrapper.
- JSON codec отвергает duplicate keys и NaN/Infinity.
- Content-addressed native build cache проверяет manifest и SHA-256 перед повторным использованием.
- Эти свойства не равны полной изоляции процесса, доказанной memory safety или sandbox. Для недоверенного кода нужны отдельный sandbox/OS policy и capability allowlist.

## Что ещё не закрыто

Следующие крупные части не объявляются готовыми этим выпуском: стабильная семантическая parity между tree-walk/VM/native AOT/self-host compiler; полная поддержка generics, ownership, async/concurrency, network/process/crypto APIs из Reaper source; полноценная API/ABI версия для всех модулей; Python-free bootstrap; cross-target object/linker/loader; дифференциальный corpus и fuzzing по всему языку.

Следующий стандартный этап — формальный API manifest с сигнатурами/effects для каждого модуля, тесты всех exported функций, пакетные тесты wheel/sdist, а также differential tests между reference runtime, VM и native backend.
