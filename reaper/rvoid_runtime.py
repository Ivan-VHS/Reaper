"""RVoid Code v1: local trainable token model and verified artifact runtime.

This is a compact, deterministic, offline statistical language model for source
completion. It is not the RVoid Transformer described by the architecture
contract; the decoder-only Transformer loader/training runtime remains a separate
milestone. No network access, provider, third-party dependency or model download
is used here.
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass
import hashlib
import json
import math
import os
from pathlib import Path
import random
import re
import stat
import tempfile
from typing import Iterable, Iterator, Sequence


MODEL_SCHEMA = "rvoid.code-ngram.v1"
TOKENIZER_SCHEMA = "rvoid.lexical-tokenizer.v1"
MAX_DOCUMENTS = 20_000
MAX_FILE_BYTES = 1_000_000
MAX_CORPUS_BYTES = 64 * 1024 * 1024
MAX_TOKENS = 4_000_000
MAX_VOCABULARY = 100_000
MAX_CONTEXTS = 1_000_000
MAX_MODEL_BYTES = 96 * 1024 * 1024
MAX_PROMPT_CHARS = 64_000
MAX_PROMPT_TOKENS = 8_192
MAX_GENERATED_TOKENS = 1_024
MAX_SOURCE_EXTENSIONS = frozenset({
    ".rpr", ".most", ".py", ".c", ".h", ".cc", ".cpp", ".hpp",
    ".cs", ".js", ".mjs", ".ts", ".tsx", ".json", ".md", ".txt",
})
EXCLUDED_DIRECTORIES = frozenset({
    ".git", ".hg", ".svn", ".venv", "venv", "env", "__pycache__",
    "node_modules", "dist", "build", "target", ".idea", ".vscode",
    ".pytest_cache", ".mypy_cache", "coverage", "vendor", "third_party",
})
SECRET_PATTERN = re.compile(
    r"(?i)(?:api[_-]?key|secret|password|access[_-]?token|private[_-]?key)"
    r"\s*(?::=|=|:)\s*['\"][^'\"]{8,}['\"]"
)
TOKEN_PATTERN = re.compile(
    r"\r\n|\n|[^\S\n]+|[A-Za-z_][A-Za-z0-9_]*|[^\W\d]\w*|"
    r"\d+(?:\.\d+)?|==|!=|<=|>=|::|->|=>|\+\+|--|\+=|-=|\*=|/=|"
    r"\*\*|//|&&|\|\||\.\.\.|.",
    re.UNICODE,
)
EOS = "<RVOID_EOS>"
BOS = "<RVOID_BOS>"


class RVoidError(ValueError):
    """A model, tokenizer, corpus or artifact contract violation."""


@dataclass(frozen=True)
class TrainingReport:
    documents: int
    source_bytes: int
    tokens: int
    vocabulary: int
    contexts: int
    skipped_files: int
    model_sha256: str


@dataclass(frozen=True)
class GenerationResult:
    text: str
    token_count: int
    stopped_on_eos: bool
    context_found: bool
    model_id: str


class RVoidTokenizer:
    """Versioned lossless lexical tokenizer for source-oriented text."""

    schema = TOKENIZER_SCHEMA

    @staticmethod
    def encode(text: str, *, max_tokens: int = MAX_TOKENS) -> list[str]:
        if not isinstance(text, str):
            raise TypeError("tokenizer input must be text")
        tokens: list[str] = []
        for match in TOKEN_PATTERN.finditer(text):
            tokens.append(match.group(0))
            if len(tokens) > max_tokens:
                raise RVoidError(f"token count exceeds the {max_tokens} token limit")
        return tokens

    @staticmethod
    def decode(tokens: Sequence[str]) -> str:
        if any(not isinstance(token, str) for token in tokens):
            raise TypeError("token sequence must contain text tokens only")
        return "".join(tokens)


def _canonical_json(value: object) -> bytes:
    return json.dumps(
        value,
        ensure_ascii=False,
        sort_keys=True,
        separators=(",", ":"),
    ).encode("utf-8")


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _model_digest(payload: dict) -> str:
    unsigned = dict(payload)
    unsigned.pop("artifact_sha256", None)
    return _sha256(_canonical_json(unsigned))


def default_model_path() -> Path:
    """Return a per-user local RVoid model path without creating directories."""
    if os.name == "nt":
        root = Path(os.environ.get(
            "LOCALAPPDATA",
            Path.home() / "AppData" / "Local",
        ))
    else:
        root = Path(os.environ.get(
            "XDG_DATA_HOME",
            Path.home() / ".local" / "share",
        ))
    return root / "Reaper" / "RVoid" / "rvoid-code-v1.json"


def _seed_corpus() -> tuple[str, ...]:
    """Tiny built-in warm start; project training replaces/extends it locally."""
    return (
        "craft greet(name) {\n    yield name\n}\n",
        "craft double(value) {\n    yield value * 2\n}\n",
        "craft square(value) {\n    yield value * value\n}\n",
        "craft identity(value) {\n    yield value\n}\n",
        "craft add(left, right) {\n    yield left + right\n}\n",
        "craft safe_divide(left, right) {\n    when right == 0 {\n        yield nothing\n    }\n    yield left / right\n}\n",
        "craft factorial(value) {\n    when value < 0 {\n        yield nothing\n    }\n    vary result := 1\n    vary index := 2\n    loop while index <= value {\n        change result := result * index\n        change index := index + 1\n    }\n    yield result\n}\n",
        "craft fibonacci(count) {\n    vary values := []\n    vary left := 0\n    vary right := 1\n    vary index := 0\n    loop while index < count {\n        change values := push(values, left)\n        make next_value := left + right\n        change left := right\n        change right := next_value\n        change index := index + 1\n    }\n    yield values\n}\n",
        "craft sum_values(values) {\n    yield sum(values)\n}\n",
        "craft clamp(value, minimum, maximum) {\n    when value < minimum { yield minimum }\n    when value > maximum { yield maximum }\n    yield value\n}\n",
        "make values := [1, 2, 3, 4]\nemit values :: map(double)\n",
        "make total := 0\nloop while total < 10 {\n    change total := total + 1\n}\nemit total\n",
        "craft is_valid(value) {\n    yield kind(value) == \"number\"\n}\n",
        "craft normalize_name(value) {\n    yield lower(trim(text(value)))\n}\n",
        "craft find_item(items, target) {\n    each item in items {\n        when item == target {\n            yield true\n        }\n    }\n    yield false\n}\n",
        "craft collect_positive(values) {\n    yield keep(values, craft(value) { yield value > 0 })\n}\n",
        "make input := [1, 2, 3]\nmake doubled := input :: map(double)\nemit doubled\n",
        "attempt {\n    make result := safe_divide(10, 2)\n    emit result\n} recover failure {\n    emit failure\n} finally {\n    emit \"done\"\n}\n",
    )


_INTENT_TRAINING = (
    ("создай функцию напиши функцию сгенерируй код реализуй модуль add function generate code", "generate"),
    ("продолжи код дополни исходник продолжение функции автодополнение complete code continue source", "continue"),
    ("проверь ошибки найди ошибку диагностика тесты сломанный код debug diagnose error", "diagnose"),
    ("объясни код что делает анализ исходника explain analyse source", "explain"),
    ("отформатируй форматирование выровняй отступы format source", "format"),
    ("покажи функции список символов объявления symbols functions", "symbols"),
    ("что умеешь возможности capabilities help команды", "capabilities"),
    ("создай класс напиши функцию generate implementation", "generate"),
    ("почему падает ошибка компиляции type error syntax", "diagnose"),
    ("объясни алгоритм структуру документа explain code structure", "explain"),
    ("исправь диагностику устрани синтаксическую ошибку fix error", "diagnose"),
    ("продолжи после открытой скобки допиши блок complete function", "continue"),
    ("сгенерируй factorial fibonacci greeting function", "generate"),
    ("перечисли объявления функции переменные symbols index", "symbols"),
    ("сделай красивое форматирование кода reindent format", "format"),
    ("покажи доступные функции что можешь делать help", "capabilities"),
    ("покажи список функций покажи функции список функций покажи символы", "symbols"),
)


class RVoidIntentClassifier:
    """Small multinomial Naive Bayes intent model trained from internal examples."""

    STOP_WORDS = frozenset({
        "и", "в", "на", "для", "по", "это", "как", "что", "мне", "мой",
        "the", "a", "an", "to", "of", "in", "please", "me", "my",
    })

    def __init__(self) -> None:
        self.class_counts: Counter[str] = Counter()
        self.token_counts: dict[str, Counter[str]] = defaultdict(Counter)
        self.token_totals: Counter[str] = Counter()
        self.vocabulary: set[str] = set()
        self.train(_INTENT_TRAINING)

    @classmethod
    def _terms(cls, text: str) -> list[str]:
        terms = re.findall(r"[^\W\d_]+|[A-Za-z_][A-Za-z0-9_]*", text.casefold(), re.UNICODE)
        return [term for term in terms if term not in cls.STOP_WORDS and len(term) > 1]

    def train(self, examples: Iterable[tuple[str, str]]) -> int:
        added = 0
        for phrase, label in examples:
            if not isinstance(phrase, str) or not isinstance(label, str) or not label:
                raise RVoidError("intent training rows must be (text, label) pairs")
            terms = self._terms(phrase)
            if not terms:
                continue
            self.class_counts[label] += 1
            for term in terms:
                self.token_counts[label][term] += 1
                self.token_totals[label] += 1
                self.vocabulary.add(term)
            added += 1
        if not self.class_counts:
            raise RVoidError("intent classifier requires at least one training example")
        return added

    def predict(self, text: str) -> tuple[str, float]:
        terms = self._terms(text)
        if not self.class_counts:
            return "unknown", 0.0
        labels = sorted(self.class_counts)
        total_rows = sum(self.class_counts.values())
        vocabulary_size = max(1, len(self.vocabulary))
        scores: dict[str, float] = {}
        for label in labels:
            score = math.log((self.class_counts[label] + 1) / (total_rows + len(labels)))
            denominator = self.token_totals[label] + vocabulary_size
            for term in terms:
                count = self.token_counts[label].get(term, 0)
                score += math.log((count + 1) / denominator)
            scores[label] = score
        maximum = max(scores.values())
        weights = {label: math.exp(value - maximum) for label, value in scores.items()}
        denominator = sum(weights.values()) or 1.0
        best = min(labels, key=lambda label: (-scores[label], label))
        return best, weights[best] / denominator


class RVoidCodeRuntime:
    """Bounded local token-language model with training, persistence and sampling.

    The current v1 decoder is an 8-token-context backoff model. It learns actual
    next-token distributions from local code rather than calling external AI.
    It is useful for lexical/code continuation and local adaptation, but is not
    claimed to have Transformer-level reasoning or arbitrary specification-to-code
    ability.
    """

    def __init__(self, *, model_id: str = "rvoid.code.small.v1", order: int = 8):
        if not isinstance(model_id, str) or not model_id.strip() or len(model_id) > 128:
            raise RVoidError("model_id must be non-empty text up to 128 characters")
        if isinstance(order, bool) or not isinstance(order, int) or not 1 <= order <= 8:
            raise RVoidError("the v1 context order must be from 1 to 8")
        self.model_id = model_id.strip()
        self.order = order
        self.tokenizer = RVoidTokenizer()
        self._counts: dict[tuple[str, ...], Counter[str]] = {}
        self.vocabulary: set[str] = set()
        self.document_count = 0
        self.source_bytes = 0
        self.token_count = 0
        self.training_sources: list[str] = []
        self.document_digests: set[str] = set()
        self._trained = False
        self.intent_model = RVoidIntentClassifier()

    def classify_intent(self, prompt: str) -> tuple[str, float]:
        """Classify a user request with RVoid's local trained intent model."""
        return self.intent_model.predict(prompt)

    @classmethod
    def bootstrap(cls) -> "RVoidCodeRuntime":
        """Create the bundled local warm-start model from Reaper-owned examples."""
        runtime = cls()
        runtime.train(_seed_corpus(), source_label="reaper-builtin-seed")
        return runtime

    @property
    def trained(self) -> bool:
        return self._trained and bool(self._counts)

    @property
    def context_count(self) -> int:
        return len(self._counts)

    def info(self) -> dict[str, object]:
        return {
            "schema": MODEL_SCHEMA,
            "model_id": self.model_id,
            "tokenizer": TOKENIZER_SCHEMA,
            "context_order": self.order,
            "documents": self.document_count,
            "source_bytes": self.source_bytes,
            "tokens": self.token_count,
            "vocabulary": len(self.vocabulary),
            "contexts": len(self._counts),
            "trained": self.trained,
            "runtime": "local-python-reference",
            "network": False,
            "transformer": False,
        }

    def train(
        self,
        documents: Iterable[str | tuple[str, str]],
        *,
        source_label: str = "local-memory",
        append: bool = False,
    ) -> TrainingReport:
        """Train on caller-supplied local text, enforcing memory and data limits."""
        if not append:
            self._counts.clear()
            self.vocabulary.clear()
            self.document_count = 0
            self.source_bytes = 0
            self.token_count = 0
            self.training_sources.clear()
            self.document_digests.clear()

        docs = 0

        for document in documents:
            if docs >= MAX_DOCUMENTS:
                raise RVoidError(f"corpus exceeds {MAX_DOCUMENTS} documents")
            if isinstance(document, tuple):
                label, source = document
            else:
                label, source = source_label, document
            if not isinstance(label, str) or not isinstance(source, str):
                raise TypeError("training documents must be text or (label, text) pairs")
            encoded = source.encode("utf-8")
            if len(encoded) > MAX_FILE_BYTES:
                continue
            document_digest = _sha256(encoded)
            if document_digest in self.document_digests:
                continue
            if self.source_bytes + len(encoded) > MAX_CORPUS_BYTES:
                raise RVoidError(f"training corpus exceeds {MAX_CORPUS_BYTES} bytes")
            tokens = self.tokenizer.encode(source)
            if not tokens:
                continue
            if self.token_count + len(tokens) + 1 > MAX_TOKENS:
                raise RVoidError(f"training corpus exceeds {MAX_TOKENS} tokens")
            if self.document_count + 1 > MAX_DOCUMENTS:
                raise RVoidError(f"cumulative model exceeds {MAX_DOCUMENTS} training documents")

            sequence = [BOS, *tokens, EOS]
            for index in range(1, len(sequence)):
                next_token = sequence[index]
                self.vocabulary.add(next_token)
                if len(self.vocabulary) > MAX_VOCABULARY:
                    raise RVoidError(f"vocabulary exceeds {MAX_VOCABULARY} unique tokens")
                available = min(self.order, index)
                for width in range(available + 1):
                    context = tuple(sequence[index - width:index]) if width else ()
                    counter = self._counts.get(context)
                    if counter is None:
                        if len(self._counts) >= MAX_CONTEXTS:
                            raise RVoidError(f"model exceeds {MAX_CONTEXTS} context states")
                        counter = Counter()
                        self._counts[context] = counter
                    counter[next_token] += 1

            docs += 1
            self.document_count += 1
            self.source_bytes += len(encoded)
            self.token_count += len(tokens)
            self.document_digests.add(document_digest)
            if len(self.training_sources) < 256 and label not in self.training_sources:
                self.training_sources.append(label)

        if not self._counts:
            raise RVoidError("training did not produce any token transitions")
        self._trained = True
        return TrainingReport(
            documents=docs,
            source_bytes=self.source_bytes,
            tokens=self.token_count,
            vocabulary=len(self.vocabulary),
            contexts=len(self._counts),
            skipped_files=0,
            model_sha256=self.digest(),
        )

    def train_directory(
        self,
        root: str | Path,
        *,
        append: bool = True,
        progress=None,
    ) -> TrainingReport:
        """Train only from explicitly selected local source files, excluding secrets."""
        base = Path(root).expanduser()
        if base.is_symlink() or not base.is_dir():
            raise RVoidError("training root must be an existing non-symlink directory")
        resolved_root = base.resolve()
        documents: list[tuple[str, str]] = []
        total_bytes = 0
        skipped = 0
        visited = 0

        for directory, dirnames, filenames in os.walk(resolved_root, followlinks=False):
            current = Path(directory)
            dirnames[:] = sorted(
                name for name in dirnames
                if name.casefold() not in EXCLUDED_DIRECTORIES
                and not (current / name).is_symlink()
            )
            for name in sorted(filenames):
                path = current / name
                try:
                    relative = path.relative_to(resolved_root)
                except ValueError:
                    skipped += 1
                    continue
                if path.is_symlink() or not path.is_file() or path.suffix.casefold() not in MAX_SOURCE_EXTENSIONS:
                    continue
                visited += 1
                if visited > MAX_DOCUMENTS:
                    raise RVoidError(f"project contains more than {MAX_DOCUMENTS} candidate source files")
                try:
                    flags = os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0)
                    descriptor = os.open(path, flags)
                    with os.fdopen(descriptor, "rb") as handle:
                        details = os.fstat(handle.fileno())
                        if not stat.S_ISREG(details.st_mode):
                            skipped += 1
                            continue
                        if details.st_size <= 0 or details.st_size > MAX_FILE_BYTES:
                            skipped += 1
                            continue
                        if total_bytes + details.st_size > MAX_CORPUS_BYTES:
                            skipped += 1
                            continue
                        raw = handle.read(MAX_FILE_BYTES + 1)
                    if not raw or len(raw) != details.st_size or len(raw) > MAX_FILE_BYTES:
                        skipped += 1
                        continue
                    source = raw.decode("utf-8")
                except (OSError, UnicodeError):
                    skipped += 1
                    continue
                if SECRET_PATTERN.search(source):
                    skipped += 1
                    continue
                documents.append((relative.as_posix(), source))
                total_bytes += len(raw)
                if progress is not None and len(documents) % 100 == 0:
                    progress(len(documents), total_bytes)

        if not documents:
            raise RVoidError("no eligible, non-secret UTF-8 source files were found")
        report = self.train(documents, source_label=str(resolved_root), append=append)
        return TrainingReport(
            documents=report.documents,
            source_bytes=report.source_bytes,
            tokens=report.tokens,
            vocabulary=report.vocabulary,
            contexts=report.contexts,
            skipped_files=skipped,
            model_sha256=report.model_sha256,
        )

    def _next_distribution(self, context: Sequence[str]) -> tuple[Counter[str] | None, bool]:
        recent = tuple(context[-self.order:])
        for width in range(min(self.order, len(recent)), -1, -1):
            key = recent[-width:] if width else ()
            distribution = self._counts.get(key)
            if distribution:
                return distribution, width > 0
        return None, False

    def generate(
        self,
        prompt: str,
        *,
        max_tokens: int = 128,
        temperature: float = 0.0,
        top_k: int = 24,
        seed: int = 0,
    ) -> GenerationResult:
        """Generate a bounded local continuation for an explicit source prefix."""
        if not self.trained:
            raise RVoidError("RVoid model is not trained")
        if not isinstance(prompt, str) or len(prompt) > MAX_PROMPT_CHARS:
            raise RVoidError(f"prompt must be text up to {MAX_PROMPT_CHARS} characters")
        if isinstance(max_tokens, bool) or not isinstance(max_tokens, int) or not 1 <= max_tokens <= MAX_GENERATED_TOKENS:
            raise RVoidError(f"max_tokens must be in 1..{MAX_GENERATED_TOKENS}")
        if isinstance(temperature, bool) or not isinstance(temperature, (int, float)) or not 0 <= temperature <= 1.5:
            raise RVoidError("temperature must be in 0..1.5")
        if isinstance(top_k, bool) or not isinstance(top_k, int) or not 1 <= top_k <= 256:
            raise RVoidError("top_k must be in 1..256")

        context = self.tokenizer.encode(prompt, max_tokens=MAX_PROMPT_TOKENS)
        original_count = len(context)
        if not context or context[0] != BOS:
            context = [BOS, *context]
        if len(context) + max_tokens > MAX_PROMPT_TOKENS:
            raise RVoidError("prompt plus generation budget exceeds the 8192-token context window")
        generated: list[str] = []
        rng = random.Random(seed)
        context_found = False
        stopped = False

        for _ in range(max_tokens):
            distribution, matched = self._next_distribution(context)
            if distribution is None:
                break
            context_found = context_found or matched
            candidates = [(token, count) for token, count in distribution.items() if token != BOS]
            if not candidates:
                break
            candidates.sort(key=lambda item: (-item[1], item[0]))
            candidates = candidates[:top_k]
            if temperature == 0:
                token = candidates[0][0]
            else:
                weights = [max(1e-12, count ** (1.0 / max(float(temperature), 0.05))) for _, count in candidates]
                token = rng.choices([item[0] for item in candidates], weights=weights, k=1)[0]
            if token == EOS:
                stopped = True
                break
            generated.append(token)
            context.append(token)
            if len(context) > self.order:
                context = context[-self.order:]

        return GenerationResult(
            text=self.tokenizer.decode(generated),
            token_count=len(generated),
            stopped_on_eos=stopped,
            context_found=context_found and original_count > 0,
            model_id=self.model_id,
        )

    def complete(self, source_prefix: str, **kwargs) -> GenerationResult:
        """Alias emphasizing source completion rather than instruction following."""
        return self.generate(source_prefix, **kwargs)

    def to_payload(self) -> dict:
        if not self.trained:
            raise RVoidError("cannot save an untrained RVoid model")
        contexts = []
        for context, distribution in sorted(self._counts.items(), key=lambda item: (len(item[0]), item[0])):
            contexts.append({
                "context": list(context),
                "next": [[token, count] for token, count in sorted(distribution.items())],
            })
        payload = {
            "schema": MODEL_SCHEMA,
            "model_id": self.model_id,
            "tokenizer": TOKENIZER_SCHEMA,
            "context_order": self.order,
            "training": {
                "documents": self.document_count,
                "source_bytes": self.source_bytes,
                "tokens": self.token_count,
                "sources": list(self.training_sources),
                "document_sha256": sorted(self.document_digests),
            },
            "vocabulary": sorted(self.vocabulary),
            "contexts": contexts,
            "intent_classifier": {
                "classes": dict(sorted(self.intent_model.class_counts.items())),
                "token_counts": {
                    label: dict(sorted(counts.items()))
                    for label, counts in sorted(self.intent_model.token_counts.items())
                },
                "token_totals": dict(sorted(self.intent_model.token_totals.items())),
                "vocabulary": sorted(self.intent_model.vocabulary),
            },
        }
        payload["artifact_sha256"] = _model_digest(payload)
        return payload

    def digest(self) -> str:
        return str(self.to_payload()["artifact_sha256"])

    def save(self, path: str | Path | None = None) -> Path:
        """Write a content-addressed local artifact atomically."""
        target = Path(path) if path is not None else default_model_path()
        if target.is_symlink():
            raise RVoidError("refusing to overwrite a symbolic-link model artifact")
        payload = self.to_payload()
        encoded = json.dumps(payload, ensure_ascii=False, sort_keys=True, indent=2) + "\n"
        raw = encoded.encode("utf-8")
        if len(raw) > MAX_MODEL_BYTES:
            raise RVoidError(f"model artifact exceeds {MAX_MODEL_BYTES} bytes")
        target.parent.mkdir(parents=True, exist_ok=True)
        descriptor, temporary_name = tempfile.mkstemp(
            prefix=target.name + ".",
            suffix=".tmp",
            dir=str(target.parent),
        )
        temporary = Path(temporary_name)
        try:
            with os.fdopen(descriptor, "wb") as handle:
                handle.write(raw)
                handle.flush()
                os.fsync(handle.fileno())
            try:
                os.chmod(temporary, 0o600)
            except OSError:
                pass
            temporary.replace(target)
            try:
                os.chmod(target, 0o600)
            except OSError:
                pass
        except Exception:
            try:
                temporary.unlink(missing_ok=True)
            except OSError:
                pass
            raise
        return target

    @classmethod
    def load(cls, path: str | Path) -> "RVoidCodeRuntime":
        """Load a local model only after bounds, schema and SHA-256 verification."""
        target = Path(path).expanduser()
        if target.is_symlink() or not target.is_file():
            raise RVoidError("model artifact must be an existing regular non-symlink file")
        try:
            flags = os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0)
            descriptor = os.open(target, flags)
            with os.fdopen(descriptor, "rb") as handle:
                raw = handle.read(MAX_MODEL_BYTES + 1)
            if len(raw) <= 0 or len(raw) > MAX_MODEL_BYTES:
                raise RVoidError(f"model artifact size must be in 1..{MAX_MODEL_BYTES} bytes")
            payload = json.loads(raw.decode("utf-8"))
        except RVoidError:
            raise
        except (OSError, UnicodeError, json.JSONDecodeError, RecursionError) as error:
            raise RVoidError(f"invalid RVoid artifact: {error}") from error
        if not isinstance(payload, dict) or payload.get("schema") != MODEL_SCHEMA:
            raise RVoidError("unsupported RVoid model artifact schema")
        if payload.get("tokenizer") != TOKENIZER_SCHEMA:
            raise RVoidError("RVoid tokenizer identity does not match this runtime")
        if payload.get("artifact_sha256") != _model_digest(payload):
            raise RVoidError("RVoid model artifact SHA-256 verification failed")

        model_id = payload.get("model_id")
        order = payload.get("context_order")
        vocabulary = payload.get("vocabulary")
        contexts = payload.get("contexts")
        training = payload.get("training")
        if (
            not isinstance(model_id, str)
            or not model_id.strip()
            or len(model_id) > 128
            or isinstance(order, bool)
            or not isinstance(order, int)
            or not 1 <= order <= 8
        ):
            raise RVoidError("RVoid model identity or context order is invalid")
        if not isinstance(vocabulary, list) or len(vocabulary) > MAX_VOCABULARY:
            raise RVoidError("RVoid vocabulary is invalid or exceeds its limit")
        if any(not isinstance(token, str) or len(token) > 4096 for token in vocabulary):
            raise RVoidError("RVoid vocabulary contains an invalid token")
        if not isinstance(contexts, list) or len(contexts) > MAX_CONTEXTS:
            raise RVoidError("RVoid context table is invalid or exceeds its limit")
        if (
            not isinstance(training, dict)
            or not isinstance(training.get("sources"), list)
            or not isinstance(training.get("document_sha256"), list)
        ):
            raise RVoidError("RVoid training metadata is invalid")
        digests = training["document_sha256"]
        if (
            len(digests) > MAX_DOCUMENTS
            or any(
                not isinstance(value, str)
                or len(value) != 64
                or any(character not in "0123456789abcdef" for character in value)
                for value in digests
            )
            or len(set(digests)) != len(digests)
        ):
            raise RVoidError("RVoid training document digests are invalid")

        model = cls(model_id=model_id, order=order)
        vocab_set = set(vocabulary)
        if len(vocab_set) != len(vocabulary):
            raise RVoidError("RVoid vocabulary contains duplicate tokens")
        for entry in contexts:
            if not isinstance(entry, dict):
                raise RVoidError("RVoid context entry is invalid")
            key = entry.get("context")
            rows = entry.get("next")
            if (
                not isinstance(key, list)
                or len(key) > order
                or any(not isinstance(x, str) or len(x) > 4096 for x in key)
                or any(x not in vocab_set and x != BOS for x in key)
            ):
                raise RVoidError("RVoid context key is invalid")
            if not isinstance(rows, list) or not rows or len(rows) > len(vocab_set):
                raise RVoidError("RVoid next-token table is invalid")
            counter: Counter[str] = Counter()
            for row in rows:
                if not isinstance(row, list) or len(row) != 2:
                    raise RVoidError("RVoid next-token row is invalid")
                token, count = row
                if not isinstance(token, str) or token not in vocab_set:
                    raise RVoidError("RVoid next-token token is absent from vocabulary")
                if isinstance(count, bool) or not isinstance(count, int) or count < 1 or count > MAX_TOKENS:
                    raise RVoidError("RVoid transition count is invalid")
                if token in counter:
                    raise RVoidError("RVoid next-token table contains duplicates")
                counter[token] = count
            context_key = tuple(key)
            if context_key in model._counts:
                raise RVoidError("RVoid context table contains duplicate keys")
            model._counts[context_key] = counter

        try:
            model.document_count = int(training["documents"])
            model.source_bytes = int(training["source_bytes"])
            model.token_count = int(training["tokens"])
            model.training_sources = [
                str(value)[:512] for value in training.get("sources", [])[:256]
            ]
        except (TypeError, ValueError, KeyError):
            raise RVoidError("RVoid training statistics are invalid")
        if not (0 <= model.document_count <= MAX_DOCUMENTS
                and 0 <= model.source_bytes <= MAX_CORPUS_BYTES
                and 0 <= model.token_count <= MAX_TOKENS):
            raise RVoidError("RVoid training statistics exceed their bounds")
        if model.document_count != len(digests):
            raise RVoidError("RVoid document count does not match training provenance")
        model.document_digests = set(digests)
        intent = payload.get("intent_classifier")
        if not isinstance(intent, dict):
            raise RVoidError("RVoid intent classifier data is missing")
        class_counts = intent.get("classes")
        token_counts = intent.get("token_counts")
        token_totals = intent.get("token_totals")
        intent_vocabulary = intent.get("vocabulary")
        if not isinstance(class_counts, dict) or not isinstance(token_counts, dict) or not isinstance(token_totals, dict):
            raise RVoidError("RVoid intent classifier tables are invalid")
        if (
            not isinstance(intent_vocabulary, list)
            or len(intent_vocabulary) > 100_000
            or any(not isinstance(token, str) or len(token) > 4096 for token in intent_vocabulary)
            or len(set(intent_vocabulary)) != len(intent_vocabulary)
        ):
            raise RVoidError("RVoid intent vocabulary is invalid")
        if len(class_counts) > 128:
            raise RVoidError("RVoid intent label count exceeds its limit")
        intent_model = RVoidIntentClassifier()
        intent_model.class_counts.clear()
        intent_model.token_counts.clear()
        intent_model.token_totals.clear()
        intent_model.vocabulary = set(intent_vocabulary)
        for label, count in class_counts.items():
            if not isinstance(label, str) or isinstance(count, bool) or not isinstance(count, int) or not 1 <= count <= MAX_DOCUMENTS:
                raise RVoidError("RVoid intent class count is invalid")
            intent_model.class_counts[label] = count
        for label, rows in token_counts.items():
            if label not in intent_model.class_counts or not isinstance(rows, dict):
                raise RVoidError("RVoid intent token table is invalid")
            for token, count in rows.items():
                if token not in intent_model.vocabulary or isinstance(count, bool) or not isinstance(count, int) or not 1 <= count <= MAX_TOKENS:
                    raise RVoidError("RVoid intent token count is invalid")
                intent_model.token_counts[label][token] = count
        for label, count in token_totals.items():
            if label not in intent_model.class_counts or isinstance(count, bool) or not isinstance(count, int) or count < 0:
                raise RVoidError("RVoid intent token total is invalid")
            intent_model.token_totals[label] = count
        if set(intent_model.class_counts) != set(intent_model.token_totals):
            raise RVoidError("RVoid intent label totals do not match")
        if any(
            sum(intent_model.token_counts[label].values()) != intent_model.token_totals[label]
            for label in intent_model.class_counts
        ):
            raise RVoidError("RVoid intent token totals do not match their frequency tables")
        if any(
            total > MAX_TOKENS
            or len(intent_model.token_counts[label]) > len(intent_model.vocabulary)
            for label, total in intent_model.token_totals.items()
        ):
            raise RVoidError("RVoid intent classifier exceeds its frequency limits")
        model.intent_model = intent_model
        model.vocabulary = vocab_set
        model._trained = bool(model._counts)
        if not model.trained:
            raise RVoidError("RVoid artifact contains no trained context states")
        return model


