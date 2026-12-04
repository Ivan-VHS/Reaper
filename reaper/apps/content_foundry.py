"""Offline-first creative content tools for the Reaper application suite.

This module intentionally uses only the Python standard library. It produces
portable assets and deterministic plans; it never starts external programs,
opens network connections, or writes to the host filesystem.
"""
from __future__ import annotations

import base64
import csv
import html
import io
import math
import random
import re
import shutil
import struct
import wave
import zlib
from pathlib import Path, PureWindowsPath
from urllib.parse import quote
from typing import Any

from .common import (
    ApplicationInputError,
    require_array,
    require_integer,
    require_number,
    require_object,
    require_text,
)

MAX_SVG_ELEMENTS = 4096
MAX_TEXT_BYTES = 2 * 1024 * 1024
MAX_PNG_DIMENSION = 512
MAX_AUDIO_SECONDS = 5.0
MAX_AUDIO_RATE = 48_000

# Executables are only located on PATH. No version probing or invocation occurs.
_TOOL_CATALOG = (
    ("fontforge", "typography", ("fontforge", "FontForge"), "font-editor"),
    ("birdfont", "typography", ("birdfont", "BirdFont"), "font-editor"),
    ("bitsnpicas", "typography", ("bitsnpicas", "BitsNPicas"), "bitmap-font-editor"),
    ("inkscape", "vector", ("inkscape", "Inkscape"), "svg-editor"),
    ("libreoffice", "vector,text", ("libreoffice", "soffice"), "office-suite"),
    ("dia", "vector", ("dia",), "diagram-editor"),
    ("drawio", "vector", ("drawio", "draw.io"), "diagram-editor"),
    ("gimp", "raster", ("gimp",), "raster-editor"),
    ("krita", "raster", ("krita",), "painting-editor"),
    ("paintdotnet", "raster", ("paintdotnet", "PaintDotNet.exe"), "raster-editor"),
    ("blender", "raster,video", ("blender",), "3d-and-render"),
    ("magick", "raster", ("magick", "convert"), "image-cli"),
    ("audacity", "audio", ("audacity",), "audio-editor"),
    ("tenacity", "audio", ("tenacity",), "audio-editor"),
    ("lmms", "audio", ("lmms",), "music-workstation"),
    ("surge", "audio", ("surge-xt", "surge"), "synthesizer"),
    ("shotcut", "video", ("shotcut",), "video-editor"),
    ("kdenlive", "video", ("kdenlive",), "video-editor"),
    ("openshot", "video", ("openshot-qt", "openshot"), "video-editor"),
    ("synfig", "video", ("synfig",), "2d-animation"),
    ("obs", "video", ("obs", "obs-studio"), "screen-capture"),
    ("ffmpeg", "video,audio,raster", ("ffmpeg",), "media-cli"),
    ("obsidian", "text", ("obsidian",), "knowledge-base"),
    ("logseq", "text", ("logseq",), "knowledge-base"),
    ("code", "text", ("code", "code-insiders"), "editor"),
    ("ollama", "neural-text,neural-code", ("ollama",), "local-llm-runtime"),
    ("llama-cli", "neural-text,neural-code", ("llama-cli", "main"), "local-llm-runtime"),
    ("llama-server", "neural-text,neural-code", ("llama-server",), "local-llm-runtime"),
    ("comfyui", "neural-image,neural-video,neural-multimodal", ("comfy", "comfyui"), "local-workflow-runtime"),
    ("piper", "neural-audio", ("piper",), "local-speech-synthesis-runtime"),
)

_FONT_DEFAULTS = (
    "Inter", "Noto Sans", "DejaVu Sans", "Liberation Sans", "Rubik",
    "JetBrains Mono", "Noto Sans Mono",
)

_ROUTE_KEYWORDS = {
    "typography": ("font", "typeface", "glyph", "kerning", "шрифт", "глиф", "типограф"),
    "vector": ("svg", "icon", "logo", "diagram", "vector", "икон", "логотип", "схем"),
    "raster": ("image", "photo", "texture", "png", "raster", "изображ", "текстур", "фото"),
    "audio": ("audio", "sound", "music", "wav", "sfx", "звук", "музык", "аудио"),
    "video": ("video", "animation", "movie", "ffmpeg", "capture", "видео", "анимац", "запис"),
    "text": ("text", "document", "markdown", "csv", "copy", "текст", "документ", "таблиц"),
    "neural-text": ("llm", "language model", "text model", "нейросет", "языковая модель", "text generation", "генерация текста нейросетью"),
    "neural-image": ("image model", "diffusion", "stable diffusion", "comfy", "генерация изображ", "text to image", "нейрогенерация изображений"),
    "neural-audio": ("audio model", "text to speech", "speech synthesis", "генерация аудио", "синтез речи", "нейрогенерация звука"),
    "neural-video": ("video model", "text to video", "image to video", "generate a video", "генерация видео", "нейровидео"),
    "neural-code": ("code model", "generate code", "coding assistant", "генерация кода", "нейрокод", "код через ии"),
    "neural-multimodal": ("multimodal", "multi-modal", "cross-modal", "мультимодаль", "межмодальная генерация"),
}


