"""Local-only coding assistant built from Reaper's own language services.

No model server, network transport, API key, external provider or downloaded
weights are used. The current implementation provides deterministic intent
routing, source analysis, formatting and a small set of validated code recipes.
It deliberately reports unsupported free-form generation instead of pretending
that the repository already ships a trained autoregressive model.
"""
from __future__ import annotations

from dataclasses import dataclass
import re
from typing import Any

from .formatter import format_document
from .language_service import LanguageService
from .parser import parse
from .errors import ReaperError
from .typecheck import TypeChecker
from .rvoid_runtime import RVoidCodeRuntime, RVoidError, default_model_path
from .rvoid_transformer import RVoidTransformer, RVoidTransformerError, default_transformer_path


MAX_PROMPT_CHARS = 16_000
MAX_CONTEXT_CHARS = 48_000
MAX_RESPONSE_CHARS = 120_000


@dataclass(frozen=True)
class AssistantReply:
    """Local assistant result shown in the reviewable Studio preview."""

    reply: str
    code: str = ""
    filename: str = ""
    language: str = "reaper"


def _contains(text: str, *needles: str) -> bool:
    return any(needle in text for needle in needles)


def _safe_identifier(value: str) -> str:
    candidate = re.sub(r"[^\w]", "_", value.strip(), flags=re.UNICODE)
    candidate = re.sub(r"_+", "_", candidate).strip("_")
    if not candidate:
        return "generated_function"
    if candidate[0].isdigit():
        candidate = "generated_" + candidate
    return candidate[:80]


def _function_name(prompt: str) -> str:
    text = prompt.casefold()
    stop_words = {"которая", "который", "которое", "которые", "that", "which", "to", "для"}
    patterns = (
        r"(?:функц\w*|function|craft)\s+([^\W\d]\w*)",
        r"(?:назв\w*\s+|name\s+)([^\W\d]\w*)",
    )
    for pattern in patterns:
        match = re.search(pattern, prompt, re.IGNORECASE | re.UNICODE)
        if match and match.group(1).casefold() not in stop_words:
            return _safe_identifier(match.group(1))
    for markers, name in (
        (("factorial", "факториал"), "factorial"),
        (("fibonacci", "фибонач"), "fibonacci"),
        (("square", "квадрат"), "square"),
        (("double", "удво"), "double"),
        (("increment", "увелич", "прибав"), "increment"),
        (("sum", "сумм"), "sum_values"),
        (("greet", "привет"), "greet"),
    ):
        if _contains(text, *markers):
            return name
    return "generated_function"


def _function_body(prompt: str) -> tuple[str, str]:
    text = prompt.casefold()
    if _contains(text, "factorial", "факториал"):
        return (
            "    when value < 0 {\n"
            "        yield nothing\n"
            "    }\n"
            "    vary result := 1\n"
            "    vary index := 2\n"
            "    loop while index <= value {\n"
            "        change result := result * index\n"
            "        change index := index + 1\n"
            "    }\n"
            "    yield result",
            "Локальный рецепт: факториал с проверкой отрицательного входа и ограниченным циклом.",
        )
    if _contains(text, "fibonacci", "фибонач", "фибоначи"):
        return (
            "    when value <= 0 {\n"
            "        yield []\n"
            "    }\n"
            "    vary values := []\n"
            "    vary previous := 0\n"
            "    vary current := 1\n"
            "    vary index := 0\n"
            "    loop while index < value {\n"
            "        change values := push(values, previous)\n"
            "        make next_value := previous + current\n"
            "        change previous := current\n"
            "        change current := next_value\n"
            "        change index := index + 1\n"
            "    }\n"
            "    yield values",
            "Локальный рецепт: последовательность Фибоначчи без рекурсивного вызова.",
        )
    if _contains(text, "square", "квадрат"):
        return "    yield value * value", "Локальный рецепт: квадрат аргумента."
    if _contains(text, "double", "удво", "удва"):
        return "    yield value * 2", "Локальный рецепт: удвоение аргумента."
    if _contains(text, "increment", "увелич", "прибав"):
        match = re.search(r"(?:на|by)\s+(-?\d+)", text)
        amount = match.group(1) if match else "1"
        return f"    yield value + {amount}", "Локальный рецепт: прибавление заданного числа."
    if _contains(text, "sum", "сумм"):
        return "    yield sum(values)", "Локальный рецепт: сумма элементов списка."
    if _contains(text, "greet", "привет"):
        return '    yield "Привет, " ++ name', "Локальный рецепт: приветствие по имени."
    return (
        "    yield value",
        "Создана базовая функция-проходчик. Уточните алгоритм, чтобы выбрать специализированный локальный рецепт.",
    )


