"""Stable, source-aware diagnostic codes shared by Reaper's CLI and editors."""
from __future__ import annotations
from dataclasses import asdict, dataclass
import re
from .errors import FAILURE_KINDS, ExecutionLimitError, LexError, ParseError, ReaperError, ReaperRuntimeError
from .maza import MazaError

_DEFINITIONS = {
    "RPR-E0000": {"code":"RPR-E0000","severity":"error","title":"Unclassified Reaper error","summary":"Reaper stopped because an operation failed without a more specific diagnostic category.","causes":"A new error type may not yet have a dedicated diagnostic entry.","help":"Read the original message and report the missing classification so the registry can be extended."},
    "RPR-E0001": {"code":"RPR-E0001","severity":"error","title":"Invalid source character or token","summary":"The lexer found a character or token that is not part of the current Reaper grammar.","causes":"A typographical error, unsupported symbol, or unfinished string literal.","help":"Check the highlighted character, quote strings correctly, and use an operator supported by this Reaper version."},
    "RPR-E0013": {"code":"RPR-E0013","severity":"error","title":"Invalid Reaper syntax","summary":"The token sequence does not form a statement or expression accepted by the parser.","causes":"A missing delimiter, malformed declaration, unsupported reserved construction, or missing statement boundary.","help":"Inspect the reported token and the expression immediately before it. Add the required delimiter or newline, or rewrite the construct using syntax supported by the current grammar."},
    "RPR-E0014": {"code":"RPR-E0014","severity":"error","title":"Unexpected closing delimiter","summary":"A closing parenthesis, bracket, or brace has no matching opener at this location.","causes":"An extra closing delimiter or an earlier opener closed in the wrong order.","help":"Match each closing delimiter to the most recent compatible opener; remove the extra closer or correct the nesting."},
    "RPR-E0100": {"code":"RPR-E0100","severity":"error","title":"Runtime operation rejected","summary":"The interpreter rejected an operation while evaluating the program.","causes":"Invalid operand types, division by zero, an unavailable value, or a violated runtime contract.","help":"Check the reported operation and its input values. Handle absent or invalid values explicitly before retrying."},
    "RPR-E0101": {"code":"RPR-E0101","severity":"error","title":"Execution budget exceeded","summary":"The program exceeded a configured instruction or resource limit.","causes":"An unexpectedly large workload, a non-terminating loop, or a limit that is too low for the intended input.","help":"Reduce the input or simplify the loop. Increase the specific budget only after reviewing the resource cost."},
    "RPR-E0110": {"code":"RPR-E0110","severity":"error","title":"MAZA foundation operation failed","summary":"A live foundation could not be attached, resolved, refreshed or detached safely.","causes":"The local source is missing, invalid, exceeds a boundary, conflicts with an alias, or fails while being refreshed.","help":"Check the .rpr source path and export contract. A failed refresh preserves the last known-good namespace; inspect maza_status() and repair the source before retrying."},
    "RPR-EFF0001": {"code":"RPR-EFF0001","severity":"error","title":"Unknown effect name","summary":"A function declares an effect that is not part of the current Reaper effect vocabulary.","causes":"The name is misspelled or belongs to a later, unsupported effect vocabulary.","help":"Use one of the v1 effects: console, filesystem, network, clock, native, process, device, unsafe, allocate, or synchronize."},
    "RPR-EFF0002": {"code":"RPR-EFF0002","severity":"error","title":"Effect contract is incomplete","summary":"A function body or a called function requires an effect omitted from the caller's declared contract.","causes":"The function performs an effectful builtin or calls another function whose declared effects are not covered.","help":"Add the missing effect to the enclosing function's effects(...) contract. This declares a requirement; the runtime host must still grant the corresponding capability."},
    "RPR-EFF0003": {"code":"RPR-EFF0003","severity":"error","title":"Called function has no effect contract","summary":"A function with an explicit effect contract calls another function whose effect requirements are undeclared.","causes":"The callee omits effects(...), so callers cannot reason about its host interactions.","help":"Declare effects(...) on the callee. Use the inferred effect list in the diagnostic quick-fix, then review it as part of the function's public contract."},
    "RPR-O0001": {"code":"RPR-O0001","severity":"warning","title":"Owned resource leaves scope live","summary":"A known resource owner reaches a scope exit without release or transfer.","causes":"The resource may leak or its cleanup contract is incomplete.","help":"Release the resource exactly once, transfer ownership explicitly, or keep it within a scope whose cleanup is enforced."},
    "RPR-O0002": {"code":"RPR-O0002","severity":"error","title":"Linear resource copied","summary":"A resource owner is copied into another binding.","causes":"The handle represents unique ownership and cannot be aliased by assignment.","help":"Use a supported move into an uninitialized destination, or borrow the resource for the duration of a call."},
    "RPR-O0003": {"code":"RPR-O0003","severity":"error","title":"Resource kind mismatch","summary":"A release operation does not match the resource kind owned by the binding.","causes":"The wrong close/release operation was selected.","help":"Use the release operation matching the registered resource kind."},
    "RPR-O0004": {"code":"RPR-O0004","severity":"error","title":"Resource used after move or release","summary":"A resource binding is no longer a live owner.","causes":"The resource was moved, released, or has an ambiguous control-flow state.","help":"Use the new owner after a move, or do not use the resource after release."},
    "RPR-O0005": {"code":"RPR-O0005","severity":"error","title":"Live owner overwritten","summary":"A binding that still owns a resource is overwritten.","causes":"The previous resource would lose its unique owner.","help":"Release or move the current resource before assigning a replacement."},
    "RPR-O0006": {"code":"RPR-O0006","severity":"error","title":"Resource escapes an unverified call","summary":"A resource owner is passed to an unregistered or dynamically unresolved call.","causes":"The checker cannot establish whether the callee borrows, moves, or retains the handle.","help":"Register a typed dynamic-call contract with explicit ownership and effects, or use a known resource operation."},
    "RPR-O0007": {"code":"RPR-O0007","severity":"error","title":"Inconsistent ownership across branches","summary":"A resource has different ownership states at a control-flow merge.","causes":"One branch moves/releases the resource while another keeps using it or leaves it live.","help":"Make every branch release or transfer the resource consistently before the merge."},
    "RPR-O0008": {"code":"RPR-O0008","severity":"error","title":"Loop changes resource ownership","summary":"A loop body changes resource state across iterations.","causes":"A loop may move or release a resource on some iterations but not others.","help":"Move resource acquisition/release outside the loop or use an explicitly scoped resource per iteration."},
    "RPR-W0001": {"code":"RPR-W0001","severity":"warning","title":"Incomplete delimiter","summary":"The document contains an opening delimiter without a matching closer.","causes":"The user may still be typing, or the closing delimiter may have been omitted.","help":"Add the matching closing delimiter. This warning is intentionally non-fatal while editing an incomplete document."},

}