def _tool_inventory() -> list[dict[str, Any]]:
    entries: list[dict[str, Any]] = []
    for tool_id, categories, candidates, role in _TOOL_CATALOG:
        located = shutil.which(candidates[0])
        if located is None:
            for candidate in candidates[1:]:
                located = shutil.which(candidate)
                if located is not None:
                    break
        resolved = None
        if located:
            try:
                path = Path(located).resolve(strict=False)
                if path.is_file():
                    resolved = str(path)
            except OSError:
                resolved = None
        entries.append({
            "id": tool_id,
            "categories": categories.split(","),
            "role": role,
            "available": resolved is not None,
            "path": resolved,
            "probe": "PATH lookup only; executable not invoked",
        })
    return entries


def _catalog() -> dict[str, Any]:
    return {
        "schema": "reaper.content-foundry.catalog.v1",
        "offline": True,
        "tasks": [
            {"id": "font", "outputs": ["font fallback CSS", "local @font-face manifest", "Unicode coverage"]},
            {"id": "svg", "outputs": ["sanitized SVG", "portable icon or illustration"]},
            {"id": "raster", "outputs": ["procedural RGB PNG", "base64 asset payload"]},
            {"id": "audio", "outputs": ["PCM WAV", "UI signal and short SFX"]},
            {"id": "video", "outputs": ["FFmpeg argv recipe", "render settings; no process launch"]},
            {"id": "text", "outputs": ["Markdown", "CSV", "local deterministic sample records", "dictionary substitutions"]},
            {"id": "toolchain", "outputs": ["read-only inventory of local creative and AI tools"]},
            {"id": "neural", "outputs": ["read-only local provider discovery and explicit modality-specific invocation plan"]},
            {"id": "route", "outputs": ["keyword-based task and installed-tool routing"]},
        ],
        "limits": {
            "svg_elements": MAX_SVG_ELEMENTS,
            "png_dimension": MAX_PNG_DIMENSION,
            "audio_seconds": MAX_AUDIO_SECONDS,
            "audio_sample_rate": MAX_AUDIO_RATE,
            "text_bytes": MAX_TEXT_BYTES,
        },
    }


def _color(value: Any, label: str, default: str = "#000000") -> tuple[int, int, int]:
    if value is None:
        value = default
    text = require_text(value, label)
    if not re.fullmatch(r"#[0-9a-fA-F]{3}|#[0-9a-fA-F]{6}", text):
        raise ApplicationInputError(f"{label} must be #RGB or #RRGGBB")
    digits = text[1:]
    if len(digits) == 3:
        digits = "".join(char * 2 for char in digits)
    return tuple(int(digits[index:index + 2], 16) for index in (0, 2, 4))


def _css_quote(value: str) -> str:
    # CSS string escape: hex-escape quotes, backslashes and control characters.
    escaped = []
    for char in value:
        code = ord(char)
        if char in {"'", '"', "\\"} or code < 32 or code == 127:
            escaped.append(f"\\{code:x} ")
        else:
            escaped.append(char)
    return "'" + "".join(escaped) + "'"