def train_project(
    root: str | Path,
    *,
    append_seed: bool = True,
    output_path: str | Path | None = None,
) -> tuple[RVoidCodeRuntime, TrainingReport, Path]:
    """Train and persist a user-selected project corpus on this machine only."""
    model = RVoidCodeRuntime.bootstrap() if append_seed else RVoidCodeRuntime()
    report = model.train_directory(root, append=True)
    path = model.save(output_path)
    return model, report, path

def build_argument_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="reaper-rvoid",
        description="Train and run the local RVoid Code model without network access.",
    )
    commands = parser.add_subparsers(dest="command", required=True)

    info = commands.add_parser("info", help="show the installed local model status")
    info.add_argument("--model", type=Path, default=default_model_path())

    train = commands.add_parser("train", help="train from a selected local source tree")
    train.add_argument("--root", type=Path, required=True)
    train.add_argument("--model", type=Path, default=default_model_path())
    train.add_argument("--without-seed", action="store_true")

    complete = commands.add_parser("complete", help="continue a local source file")
    complete.add_argument("--source", type=Path, required=True)
    complete.add_argument("--model", type=Path, default=default_model_path())
    complete.add_argument("--max-tokens", type=int, default=128)
    complete.add_argument("--temperature", type=float, default=0.0)
    complete.add_argument("--seed", type=int, default=0)
    return parser