_FAILURE_TEXT = {
    "error": ("Generic runtime failure", "A runtime operation failed without a more specific classification.", "The operation returned an invalid state or violated a runtime contract.", "Inspect the operation and its inputs before retrying."),
    "bug": ("Program bug", "Program logic or implementation behaved incorrectly.", "An invalid assumption, incorrect branch, or implementation defect.", "Inspect the source and add a regression test before retrying."),
    "glitch": ("Transient glitch", "A temporary interruption prevented the operation from completing.", "A short-lived dependency, service, or transport disruption.", "Retry only through a bounded retry policy after checking whether the operation is safe to repeat."),
    "mistake": ("Input mistake", "The supplied input or requested operation is invalid.", "A malformed value, missing field, or incorrect user-supplied parameter.", "Correct the input; repeating the same operation will not resolve this failure."),
    "fault": ("Environment or resource fault", "An environment, dependency, or resource prevented the operation from completing.", "An unavailable resource, exhausted handle, dependency failure, or host condition.", "Restore the resource or environment, then retry only when the operation is safe to repeat."),
    "flaw": ("Design flaw", "A design assumption or invariant is not valid for this execution.", "A missing invariant, incomplete design constraint, or invalid model assumption.", "Review the design and strengthen the invariant before retrying."),
    "defect": ("Component defect", "A component did not satisfy its documented contract.", "An inconsistent interface, broken precondition, or invalid component result.", "Repair the component contract and add a conformance test."),
    "blunder": ("Usage blunder", "An API or operation was invoked in the wrong order or context.", "A call-order mistake, invalid lifecycle sequence, or API misuse.", "Correct the call sequence and verify the component lifecycle."),
    "screwup": ("Operational screwup", "An operational or procedural step was performed incorrectly.", "An incorrect procedure, deployment step, or manual operation.", "Correct the procedure and verify the resulting state before continuing."),
    "issue": ("Warning-level issue", "A condition requires triage but is classified as a warning.", "A degraded state or non-fatal condition that still needs attention.", "Triage the condition and decide whether it needs remediation."),
}
for _kind, _spec in FAILURE_KINDS.items():
    _title, _summary, _causes, _help = _FAILURE_TEXT[_kind]
    _DEFINITIONS[_spec["code"]] = {
        "code": _spec["code"],
        "severity": _spec["severity"],
        "title": _title,
        "summary": _summary,
        "causes": _causes,
        "help": _help,
    }

