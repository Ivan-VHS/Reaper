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
    """Offline assistant using the canonical Reaper frontend and verified recipes."""

    VERSION = "reaper.local-code-assistant.v1"

    def capabilities(self) -> tuple[str, ...]:
        return (
            "локальный разбор запросов и маршрутизация намерений",
            "анализ синтаксиса и типов через канонический Reaper frontend",
            "индексация символов и функций в открытом исходнике",
            "детерминированное форматирование Reaper-кода",
            "генерация проверяемых шаблонов: функция, факториал, Фибоначчи, квадрат, сумма, приветствие",
            "проверка сгенерированного фрагмента перед показом",
            "никаких сетевых запросов, API-ключей или внешних AI-провайдеров",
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
                + "\n\nПолноценная генеративная Transformer-модель и обученные веса в текущем репозитории пока не поставляются.",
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

        if source.strip() and analysis and not analysis.get("analysis_error"):
            return AssistantReply(
                "Я локально вижу текущий документ. " + self._summary(analysis)
                + "\n\nПока доступны проверка, структурное объяснение, индекс символов, форматирование и проверяемые Reaper-рецепты. "
                + "Для произвольной генерации по любому описанию нужна собственная обученная RVoid Code модель; её веса и полноценный Transformer runtime пока отсутствуют в репозитории.",
            )
        return AssistantReply(
            "Запрос обработан локальным маршрутизатором Reaper. Для безопасной генерации сейчас поддерживаются проверяемые рецепты Reaper-функций и анализ открытого исходника. "
            "Уточните алгоритм или откройте файл в Studio. Произвольная генеративная модель RVoid Code пока не поставляется."
        )