def _font_task(payload: dict[str, Any]) -> dict[str, Any]:
    families = payload.get("families", list(_FONT_DEFAULTS))
    if not isinstance(families, list) or not 1 <= len(families) <= 32:
        raise ApplicationInputError("'families' must be an array with 1..32 family names")
    clean_families: list[str] = []
    for index, value in enumerate(families):
        name = require_text(value, f"families[{index}]")
        if len(name) > 128:
            raise ApplicationInputError(f"families[{index}] exceeds 128 characters")
        if name not in clean_families:
            clean_families.append(name)

    generic = payload.get("generic", "sans-serif")
    if not isinstance(generic, str) or generic not in {"sans-serif", "serif", "monospace", "cursive", "fantasy", "system-ui"}:
        raise ApplicationInputError("'generic' is not a supported CSS generic family")
    css_fallback = ", ".join([*(_css_quote(name) for name in clean_families), generic])
    font_files = payload.get("font_files", [])
    if not isinstance(font_files, list) or len(font_files) > 64:
        raise ApplicationInputError("'font_files' must be an array with at most 64 entries")

    face_rules: list[str] = []
    normalized_files: list[dict[str, Any]] = []
    allowed_formats = {".woff2": "woff2", ".woff": "woff", ".ttf": "truetype", ".otf": "opentype"}
    for index, item in enumerate(font_files):
        row = require_object(item, f"font_files[{index}]")
        family = require_text(row.get("family"), f"font_files[{index}].family")
        file_name = require_text(row.get("file"), f"font_files[{index}].file")
        local_path = Path(file_name)
        suffix = local_path.suffix.lower()
        if suffix not in allowed_formats:
            raise ApplicationInputError(f"font_files[{index}].file must end in .woff2, .woff, .ttf or .otf")
        windows_path = PureWindowsPath(file_name)
        if (
            local_path.is_absolute()
            or windows_path.is_absolute()
            or bool(windows_path.drive)
            or ".." in local_path.parts
            or ".." in windows_path.parts
            or any(ord(char) < 32 for char in file_name)
            or len(file_name) > 240
        ):
            raise ApplicationInputError(f"font_files[{index}].file must be a safe relative asset path")
        weight = row.get("weight", "400")
        if str(weight) not in {"100", "200", "300", "400", "500", "600", "700", "800", "900", "normal", "bold"}:
            raise ApplicationInputError(f"font_files[{index}].weight is invalid")
        style = row.get("style", "normal")
        if not isinstance(style, str) or style not in {"normal", "italic", "oblique"}:
            raise ApplicationInputError(f"font_files[{index}].style is invalid")
        safe_url = "/".join(quote(part, safe="._-") for part in local_path.parts)
        face_rules.append(
            "@font-face {\n"
            f"  font-family: {_css_quote(family)};\n"
            f"  src: url({_css_quote(safe_url)}) format('{allowed_formats[suffix]}');\n"
            f"  font-style: {style};\n"
            f"  font-weight: {weight};\n"
            "  font-display: swap;\n"
            "}"
        )
        normalized_files.append({
            "family": family, "file": safe_url, "format": allowed_formats[suffix],
            "weight": str(weight), "style": style,
        })

    sample = payload.get("coverage_text", "")
    if not isinstance(sample, str) or len(sample) > 100_000:
        raise ApplicationInputError("'coverage_text' must be text of at most 100000 characters")
    codepoints = sorted({ord(char) for char in sample})
    ranges: list[str] = []
    if codepoints:
        first = previous = codepoints[0]
        for point in codepoints[1:]:
            if point == previous + 1:
                previous = point
                continue
            ranges.append(f"U+{first:04X}" if first == previous else f"U+{first:04X}-{previous:04X}")
            first = previous = point
        ranges.append(f"U+{first:04X}" if first == previous else f"U+{first:04X}-{previous:04X}")
    scripts = {
        "basic_latin": sum(1 for point in codepoints if point <= 0x007F),
        "latin_extended": sum(1 for point in codepoints if 0x0080 <= point <= 0x024F),
        "greek": sum(1 for point in codepoints if 0x0370 <= point <= 0x03FF),
        "cyrillic": sum(1 for point in codepoints if 0x0400 <= point <= 0x052F),
        "hebrew": sum(1 for point in codepoints if 0x0590 <= point <= 0x05FF),
        "arabic": sum(1 for point in codepoints if 0x0600 <= point <= 0x06FF),
        "cjk": sum(1 for point in codepoints if 0x4E00 <= point <= 0x9FFF),
    }
    return {
        "kind": "font-manifest",
        "font_stack": clean_families,
        "generic_fallback": generic,
        "css": f":root {{\n  --content-font-family: {css_fallback};\n}}\n" + ("\n\n".join(face_rules) + "\n" if face_rules else ""),
        "font_faces": normalized_files,
        "coverage": {"unique_codepoints": len(codepoints), "ranges": ranges, "script_counts": scripts},
        "binary_font_created": False,
        "note": "Creates a portable CSS/local-font manifest; glyph drawing and TTF/OTF compilation remain the job of a font editor.",
    }


def _number(row: dict[str, Any], key: str, default: float = 0.0, minimum: float = -1_000_000.0,
            maximum: float = 1_000_000.0) -> float:
    return require_number(row.get(key, default), key, minimum=minimum, maximum=maximum)