_UKRAINIAN_TEXT = {
    "RPR-E0000": (
        "Не класифікована помилка Reaper",
        "Reaper зупинився через помилку, для якої ще не визначено точнішу категорію.",
        "Для нового типу помилки може бракувати окремого запису в каталозі.",
        "Перегляньте початкове повідомлення та додайте відсутню категорію до реєстру діагностик.",
    ),
    "RPR-E0001": (
        "Неприпустимий символ або токен",
        "Лексер знайшов символ або токен, якого немає в поточній граматиці Reaper.",
        "Можлива описка, непідтримуваний символ або незавершений рядковий літерал.",
        "Перевірте виділений символ, закрийте рядкові літерали та використовуйте оператори, підтримані цією версією Reaper.",
    ),
    "RPR-E0013": (
        "Неправильний синтаксис Reaper",
        "Послідовність токенів не утворює оператора чи виразу, дозволеного парсером.",
        "Можливо, пропущено роздільник, неправильно записано оголошення або використано непідтримувану конструкцію.",
        "Перевірте вказаний токен і вираз перед ним. Додайте потрібний роздільник або перенесення рядка чи скористайтеся синтаксисом поточної граматики.",
    ),
    "RPR-E0014": (
        "Неочікуваний закривальний роздільник",
        "Закривальна дужка не має відповідної відкривальної дужки в цій позиції.",
        "Зайва закривальна дужка або раніше відкриту дужку закрито в неправильному порядку.",
        "Зіставте закривальну дужку з останньою сумісною відкривальною; приберіть зайву або виправте вкладеність.",
    ),
    "RPR-E0100": (
        "Операцію виконання відхилено",
        "Інтерпретатор відхилив операцію під час обчислення програми.",
        "Неприпустимі типи операндів, ділення на нуль, відсутнє значення або порушений контракт виконання.",
        "Перевірте операцію та її вхідні значення. Явно обробляйте відсутні або неприпустимі дані перед повторною спробою.",
    ),
    "RPR-E0101": (
        "Перевищено бюджет виконання",
        "Програма перевищила встановлений ліміт інструкцій або ресурсів.",
        "Надто великий обсяг даних, нескінченний цикл або замалий ліміт для заданого входу.",
        "Зменште обсяг вхідних даних або спростіть цикл. Збільшуйте конкретний ліміт лише після оцінки витрат ресурсів.",
    ),
    "RPR-E0110": (
        "Не вдалося виконати операцію MAZA",
        "Не вдалося безпечно під'єднати, знайти, оновити або від'єднати основу MAZA.",
        "Локальне джерело відсутнє, некоректне, перевищує межі, конфліктує з псевдонімом або не оновлюється.",
        "Перевірте шлях до джерела .rpr та контракт експорту. Після невдалого оновлення зберігається останній справний простір імен; перевірте maza_status() і виправте джерело.",
    ),
    "RPR-EFF0001": (
        "Невідомий ефект",
        "Функція оголошує ефект, якого немає в поточному словнику Reaper.",
        "Назву написано з помилкою або вона належить до пізнішої, ще не підтриманої версії словника.",
        "Використовуйте один з ефектів v1: console, filesystem, network, clock, native, process, device, unsafe, allocate або synchronize.",
    ),
    "RPR-EFF0002": (
        "Неповний контракт ефектів",
        "Тіло функції або виклик іншої функції потребує ефекту, відсутнього в оголошеному контракті.",
        "Функція викликає ефектний builtin або іншу функцію з ширшим контрактом.",
        "Додайте відсутній ефект до effects(...) зовнішньої функції. Це оголошує вимогу; runtime host окремо має надати відповідну capability.",
    ),
    "RPR-EFF0003": (
        "Викликана функція не має контракту ефектів",
        "Функція з явним контрактом ефектів викликає функцію без оголошення effects(...).",
        "Без контракту callee викликач не може перевірити потрібні взаємодії з host-середовищем.",
        "Додайте effects(...) до callee. Швидке виправлення може підставити виведений список; перевірте його як частину публічного контракту функції.",
    ),
    "RPR-W0001": (
        "Незавершена дужка",
        "У документі є відкривальна дужка без відповідної закривальної.",
        "Користувач іще вводить код або закривальну дужку пропущено.",
        "Додайте відповідну закривальну дужку. Під час редагування неповного документа це попередження не блокує роботу.",
    ),
}
_LOCATION = re.compile(r"^(?P<file>.+?):(?P<line>[0-9]+):(?P<column>[0-9]+):\s*(?P<message>.*)$")