class ReaperChatAssistant:
    """Offline assistant combining Reaper language services with RVoid Code."""

    VERSION = "reaper.local-code-assistant.v1"

    def __init__(self) -> None:
        try:
            self.rvoid = RVoidCodeRuntime.load(default_model_path())
        except (OSError, RVoidError):
            self.rvoid = RVoidCodeRuntime.bootstrap()
        try:
            self.rvoid_transformer: RVoidTransformer | None = RVoidTransformer.load(default_transformer_path())
        except (OSError, RVoidTransformerError):
            self.rvoid_transformer = None

    def train_project(self, root: str, *, output_path: str | None = None):
        """Keep the compact v1 continuation model available for older workflows."""
        report = self.rvoid.train_directory(root, append=True)
        path = self.rvoid.save(output_path)
        return report, path, self.rvoid.info()

    def train_transformer_project(
        self,
        root: str,
        *,
        output_path: str | None = None,
        steps: int = 100,
        progress=None,
    ):
        """Fine-tune the local decoder-only Transformer on an explicitly selected project."""
        model = self.rvoid_transformer or RVoidTransformer()
        report = model.train_directory(root, steps=steps, progress=progress)
        artifact = model.save(output_path)
        self.rvoid_transformer = model
        return report, artifact, model.info()

    def capabilities(self) -> tuple[str, ...]:
        return (
            "локальный разбор запросов и маршрутизация намерений",
            "анализ синтаксиса и типов через канонический Reaper frontend",
            "индексация символов и функций в открытом исходнике",
            "детерминированное форматирование Reaper-кода",
            "генерация проверяемых шаблонов: функция, факториал, Фибоначчи, квадрат, сумма, приветствие",
            "совместимая локальная RVoid Code v1 модель для короткого completion",
            "полноценный локальный decoder-only Transformer: causal GQA, RoPE, RMSNorm и SwiGLU",
            "обучение нейронных весов через backpropagation и AdamW на локальном корпусе",
            "byte-level UTF-8 токенизатор с представлением новых идентификаторов и конструкций",
            "поколенческая генерация целых Reaper source units из задачи, а не только n-граммное продолжение",
            "автоматическое сохранение и SHA-256 проверка локального Transformer checkpoint",
            "выборочное чтение исходников проекта без отправки данных наружу",
            "проверка сгенерированной программы каноническим Parser и TypeChecker до предпросмотра",
            "никаких сетевых запросов, внешних AI-провайдеров, скачиваемых весов или API-ключей",
        )

    @staticmethod
    def _analyze(source: str, source_name: str) -> dict[str, Any]:
        if len(source) > MAX_CONTEXT_CHARS:
            raise ValueError(f"Контекст превышает локальный лимит {MAX_CONTEXT_CHARS} символов.")
        uri = "reaper-local://" + re.sub(r"[^A-Za-z0-9_.-]", "_", source_name or "editor.rpr")
        service = LanguageService(workers=1)
        try:
            service.open(uri, source, version=1)
            analysis = service.analyze(uri)
            tree = parse(source, source_name or "<editor>")
            checked = TypeChecker(source_name or "<editor>").check(tree)
            return {
                "tree": tree,
                "symbols": tuple(analysis.symbols),
                "diagnostics": tuple(analysis.diagnostics),
                "type_diagnostics": tuple(checked.diagnostics),
            }
        finally:
            service.close(uri)
            service.shutdown()

    @staticmethod
    def _diagnostic_report(analysis: dict[str, Any]) -> str:
        diagnostics = analysis["diagnostics"]
        if not diagnostics:
            return "Ошибок синтаксиса и типов не найдено."
        lines = []
        for item in diagnostics[:40]:
            location = getattr(item, "span", None)
            row = getattr(location, "line", 0) + 1
            column = getattr(location, "start", 0) + 1
            lines.append(
                f"{getattr(item, 'severity', 'info').upper()} "
                f"{getattr(item, 'code', 'RPR-UNKNOWN')} "
                f"({row}:{column}): {getattr(item, 'message', str(item))}"
            )
        if len(diagnostics) > len(lines):
            lines.append(f"…ещё диагностик: {len(diagnostics) - len(lines)}")
        return "\n".join(lines)

    @staticmethod
    def _summary(analysis: dict[str, Any]) -> str:
        tree = analysis["tree"]
        statements = tuple(tree.children or ())
        symbols = analysis["symbols"]
        functions = [item.name for item in symbols if item.kind == "function"]
        variables = [item.name for item in symbols if item.kind == "variable"]
        rows = [
            f"Верхнеуровневых конструкций: {len(statements)}",
            f"Функций: {len(functions)}" + (f" ({', '.join(functions[:20])})" if functions else ""),
            f"Переменных: {len(variables)}" + (f" ({', '.join(variables[:20])})" if variables else ""),
            f"Диагностик: {len(analysis['diagnostics'])}",
        ]
        return "\n".join(rows)

    def _validate_generated(self, code: str, filename: str) -> str | None:
        try:
            tree = parse(code, filename)
            checked = TypeChecker(filename).check(tree)
        except (ReaperError, ValueError, RecursionError) as error:
            return str(error)
        errors = [item for item in checked.diagnostics if item.severity == "error"]
        if errors:
            return "\n".join(
                f"{item.code} ({item.line}:{item.column}): {item.message}"
                for item in errors[:12]
            )
        return None

    def ask(
        self,
        prompt: str,
        *,
        history: list[dict[str, str]] | None = None,
        source_context: str = "",
        source_name: str = "",
    ) -> AssistantReply:
        request = str(prompt).strip()
        if not request:
            raise ValueError("Введите запрос для Reaper Chat.")
        if len(request) > MAX_PROMPT_CHARS:
            raise ValueError(f"Запрос превышает лимит {MAX_PROMPT_CHARS} символов.")

        text = request.casefold()
        source = str(source_context or "")
        analysis: dict[str, Any] | None = None
        if source.strip():
            try:
                analysis = self._analyze(source, source_name or "editor.rpr")
            except (ReaperError, ValueError, RecursionError) as error:
                analysis = {"analysis_error": str(error), "diagnostics": (), "symbols": ()}

        if _contains(text, "возможност", "capabilities", "что умеешь", "что можешь"):
            return AssistantReply(
                "Reaper Chat работает полностью локально. Доступные функции:\n- "
                + "\n- ".join(self.capabilities())
                + "\n\nRVoid Code v1: " + str(self.rvoid.info()) + "\n"
                + "RVoid Transformer: " + str(
                    self.rvoid_transformer.info() if self.rvoid_transformer is not None
                    else {"trained": False, "architecture": "decoder_only_transformer", "network": False}
                ) + "\n"
                + "Transformer обучается на выбранном локальном корпусе; без обученного checkpoint генерация отключена. "
                + "Встроенных или скачиваемых pretrained-весов нет.",
            )

        intent, confidence = self.rvoid.classify_intent(request)
        if intent == "continue" or _contains(text, "продолжи код", "дополни код", "продолжение кода", "continue code", "complete source"):
            if not source.strip():
                return AssistantReply(
                    "Для продолжения RVoid нужен исходный код в редакторе. Выделите незавершённый фрагмент или откройте файл.",
                )
            try:
                if self.rvoid_transformer is not None and self.rvoid_transformer.trained:
                    generated = self.rvoid_transformer.generate(
                        source, max_new_tokens=512, temperature=0.45, top_k=24
                    )
                    generated_token_count = generated.generated_tokens
                    model_label = "RVoid Transformer"
                else:
                    generated = self.rvoid.complete(source, max_tokens=96, temperature=0.0, top_k=16)
                    generated_token_count = generated.token_count
                    model_label = "RVoid Code v1"
            except (RVoidError, RVoidTransformerError) as error:
                return AssistantReply("RVoid не смог продолжить исходник: " + str(error))
            candidate = source + generated.text
            if not generated.text.strip():
                return AssistantReply(
                    "RVoid не нашёл подходящего продолжения в текущей локальной модели. "
                    "Обучите модель на проекте с похожим кодом или добавьте больше контекста.",
                )
            validation_error = self._validate_generated(candidate, source_name or "<rvoid-continuation>")
            if validation_error:
                return AssistantReply(
                    "RVoid сгенерировал продолжение, но Parser/TypeChecker его отклонили. "
                    "Ничего не применено. Диагностика:\n" + validation_error,
                )
            filename = source_name.replace("\\", "/").rsplit("/", 1)[-1] if source_name else "continued.rpr"
            return AssistantReply(
                f"{model_label} локально продолжил исходник ({generated_token_count} токенов; "
                f"intent confidence {confidence:.2f}). Полный текст прошёл Parser и TypeChecker. "
                "Проверьте результат в предпросмотре.",
                candidate,
                filename,
                "reaper",
            )

        if _contains(text, "формат", "format code", "форматируй"):
            if not source.strip():
                return AssistantReply("Откройте исходник в редакторе: локальному форматтеру нужен текст документа.")
            try:
                formatted = format_document(source)
            except (ValueError, ReaperError) as error:
                return AssistantReply("Форматирование остановлено без изменения документа:\n" + str(error))
            return AssistantReply(
                "Исходник отформатирован внутренним форматтером Reaper. Ничего не изменено в файле; проверьте предпросмотр.",
                formatted,
                (source_name.rsplit("/", 1)[-1] if source_name else "formatted.rpr"),
                "reaper",
            )

        if _contains(text, "проверь", "провер", "diagnos", "ошиб", "ошибк", "debug", "исправ"):
            if not source.strip():
                return AssistantReply("Для локальной диагностики откройте исходник в редакторе.")
            if analysis and analysis.get("analysis_error"):
                return AssistantReply("Не удалось построить анализ AST:\n" + analysis["analysis_error"])
            return AssistantReply(self._diagnostic_report(analysis or {}))

        if _contains(text, "объясн", "explain", "что делает", "проанализ", "анализ"):
            if not source.strip():
                return AssistantReply("Откройте исходный файл в редакторе, чтобы я разобрал его локально.")
            if analysis and analysis.get("analysis_error"):
                return AssistantReply("Не удалось построить AST:\n" + analysis["analysis_error"])
            return AssistantReply("Структурный разбор исходника:\n" + self._summary(analysis or {}))

        if _contains(text, "список функций", "functions", "символ", "symbols"):
            if not analysis:
                return AssistantReply("Откройте исходник в редакторе, чтобы показать локальный индекс символов.")
            names = [f"{item.kind}: {item.name}" for item in analysis["symbols"]]
            return AssistantReply("Локальный индекс символов:\n" + ("\n".join(names[:100]) if names else "Объявлений не найдено."))

        if _contains(text, "создай", "создать", "напиши", "сгенер", "добавь", "реализуй", "write", "create", "implement", "generate"):
            if _contains(text, "функц", "function", "craft", "factorial", "факториал", "fibonacci", "фибонач", "square", "квадрат", "double", "удво", "sum", "сумм", "greet", "привет"):
                name = _function_name(request)
                existing = {item.name for item in (analysis or {}).get("symbols", ())}
                if name in existing:
                    name = name + "_generated"
                body, rationale = _function_body(request)
                parameter = "name" if _contains(text, "greet", "привет") else (
                    "values" if _contains(text, "sum", "сумм") else "value"
                )
                code = f"craft {name}({parameter}) {{\n{body}\n}}\n"
                validation_error = self._validate_generated(code, source_name or "<reaper-chat>")
                if validation_error:
                    return AssistantReply("Встроенный валидатор отклонил сгенерированный фрагмент:\n" + validation_error)
                return AssistantReply(
                    rationale + "\nФрагмент разобран каноническим парсером и проверен TypeChecker. Это локальный проверяемый рецепт, а не ответ облачной или внешней модели.",
                    code,
                    name + ".rpr",
                    "reaper",
                )

        if _contains(text, "создай", "создать", "напиши", "сгенер", "добавь", "реализуй", "write", "create", "implement", "generate"):
            if self.rvoid_transformer is None or not self.rvoid_transformer.trained:
                return AssistantReply(
                    "Свободная генерация целых программ через RVoid Transformer ещё не реализована для этой установки: "
                    "сначала обучите Transformer на локальном корпусе через кнопку «Обучить RVoid Transformer…». "
                    "Облачные модели и скачиваемые веса не используются."
                )
            try:
                generated_program = self.rvoid_transformer.generate_program(
                    request, max_new_tokens=4096, temperature=0.65, top_k=32
                )
            except RVoidTransformerError as error:
                return AssistantReply("RVoid Transformer остановил генерацию: " + str(error))
            code = generated_program.text.strip()
            if not code:
                return AssistantReply("RVoid Transformer не выдал программу. Увеличьте локальный корпус и повторите обучение.")
            if len(code) > MAX_CONTEXT_CHARS:
                return AssistantReply("RVoid Transformer превысил лимит размера предпросмотра; результат не применён.")
            validation_error = self._validate_generated(code, source_name or "<rvoid-transformer>")
            if validation_error:
                return AssistantReply(
                    "RVoid Transformer построил кандидата, но Reaper Parser/TypeChecker его отклонили. "
                    "Ничего не вставлено и не сохранено. Диагностика:\\n" + validation_error
                )
            return AssistantReply(
                f"RVoid Transformer сгенерировал целую программу локально ({generated_program.generated_tokens} байт-токенов). "
                "Полный исходник принят Parser и TypeChecker. Это проверка структуры и типов, а не доказательство алгоритмической корректности; "
                "проверьте программу и тесты в предпросмотре.",
                code + "\\n",
                "generated_program.rpr",
                "reaper",
            )

        if source.strip() and analysis and not analysis.get("analysis_error"):
            return AssistantReply(
                "Я локально вижу текущий документ. " + self._summary(analysis)
                + "\n\nДоступны анализ, проверка, форматирование и локальные рецепты. "
                + "После обучения RVoid Transformer на корпусе проекта доступна генерация целых Reaper-программ с последующей проверкой Parser/TypeChecker.",
            )
        return AssistantReply(
            "Запрос обработан локальным маршрутизатором Reaper. Доступны анализ и проверяемые рецепты. "
            "Для свободной генерации целых программ сначала обучите RVoid Transformer на выбранном локальном корпусе; "
            "без обученного checkpoint модель честно не имитирует результат."
        )
