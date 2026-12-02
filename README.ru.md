# Reaper — язык программирования с композицией потоков

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## Пример

```reaper
craft double(value) {
    yield value * 2
}
make numbers := [1, 2, 3, 4]
make answer := numbers :: map(double) :: sum()
emit "answer = " ++ text(answer)
```

## Возможности

- **Python runtime:** лексер, парсер, интерпретатор, CLI, REPL, модули, замыкания, коллекции, учёт ресурсов, квоты, bytecode VM, профилирование и аудит с хеш-цепочкой.
- **Reaper Studio:** Windows-редактор с проверкой, запуском, отладкой, breakpoint, просмотром переменных и стека вызовов.
- **Нативный C17:** лексер, expression-парсер, AST с владением, проверяемые integer IR-операции и ограниченный lowering. Это ещё не полный интерпретатор; Python остаётся эталоном.
- **МОСТ:** точные русские псевдонимы ключевых слов REAPER 0.1 над тем же parser/runtime; отдельной семантики или runtime нет.
- **QCS 1.0:** самостоятельный frontend аппаратного синтаксиса: позиции исходника, frame parser, Pratt expressions и JSON AST. Не заменяет `.rpr` и не исполняет аппаратные операции. Команда: `reaper-qcs check examples/qcs_irq.qcs`.
- **Реестр MOST 666:** 666 контрактов API (147 существующих спецификаций + 519 предложений), source inventory и валидатор. Это каталог спецификаций, а не 666 готовых функций.
- **Системы и interop:** Embedded C, профили MCU и бюджеты памяти; opt-in Pytyliki C ABI v1; 66 языков/toolchain, 14 архитектурных профилей и проверяемая матрица MOST 20×20.

## Запуск

Нужен Python 3.10+, сторонние runtime-зависимости отсутствуют.

```bash
git clone https://github.com/Ivan-VHS/Reaper.git
cd Reaper
python -m reaper examples/flow.rpr
python -m reaper --check examples/flow.rpr
python -m reaper --repl
python -m pip install -e .
python -m unittest discover -s tests -v
```

Reaper Studio в Windows: `python reaper_desktop.py`.

## Сборка C17

## Сборка нативного ядра C17

Требуются CMake и компилятор с поддержкой C17.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/reaper-c --tokens examples/hello.rpr
./build/reaper-c --evolution-status
```

## Архитектура и ограничения

Python остаётся исполняемым эталоном до подтверждения нативного паритета. Managed heap — учёт поверх аллокатора Python, не физический аллокатор и не лимит RSS. Нативный FFI исполняет доверенный ABI-совместимый код внутри процесса. Поиск toolchain проверяет `PATH`, но не устанавливает компиляторы. МОСТ разрешает имена в канонические символы REAPER; QCS-разбор не доказывает аппаратные контракты.

## Документация

[Anatidae UI/UX](docs/UI_UX_SYSTEM.md) · [12 принципов анимации](docs/DISNEY_MOTION_SYSTEM.md) · [Язык](LANGUAGE.md) · [QCS frontend](docs/QCS_FRONTEND.md) · [Реестр MOST 666](docs/MOST_FUNCTIONS_666.md) · [Спецификация МОСТ](docs/MOST_LANGUAGE_SPEC.md) · [Runtime](docs/RUNTIME_PLATFORM.md) · [Инженерный стандарт](docs/UNIFIED_ENGINEERING_STANDARD.md)

Важно: managed heap — это учёт и сборка достижимости поверх Python allocator с оценкой sys.getsizeof, а не самостоятельный физический allocator. Bytecode VM пока работает в Python reference runtime. Нативное C17 ядро не заявляется как VM с полным паритетом. C ABI работает в процессе и загружает только доверенные библиотеки; ctypes не гарантирует переносимый физический dlclose.

## Нативное desktop-приложение

[Apache License 2.0](LICENSE)