@dataclass(frozen=True, slots=True)
class StructuredDiagnostic:
    code: str
    severity: str
    message: str
    file: str | None
    range: dict[str, dict[str, int]]
    help: str
    stage: str = "compiler"
    syntax_mode: str | None = None
    span: dict[str, object] | None = None
    details: dict[str, object] | None = None

    def to_dict(self) -> dict[str, object]:
        return asdict(self)


def _localized_definition(code: str, locale: str) -> dict[str, str] | None:
    definition = _DEFINITIONS.get(code)
    if definition is None:
        return None
    result = dict(definition)
    if locale == "uk":
        text = _UKRAINIAN_TEXT.get(code)
        if text is not None:
            result.update(zip(("title", "summary", "causes", "help"), text))
    return result


def explain_diagnostic(code: str, locale: str = "en") -> dict[str, str] | None:
    normalized = code.strip().upper() if isinstance(code, str) else ""
    return _localized_definition(normalized, locale)


def diagnostic_definitions(locale: str = "en") -> tuple[dict[str, str], ...]:
    return tuple(
        item for code in _DEFINITIONS
        if (item := _localized_definition(code, locale)) is not None
    )


def diagnose_exception(
    error: ReaperError,
    fallback_file: str | None = None,
    locale: str | None = None,
) -> StructuredDiagnostic:
    selected_locale = locale or getattr(error, "locale", None)
    if selected_locale is None and isinstance(fallback_file, str):
        if fallback_file.lower().endswith((".ka", ".most-uk")):
            selected_locale = "uk"
    definition_locale = selected_locale or "en"
    if isinstance(error, LexError):
        code = "RPR-E0001"
    elif isinstance(error, ParseError):
        code = "RPR-E0013"
    elif isinstance(error, ExecutionLimitError):
        code = "RPR-E0101"
    elif isinstance(error, MazaError):
        code = "RPR-E0110"
    elif isinstance(error, ReaperRuntimeError):
        candidate = getattr(error, "code", None)
        kind_code = FAILURE_KINDS.get(getattr(error, "kind", None), {}).get("code")
        code = (
            candidate if candidate in _DEFINITIONS else
            kind_code if kind_code in _DEFINITIONS else
            "RPR-E0100"
        )
    else:
        code = "RPR-E0000"

    raw = str(error)
    match = _LOCATION.match(raw)
    if match:
        filename = match.group("file")
        line = max(0, int(match.group("line")) - 1)
        column = max(0, int(match.group("column")) - 1)
        message = match.group("message")
    else:
        filename = fallback_file
        line = column = 0
        message = raw

    source_span = getattr(error, "span", None)
    if source_span is not None:
        filename = source_span.file
        line = max(0, source_span.line - 1)
        column = max(0, source_span.col - 1)
        end_column = max(column, column + source_span.end - source_span.start)
    else:
        end_column = column + 1

    definition = _localized_definition(code, definition_locale) or _DEFINITIONS.get(code, _DEFINITIONS["RPR-E0100"])
    return StructuredDiagnostic(
        code=code,
        severity=getattr(error, "severity", definition["severity"]),
        message=message,
        file=filename,
        range={"start":{"line":line,"character":column},
               "end":{"line":line,"character":end_column}},
        help=definition["help"],
        stage=getattr(error, "stage", None) or (
            "lexer" if isinstance(error, LexError) else
            "parser" if isinstance(error, ParseError) else
            "runtime" if isinstance(error, ReaperRuntimeError) else "compiler"
        ),
        syntax_mode=getattr(error, "syntax_mode", None),
        span=source_span,
        details=getattr(error, "details", None) or {},
    )