def _svg_task(payload: dict[str, Any]) -> dict[str, Any]:
    width = require_integer(payload.get("width", 256), "width", minimum=1, maximum=4096)
    height = require_integer(payload.get("height", 256), "height", minimum=1, maximum=4096)
    shapes = require_array(payload, "shapes")
    if len(shapes) > MAX_SVG_ELEMENTS:
        raise ApplicationInputError(f"shapes exceeds the {MAX_SVG_ELEMENTS}-element limit")
    background = payload.get("background")
    if background is not None:
        _color(background, "background")
    elements: list[str] = []
    for index, item in enumerate(shapes):
        row = require_object(item, f"shapes[{index}]")
        kind = require_text(row.get("type"), f"shapes[{index}].type")
        fill = row.get("fill", "none")
        stroke = row.get("stroke", "none")
        if fill != "none":
            _color(fill, f"shapes[{index}].fill")
        if stroke != "none":
            _color(stroke, f"shapes[{index}].stroke")
        stroke_width = _number(row, "stroke_width", 1.0, 0.0, 100.0)
        common = f'fill="{html.escape(str(fill), quote=True)}" stroke="{html.escape(str(stroke), quote=True)}" stroke-width="{stroke_width:g}"'
        if kind == "rect":
            x, y = _number(row, "x"), _number(row, "y")
            w, h = _number(row, "width", 10, 0, 1_000_000), _number(row, "height", 10, 0, 1_000_000)
            rx = _number(row, "rx", 0, 0, 1_000_000)
            elements.append(f'<rect x="{x:g}" y="{y:g}" width="{w:g}" height="{h:g}" rx="{rx:g}" {common}/>')
        elif kind == "circle":
            cx, cy = _number(row, "cx"), _number(row, "cy")
            radius = _number(row, "r", 1, 0, 1_000_000)
            elements.append(f'<circle cx="{cx:g}" cy="{cy:g}" r="{radius:g}" {common}/>')
        elif kind == "ellipse":
            cx, cy = _number(row, "cx"), _number(row, "cy")
            rx, ry = _number(row, "rx", 1, 0, 1_000_000), _number(row, "ry", 1, 0, 1_000_000)
            elements.append(f'<ellipse cx="{cx:g}" cy="{cy:g}" rx="{rx:g}" ry="{ry:g}" {common}/>')
        elif kind == "line":
            x1, y1 = _number(row, "x1"), _number(row, "y1")
            x2, y2 = _number(row, "x2"), _number(row, "y2")
            elements.append(f'<line x1="{x1:g}" y1="{y1:g}" x2="{x2:g}" y2="{y2:g}" {common}/>')
        elif kind == "polygon":
            points = require_array(row, "points")
            if not 3 <= len(points) <= 1024:
                raise ApplicationInputError(f"shapes[{index}].points must contain 3..1024 coordinate pairs")
            coords = []
            for point_index, point in enumerate(points):
                if not isinstance(point, list) or len(point) != 2:
                    raise ApplicationInputError(f"shapes[{index}].points[{point_index}] must be [x, y]")
                px = require_number(point[0], "point.x", minimum=-1_000_000, maximum=1_000_000)
                py = require_number(point[1], "point.y", minimum=-1_000_000, maximum=1_000_000)
                coords.append(f"{px:g},{py:g}")
            elements.append(f'<polygon points="{" ".join(coords)}" {common}/>')
        elif kind == "text":
            x, y = _number(row, "x"), _number(row, "y")
            size = _number(row, "font_size", 16, 1, 512)
            content = require_text(row.get("text", ""), f"shapes[{index}].text", allow_empty=True)
            anchor = row.get("anchor", "start")
            if not isinstance(anchor, str) or anchor not in {"start", "middle", "end"}:
                raise ApplicationInputError(f"shapes[{index}].anchor is invalid")
            elements.append(
                f'<text x="{x:g}" y="{y:g}" font-size="{size:g}" text-anchor="{anchor}" {common}>'
                f'{html.escape(content)}</text>'
            )
        else:
            raise ApplicationInputError(
                f"shapes[{index}].type must be rect, circle, ellipse, line, polygon or text"
            )
    background_node = f'<rect width="100%" height="100%" fill="{background}"/>' if background else ""
    body = "\n  ".join([background_node, *elements]).strip()
    svg = (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
        f'viewBox="0 0 {width} {height}" role="img">\n  {body}\n</svg>\n'
    )
    if len(svg.encode("utf-8")) > MAX_TEXT_BYTES:
        raise ApplicationInputError("generated SVG exceeds the 2 MiB output limit")
    return {"kind": "svg", "width": width, "height": height, "element_count": len(elements), "svg": svg}


def _png_chunk(tag: bytes, data: bytes) -> bytes:
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)