def main(argv: list[str] | None = None) -> int:
    """CLI for local RVoid training, inspection and source completion."""
    args = build_argument_parser().parse_args(argv)
    try:
        if args.command == "train":
            model, report, path = train_project(
                args.root,
                append_seed=not args.without_seed,
                output_path=args.model,
            )
            print(json.dumps({
                "status": "trained",
                "model": model.info(),
                "training": {
                    "documents": report.documents,
                    "source_bytes": report.source_bytes,
                    "tokens": report.tokens,
                    "vocabulary": report.vocabulary,
                    "contexts": report.contexts,
                    "skipped_files": report.skipped_files,
                    "sha256": report.model_sha256,
                },
                "artifact": str(path),
            }, ensure_ascii=False, indent=2))
            return 0

        artifact_path = args.model.expanduser()
        if artifact_path.is_file():
            model = RVoidCodeRuntime.load(artifact_path)
            artifact_state = "verified_local_artifact"
        elif artifact_path == default_model_path():
            model = RVoidCodeRuntime.bootstrap()
            artifact_state = "bundled_seed_in_memory"
        else:
            raise RVoidError("requested RVoid model artifact does not exist")

        if args.command == "info":
            report = model.info()
            report["artifact_state"] = artifact_state
            report["artifact_path"] = str(artifact_path)
            print(json.dumps(report, ensure_ascii=False, indent=2))
            return 0

        source_path = args.source.expanduser()
        if source_path.is_symlink() or not source_path.is_file():
            raise RVoidError("source must be a regular non-symlink file")
        if source_path.stat().st_size > MAX_FILE_BYTES:
            raise RVoidError("source file exceeds the completion input limit")
        with source_path.open("rb") as handle:
            raw_source = handle.read(MAX_FILE_BYTES + 1)
        if len(raw_source) > MAX_FILE_BYTES:
            raise RVoidError("source file exceeds the completion input limit")
        source = raw_source.decode("utf-8")
        result = model.complete(
            source,
            max_tokens=args.max_tokens,
            temperature=args.temperature,
            seed=args.seed,
        )
        print(result.text, end="")
        return 0 if result.text else 2
    except (OSError, UnicodeError, RVoidError) as error:
        print(f"RVOID:ERROR: {error}")
        return 2