def _raster_task(payload: dict[str, Any]) -> dict[str, Any]:
    width = require_integer(payload.get("width", 256), "width", minimum=1, maximum=MAX_PNG_DIMENSION)
    height = require_integer(payload.get("height", 256), "height", minimum=1, maximum=MAX_PNG_DIMENSION)
    pattern = payload.get("pattern", "gradient")
    if not isinstance(pattern, str) or pattern not in {"solid", "gradient", "checker", "stripes", "noise"}:
        raise ApplicationInputError("'pattern' must be solid, gradient, checker, stripes or noise")
    first = _color(payload.get("color_a", "#26354A"), "color_a")
    second = _color(payload.get("color_b", "#6CC4A1"), "color_b")
    seed = require_integer(payload.get("seed", 0), "seed", minimum=0, maximum=2_147_483_647)
    cell = require_integer(payload.get("cell_size", 16), "cell_size", minimum=1, maximum=MAX_PNG_DIMENSION)
    rng = random.Random(seed)

    raw = bytearray()
    for y in range(height):
        raw.append(0)  # PNG filter type: None
        for x in range(width):
            if pattern == "solid":
                rgb = first
            elif pattern == "gradient":
                amount = x / max(width - 1, 1)
                rgb = tuple(round(a + (b - a) * amount) for a, b in zip(first, second))
            elif pattern == "checker":
                rgb = first if ((x // cell) + (y // cell)) % 2 == 0 else second
            elif pattern == "stripes":
                rgb = first if (x // cell) % 2 == 0 else second
            else:
                amount = rng.random()
                rgb = tuple(round(a + (b - a) * amount) for a, b in zip(first, second))
            raw.extend(rgb)

    header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    png = (
        b"\x89PNG\r\n\x1a\n"
        + _png_chunk(b"IHDR", header)
        + _png_chunk(b"IDAT", zlib.compress(bytes(raw), level=6))
        + _png_chunk(b"IEND", b"")
    )
    return {
        "kind": "png",
        "width": width,
        "height": height,
        "color_type": "RGB",
        "pattern": pattern,
        "seed": seed,
        "mime_type": "image/png",
        "base64": base64.b64encode(png).decode("ascii"),
        "bytes": len(png),
    }


def _audio_task(payload: dict[str, Any]) -> dict[str, Any]:
    preset = payload.get("preset", "ui-click")
    presets = {
        "ui-click": {"waveform": "sine", "frequency": 1200.0, "duration": 0.045},
        "confirm": {"waveform": "sine", "frequency": 880.0, "duration": 0.16},
        "error": {"waveform": "square", "frequency": 190.0, "duration": 0.22},
        "notification": {"waveform": "sine", "frequency": 660.0, "duration": 0.28},
        "sweep": {"waveform": "sine", "frequency": 440.0, "end_frequency": 880.0, "duration": 0.4},
        "noise": {"waveform": "noise", "frequency": 440.0, "duration": 0.12},
    }
    if not isinstance(preset, str) or preset not in presets:
        raise ApplicationInputError(f"unknown audio preset: {preset}")
    settings = {**presets[preset], **payload}
    waveform = settings.get("waveform", "sine")
    if not isinstance(waveform, str) or waveform not in {"sine", "square", "triangle", "saw", "noise"}:
        raise ApplicationInputError("'waveform' must be sine, square, triangle, saw or noise")
    sample_rate = require_integer(settings.get("sample_rate", 22_050), "sample_rate", minimum=8_000, maximum=MAX_AUDIO_RATE)
    duration = require_number(settings.get("duration", 0.12), "duration", minimum=0.01, maximum=MAX_AUDIO_SECONDS)
    frequency = require_number(settings.get("frequency", 440), "frequency", minimum=20, maximum=20_000)
    end_frequency = require_number(settings.get("end_frequency", frequency), "end_frequency", minimum=20, maximum=20_000)
    amplitude = require_number(settings.get("amplitude", 0.55), "amplitude", minimum=0.0, maximum=1.0)
    seed = require_integer(settings.get("seed", 0), "seed", minimum=0, maximum=2_147_483_647)
    count = int(sample_rate * duration)
    rng = random.Random(seed)
    samples = bytearray()
    attack = min(0.008, duration * 0.25)
    release = min(0.06, duration * 0.45)
    for index in range(count):
        time_value = index / sample_rate
        phase = 2.0 * math.pi * (frequency * time_value + 0.5 * (end_frequency - frequency) * time_value * time_value / duration)
        if waveform == "sine":
            value = math.sin(phase)
        elif waveform == "square":
            value = 1.0 if math.sin(phase) >= 0 else -1.0
        elif waveform == "triangle":
            value = 2.0 / math.pi * math.asin(math.sin(phase))
        elif waveform == "saw":
            value = 2.0 * ((phase / (2.0 * math.pi)) % 1.0) - 1.0
        else:
            value = rng.uniform(-1.0, 1.0)
        envelope = 1.0
        if attack > 0:
            envelope = min(envelope, time_value / attack)
        remaining = duration - time_value
        if release > 0:
            envelope = min(envelope, max(0.0, remaining / release))
        sample = int(max(-1.0, min(1.0, value * amplitude * envelope)) * 32767)
        samples.extend(struct.pack("<h", sample))

    stream = io.BytesIO()
    with wave.open(stream, "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(sample_rate)
        wav.writeframes(bytes(samples))
    encoded = stream.getvalue()
    return {
        "kind": "wav",
        "preset": preset,
        "waveform": waveform,
        "sample_rate": sample_rate,
        "channels": 1,
        "sample_width_bits": 16,
        "duration_seconds": round(count / sample_rate, 6),
        "mime_type": "audio/wav",
        "base64": base64.b64encode(encoded).decode("ascii"),
        "bytes": len(encoded),
    }


def _video_task(payload: dict[str, Any], tools: list[dict[str, Any]]) -> dict[str, Any]:
    input_file = require_text(payload.get("input"), "input")
    output_file = require_text(payload.get("output"), "output")
    if "\n" in input_file or "\r" in input_file or "\n" in output_file or "\r" in output_file:
        raise ApplicationInputError("video paths must not contain line breaks")
    if output_file.startswith("-"):
        raise ApplicationInputError("output path must not begin with '-'")
    width = require_integer(payload.get("width", 1920), "width", minimum=2, maximum=7680)
    height = require_integer(payload.get("height", 1080), "height", minimum=2, maximum=4320)
    if width % 2 or height % 2:
        raise ApplicationInputError("H.264 output width and height must be even")
    crf = require_integer(payload.get("crf", 20), "crf", minimum=0, maximum=51)
    fps = require_integer(payload.get("fps", 30), "fps", minimum=1, maximum=120)
    ffmpeg = next((item for item in tools if item["id"] == "ffmpeg"), None)
    executable = ffmpeg["path"] if ffmpeg and ffmpeg["available"] else "ffmpeg"
    argv = [
        executable, "-hide_banner", "-nostdin", "-y", "-i", input_file,
        "-vf", f"scale={width}:{height}:force_original_aspect_ratio=decrease,pad={width}:{height}:(ow-iw)/2:(oh-ih)/2",
        "-r", str(fps), "-c:v", "libx264", "-preset", "medium", "-crf", str(crf),
        "-c:a", "aac", "-movflags", "+faststart", output_file,
    ]
    return {
        "kind": "ffmpeg-render-plan",
        "argv": argv,
        "shell": False,
        "tool_available": bool(ffmpeg and ffmpeg["available"]),
        "executed": False,
        "network_used": False,
        "requires_user_approval": True,
        "note": "An argv-only recipe is returned. Reaper does not launch FFmpeg or overwrite media from this application.",
    }


def _fake_records(count: int, seed: int) -> list[dict[str, Any]]:
    rng = random.Random(seed)
    first_names = ("Alex", "Morgan", "Taylor", "Jordan", "Casey", "Riley", "Sam", "Jamie", "Robin", "Avery")
    last_names = ("Miller", "Taylor", "Wilson", "Brown", "Martin", "Clark", "Lewis", "Walker", "Hall", "Young")
    roles = ("designer", "engineer", "editor", "producer", "analyst", "artist")
    companies = ("Northstar", "Fieldnote", "Clearframe", "Openworks", "Brightline", "Stonebridge")
    records = []
    for index in range(count):
        first = rng.choice(first_names)
        last = rng.choice(last_names)
        records.append({
            "id": index + 1,
            "name": f"{first} {last}",
            "email": f"{first.lower()}.{last.lower()}{index + 1}@example.test",
            "role": rng.choice(roles),
            "company": rng.choice(companies),
        })
    return records


def _text_task(payload: dict[str, Any]) -> dict[str, Any]:
    operation = payload.get("operation", "markdown")
    if operation == "markdown":
        title = require_text(payload.get("title", "Untitled"), "title")
        sections = payload.get("sections", [])
        if not isinstance(sections, list) or len(sections) > 256:
            raise ApplicationInputError("'sections' must be an array with at most 256 entries")
        lines = [f"# {title}", ""]
        for index, item in enumerate(sections):
            row = require_object(item, f"sections[{index}]")
            heading = require_text(row.get("heading"), f"sections[{index}].heading")
            body = require_text(row.get("body", ""), f"sections[{index}].body", allow_empty=True)
            lines.extend([f"## {heading}", "", body, ""])
        text = "\n".join(lines).rstrip() + "\n"
        if len(text.encode("utf-8")) > MAX_TEXT_BYTES:
            raise ApplicationInputError("Markdown output exceeds the 2 MiB text limit")
        return {"kind": "markdown", "text": text, "characters": len(text)}
    if operation == "csv":
        rows = require_array(payload, "rows")
        if len(rows) > 100_000:
            raise ApplicationInputError("'rows' exceeds 100000 records")
        normalized = [require_object(row, f"rows[{index}]") for index, row in enumerate(rows)]
        columns = payload.get("columns")
        if columns is None:
            columns = []
            for row in normalized:
                for key in row:
                    if key not in columns:
                        columns.append(key)
        if not isinstance(columns, list) or len(columns) > 256 or any(not isinstance(key, str) for key in columns):
            raise ApplicationInputError("'columns' must be an array of up to 256 text field names")
        stream = io.StringIO(newline="")
        writer = csv.DictWriter(stream, fieldnames=columns, extrasaction="ignore", lineterminator="\n")
        writer.writeheader()
        writer.writerows(normalized)
        result = stream.getvalue()
        if len(result.encode("utf-8")) > MAX_TEXT_BYTES:
            raise ApplicationInputError("CSV output exceeds the 2 MiB text limit")
        return {"kind": "csv", "columns": columns, "row_count": len(rows), "text": result}
    if operation == "records":
        count = require_integer(payload.get("count", 10), "count", minimum=1, maximum=200)
        seed = require_integer(payload.get("seed", 0), "seed", minimum=0, maximum=2_147_483_647)
        records = _fake_records(count, seed)
        return {"kind": "json-records", "count": count, "seed": seed, "records": records}
    if operation == "lorem":
        count = require_integer(payload.get("paragraphs", 2), "paragraphs", minimum=1, maximum=32)
        seed = require_integer(payload.get("seed", 0), "seed", minimum=0, maximum=2_147_483_647)
        words = "lorem ipsum dolor sit amet consectetur adipiscing elit sed do eiusmod tempor incididunt ut labore et dolore magna aliqua".split()
        rng = random.Random(seed)
        paragraphs = []
        for _ in range(count):
            length = rng.randint(35, 65)
            sentence = " ".join(rng.choice(words) for _ in range(length))
            paragraphs.append(sentence.capitalize() + ".")
        text = "\n\n".join(paragraphs)
        return {"kind": "placeholder-copy", "seed": seed, "paragraphs": paragraphs, "text": text}
    if operation == "dictionary":
        source = require_text(payload.get("text"), "text", allow_empty=True)
        if len(source.encode("utf-8")) > MAX_TEXT_BYTES:
            raise ApplicationInputError("dictionary input exceeds the 2 MiB text limit")
        dictionary = require_object(payload.get("dictionary"), "dictionary")
        if len(dictionary) > 10_000:
            raise ApplicationInputError("'dictionary' exceeds 10000 entries")
        result = source
        for key in sorted(dictionary, key=lambda item: (-len(item), item.casefold())):
            value = require_text(dictionary[key], f"dictionary[{key}]", allow_empty=True)
            if key:
                result = result.replace(key, value)
                if len(result.encode("utf-8")) > MAX_TEXT_BYTES:
                    raise ApplicationInputError("dictionary output exceeds the 2 MiB text limit")
        return {"kind": "dictionary-substitution", "text": result, "characters": len(result)}
    raise ApplicationInputError("text operation must be markdown, csv, records, lorem or dictionary")


def _route_task(payload: dict[str, Any], tools: list[dict[str, Any]]) -> dict[str, Any]:
    intent = require_text(payload.get("intent"), "intent")
    folded = intent.casefold()
    scores = {
        category: sum(1 for keyword in keywords if keyword in folded)
        for category, keywords in _ROUTE_KEYWORDS.items()
    }
    category, score = max(scores.items(), key=lambda item: (item[1], item[0].startswith("neural-"), item[0]))
    if score == 0:
        return {
            "kind": "route",
            "matched": False,
            "intent": intent,
            "needs_more_context": True,
            "available_tasks": list(_ROUTE_KEYWORDS),
        }
    category_tools = [
        item for item in tools
        if category in item["categories"] or category.startswith("neural-") and category in item["categories"]
    ]
    available = [item for item in category_tools if item["available"]]
    builtins = {
        "typography": "font",
        "vector": "svg",
        "raster": "raster",
        "audio": "audio",
        "video": "video",
        "text": "text",
        "neural-text": "neural",
        "neural-image": "neural",
        "neural-audio": "neural",
        "neural-video": "neural",
        "neural-code": "neural",
        "neural-multimodal": "neural",
    }
    return {
        "kind": "route",
        "matched": True,
        "intent": intent,
        "category": category,
        "matched_keyword_count": score,
        "available_local_tools": [item["id"] for item in available],
        "preferred_builtin": builtins[category],
        "automatic_external_execution": False,
        "network_used": False,
    }


def _neural_task(payload: dict[str, Any], tools: list[dict[str, Any]]) -> dict[str, Any]:
    """Resolve a neural generation request to a read-only local provider plan."""
    capability = payload.get("capability", "text")
    modalities = {"text", "image", "audio", "video", "code", "multimodal"}
    if not isinstance(capability, str) or capability not in modalities:
        raise ApplicationInputError(
            "'capability' must be text, image, audio, video, code or multimodal"
        )
    model = require_text(payload.get("model"), "model")
    prompt = require_text(payload.get("prompt"), "prompt", allow_empty=True)
    if len(prompt.encode("utf-8")) > MAX_TEXT_BYTES:
        raise ApplicationInputError("'prompt' exceeds the 2 MiB text limit")
    model_path = payload.get("model_path")
    if model_path is not None:
        model_path = require_text(model_path, "model_path")
        if "://" in model_path:
            raise ApplicationInputError("model_path must be a local file path, not a URL")

    wanted = "neural-" + capability
    priority = {
        "text": ("ollama", "llama-server", "llama-cli"),
        "code": ("ollama", "llama-server", "llama-cli"),
        "image": ("comfyui",),
        "audio": ("piper",),
        "video": ("comfyui",),
        "multimodal": ("comfyui", "ollama", "llama-server"),
    }[capability]
    candidates = [item for item in tools if wanted in item["categories"]]
    available_by_id = {item["id"]: item for item in candidates if item["available"]}
    selected = next((available_by_id[item] for item in priority if item in available_by_id), None)

    base = {
        "kind": "local-neural-route",
        "schema": "reaper.content-foundry.neural-plan.v2",
        "framework": "jora.framework.odin-odin.v1",
        "orchestrator": "jora.framework.estromo.v1",
        "policy_gate": "jora.framework.pzero.v1",
        "capability": capability,
        "model": model,
        "prompt_bytes": len(prompt.encode("utf-8")),
        "model_artifact_verified": False,
        "provider_adapter_status": "discovery_only",
        "executed": False,
        "network_used": False,
        "hosted_provider_calls": 0,
        "requires_user_approval": True,
    }
    if selected is None:
        return {
            **base,
            "available": False,
            "provider_candidates": [item["id"] for item in candidates],
            "fallback": "built-in deterministic generators where a matching deterministic task exists",
            "note": (
                "No matching local provider executable was discovered. Install and explicitly configure a local "
                "runtime and local model artifacts; this discovery path never downloads models or calls hosted APIs."
            ),
        }

    argv = None
    adapter_note = "Provider discovery only; model files, workflow graphs and modality support are not verified."
    if selected["id"] == "ollama" and capability in {"text", "code"}:
        argv = [selected["path"], "run", model, prompt]
        adapter_note = "Ollama argv preview only; it is not executed and model availability is not verified."
    elif selected["id"] == "llama-cli" and capability in {"text", "code"}:
        if model_path is not None:
            argv = [selected["path"], "-m", model_path, "-p", prompt]
        else:
            adapter_note = "llama.cpp discovered; supply a local model_path before an invocation preview can be built."
    elif selected["id"] == "piper":
        adapter_note = (
            "Piper can synthesize speech, not arbitrary music/audio. Its model-specific invocation remains adapter-gated."
        )
    elif selected["id"] == "comfyui":
        adapter_note = (
            "ComfyUI workflow runtime discovered. A validated local workflow, checkpoint and node inventory are "
            "required before an invocation plan can be promoted."
        )

    return {
        **base,
        "available": True,
        "backend": selected["id"],
        "backend_role": selected["role"],
        "executable": selected["path"],
        "argv": argv,
        "provider_candidates": [item["id"] for item in candidates],
        "adapter_note": adapter_note,
        "note": (
            "The returned plan is non-executable metadata. Jora does not launch external processes, "
            "open sockets, download weights, grant permissions or publish artifacts."
        ),
    }


def run(payload: dict[str, Any]) -> dict[str, Any]:
    """Run one deterministic, offline content task."""
    data = require_object(payload)
    task = data.get("task", "catalog")
    if not isinstance(task, str):
        raise ApplicationInputError("'task' must be text")
    tools = _tool_inventory()
    if task == "catalog":
        return _catalog()
    if task == "toolchain":
        return {
            "kind": "local-toolchain-inventory",
            "tools": tools,
            "available_count": sum(1 for item in tools if item["available"]),
            "network_used": False,
            "executables_invoked": False,
        }
    if task == "route":
        return _route_task(data, tools)
    if task == "font":
        return _font_task(data)
    if task == "svg":
        return _svg_task(data)
    if task == "raster":
        return _raster_task(data)
    if task == "audio":
        return _audio_task(data)
    if task == "video":
        return _video_task(data, tools)
    if task == "text":
        return _text_task(data)
    if task == "neural":
        return _neural_task(data, tools)
    raise ApplicationInputError(
        "task must be catalog, toolchain, route, font, svg, raster, audio, video, text or neural"
    )
