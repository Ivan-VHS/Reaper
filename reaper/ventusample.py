"""VentuSample pack v1 validation and deterministic metadata comparison.

The adapter consumes metadata only. WAV assets remain in the pack folder and
are never opened, executed, modified or uploaded by this module.
"""
from __future__ import annotations

import hashlib
import json
import math
from collections.abc import Mapping
from pathlib import PurePosixPath
from typing import Any


VENTUSAMPLE_PACK_SCHEMA = "ventusample.pack.v1"
VENTUSAMPLE_PACK_SCHEMA_V2 = "ventusample.pack.v2"
VENTUSAMPLE_COMPARISON_SCHEMA = "reaper.ventusample-comparison.v1"
MAX_PACK_FILES = 256

_TOP_LEVEL_FIELDS = {"schema", "generator", "audio_format", "parameters", "source_sample", "files"}
_PARAMETER_FIELDS = {
    "style", "target", "bpm", "key", "scale", "bars", "variations",
    "swing_percent", "density_percent", "grit_percent", "saturation_percent",
    "stereo_percent", "high_pass_hz", "low_pass_hz", "snare_offset_ms",
    "bus_compression_ratio", "triplet_rolls", "micro_humanize", "vinyl_dust",
    "seed", "sample_rate", "sampler", "timbre", "source_mix_percent",
    "source_pitch_semitones",
}
_FILE_FIELDS = {"file", "peak", "rms", "crest_db", "variation"}
_STYLES = {
    "Boom Bap", "East Coast", "Harlem Dip-Trap", "G-Unit", "Modern Trap",
    "Atlanta Trap", "UK Drill", "UK Grime", "Memphis", "Jazz Rap",
    "G-Funk", "Boom Trap", "Cripple Trill", "Billionaire Golden Era",
}
_TARGETS = {"Full Loop", "Melody", "Drums", "Bass", "One-Shot Kit"}
_KEYS = {"C", "Csharp", "D", "Dsharp", "E", "F", "Fsharp", "G", "Gsharp", "A", "Asharp", "B"}
_SCALES = {"Natural Minor", "Harmonic Minor", "Dorian", "Phrygian", "Major", "Minor Pentatonic"}
_SAMPLERS = {"Clean", "MPC 2500", "MPC 3000XL", "MPC 5000"}
_TIMBRES = {"Keys", "Bell", "Pluck", "Organ", "Brass", "Strings"}
_SAMPLE_RATES = {22050, 44100, 48000, 96000}


def _integer(value: Any, name: str, minimum: int, maximum: int) -> int:
    if isinstance(value, bool) or not isinstance(value, int):
        raise TypeError(f"{name} must be a whole number")
    if not minimum <= value <= maximum:
        raise ValueError(f"{name} must be between {minimum} and {maximum}")
    return value


def _real(value: Any, name: str, minimum: float, maximum: float) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise TypeError(f"{name} must be a real number")
    result = float(value)
    if not math.isfinite(result) or not minimum <= result <= maximum:
        raise ValueError(f"{name} must be finite and between {minimum} and {maximum}")
    return result


def _choice(value: Any, name: str, options: set[str]) -> str:
    if not isinstance(value, str) or value not in options:
        raise ValueError(f"{name} must be one of the supported VentuSample values")
    return value


def _safe_filename(value: Any, name: str) -> str:
    if not isinstance(value, str) or not value or len(value) > 255:
        raise ValueError(f"{name} must be non-empty filename text of at most 255 characters")
    if value in {".", ".."} or "/" in value or "\\" in value or PurePosixPath(value).name != value:
        raise ValueError(f"{name} must be a simple relative filename, not a path")
    if any(ord(character) < 32 for character in value):
        raise ValueError(f"{name} cannot contain control characters")
    return value


def _validate_pack_v1(pack: Any) -> tuple[dict[str, float], dict[str, Any]]:
    label = "VentuSample pack"
    if not isinstance(pack, Mapping):
        raise TypeError(f"{label} must be a JSON object")
    keys = set(pack)
    missing = _TOP_LEVEL_FIELDS - keys
    extra = keys - _TOP_LEVEL_FIELDS
    if missing or extra:
        raise ValueError(f"{label} fields are invalid; missing={sorted(missing)}, extra={sorted(extra)}")
    if pack.get("schema") != VENTUSAMPLE_PACK_SCHEMA:
        raise ValueError(f"{label}.schema must be {VENTUSAMPLE_PACK_SCHEMA}")
    generator = pack.get("generator")
    if not isinstance(generator, str) or not generator.strip() or len(generator) > 128:
        raise ValueError(f"{label}.generator must be non-empty text of at most 128 characters")
    if pack.get("audio_format") != "wav_pcm16_stereo":
        raise ValueError(f"{label}.audio_format must be wav_pcm16_stereo")
    source_sample = pack.get("source_sample")
    if not isinstance(source_sample, str) or len(source_sample) > 255:
        raise ValueError(f"{label}.source_sample must be text of at most 255 characters")
    if source_sample and ("/" in source_sample or "\\" in source_sample or source_sample in {".", ".."}):
        raise ValueError(f"{label}.source_sample must contain a filename, not a local path")

    parameters = pack.get("parameters")
    if not isinstance(parameters, Mapping):
        raise TypeError(f"{label}.parameters must be an object")
    parameter_keys = set(parameters)
    missing_parameters = _PARAMETER_FIELDS - parameter_keys
    extra_parameters = parameter_keys - _PARAMETER_FIELDS
    if missing_parameters or extra_parameters:
        raise ValueError(
            f"{label}.parameters fields are invalid; missing={sorted(missing_parameters)}, "
            f"extra={sorted(extra_parameters)}"
        )

    style = _choice(parameters["style"], "parameters.style", _STYLES)
    target = _choice(parameters["target"], "parameters.target", _TARGETS)
    key = _choice(parameters["key"], "parameters.key", _KEYS)
    scale = _choice(parameters["scale"], "parameters.scale", _SCALES)
    sampler = _choice(parameters["sampler"], "parameters.sampler", _SAMPLERS)
    timbre = _choice(parameters["timbre"], "parameters.timbre", _TIMBRES)

    bpm = _integer(parameters["bpm"], "parameters.bpm", 60, 190)
    bars = _integer(parameters["bars"], "parameters.bars", 1, 16)
    variations = _integer(parameters["variations"], "parameters.variations", 1, 32)
    swing = _integer(parameters["swing_percent"], "parameters.swing_percent", 50, 68)
    density = _integer(parameters["density_percent"], "parameters.density_percent", 0, 100)
    grit = _integer(parameters["grit_percent"], "parameters.grit_percent", 0, 100)
    saturation = _integer(parameters["saturation_percent"], "parameters.saturation_percent", 0, 100)
    stereo = _integer(parameters["stereo_percent"], "parameters.stereo_percent", 0, 100)
    high_pass = _integer(parameters["high_pass_hz"], "parameters.high_pass_hz", 20, 300)
    low_pass = _integer(parameters["low_pass_hz"], "parameters.low_pass_hz", 2000, 20000)
    snare_offset = _integer(parameters["snare_offset_ms"], "parameters.snare_offset_ms", -30, 30)
    compression = _real(parameters["bus_compression_ratio"], "parameters.bus_compression_ratio", 1.0, 12.0)
    seed = _integer(parameters["seed"], "parameters.seed", 0, 2147483647)
    sample_rate = _integer(parameters["sample_rate"], "parameters.sample_rate", 22050, 96000)
    if sample_rate not in _SAMPLE_RATES:
        raise ValueError("parameters.sample_rate must be one of 22050, 44100, 48000 or 96000")
    if high_pass >= low_pass or low_pass >= 0.49 * sample_rate:
        raise ValueError("filter bounds must satisfy high_pass_hz < low_pass_hz < 0.49 * sample_rate")
    source_mix = _integer(parameters["source_mix_percent"], "parameters.source_mix_percent", 0, 100)
    source_pitch = _integer(parameters["source_pitch_semitones"], "parameters.source_pitch_semitones", -12, 12)
    for name in ("triplet_rolls", "micro_humanize", "vinyl_dust"):
        if not isinstance(parameters[name], bool):
            raise TypeError(f"parameters.{name} must be boolean")

    files = pack.get("files")
    if not isinstance(files, list) or not 1 <= len(files) <= MAX_PACK_FILES:
        raise ValueError(f"{label}.files must contain 1..{MAX_PACK_FILES} audio records")
    filenames: set[str] = set()
    peaks: list[float] = []
    rms_values: list[float] = []
    crest_values: list[float] = []
    seen_variations: set[int] = set()
    variation_counts = {number: 0 for number in range(1, variations + 1)}
    files_per_variation = 8 if target == "One-Shot Kit" else 1
    expected_count = variations * files_per_variation
    if len(files) != expected_count:
        raise ValueError(
            f"{label}.files must contain exactly {expected_count} records for "
            f"{variations} variation(s) of {target}"
        )
    for index, item in enumerate(files):
        if not isinstance(item, Mapping):
            raise TypeError(f"{label}.files[{index}] must be an object")
        if set(item) != _FILE_FIELDS:
            raise ValueError(f"{label}.files[{index}] must contain exactly {sorted(_FILE_FIELDS)}")
        filename = _safe_filename(item["file"], f"{label}.files[{index}].file")
        if not filename.lower().endswith(".wav"):
            raise ValueError(f"{label}.files[{index}].file must use the .wav extension")
        marker = filename.casefold()
        if marker in filenames:
            raise ValueError(f"{label}.files contains duplicate filename: {filename}")
        filenames.add(marker)
        peaks.append(_real(item["peak"], f"{label}.files[{index}].peak", 0.0, 1.0))
        rms_values.append(_real(item["rms"], f"{label}.files[{index}].rms", 0.0, 1.0))
        crest_values.append(_real(item["crest_db"], f"{label}.files[{index}].crest_db", 0.0, 100.0))
        variation = _integer(item["variation"], f"{label}.files[{index}].variation", 1, variations)
        seen_variations.add(variation)
        variation_counts[variation] += 1
    if seen_variations != set(range(1, variations + 1)):
        raise ValueError(f"{label}.files must contain every declared variation")
    if any(count != files_per_variation for count in variation_counts.values()):
        raise ValueError(
            f"{label}.files must contain exactly {files_per_variation} file(s) per variation"
        )

    mean = lambda values: math.fsum(values) / len(values)
    metrics = {
        "bpm_normalized": bpm / 190.0,
        "bars_normalized": bars / 16.0,
        "variations_normalized": variations / 32.0,
        "swing_normalized": (swing - 50.0) / 18.0,
        "density_normalized": density / 100.0,
        "grit_normalized": grit / 100.0,
        "saturation_normalized": saturation / 100.0,
        "stereo_normalized": stereo / 100.0,
        "high_pass_normalized": (high_pass - 20.0) / 280.0,
        "low_pass_normalized": (low_pass - 2000.0) / 18000.0,
        "snare_offset_normalized": (snare_offset + 30.0) / 60.0,
        "compression_normalized": (compression - 1.0) / 11.0,
        "triplet_rolls_enabled": float(parameters["triplet_rolls"]),
        "micro_humanize_enabled": float(parameters["micro_humanize"]),
        "vinyl_dust_enabled": float(parameters["vinyl_dust"]),
        "sample_rate_normalized": sample_rate / 96000.0,
        "source_mix_normalized": source_mix / 100.0,
        "source_pitch_normalized": (source_pitch + 12.0) / 24.0,
        "mean_peak": mean(peaks),
        "max_peak": max(peaks),
        "mean_rms": mean(rms_values),
        "mean_crest_normalized": mean(crest_values) / 100.0,
    }
    metadata = {
        "schema": pack.get("schema"),
        "generator": generator,
        "style": style,
        "target": target,
        "bpm": bpm,
        "key": key,
        "scale": scale,
        "bars": bars,
        "variations": variations,
        "seed": seed,
        "sample_rate": sample_rate,
        "sampler": sampler,
        "timbre": timbre,
        "source_sample": source_sample,
        "file_count": len(files),
        "source_sample_present": bool(source_sample),
        "musical_key": None,
        "mode_family": None,
        "measurement_basis": None,
        "loudness_standard": None,
        "mastering_algorithm": None,
        "mastering_options": None,
        "stochastic_enabled": None,
        "stochastic_intensity_percent": None,
        "stochastic_trigger_mode": None,
    }
    return metrics, metadata


_V2_TOP_LEVEL_FIELDS = {
    "measurement_basis", "loudness_standard", "mastering_algorithm",
    "mastering_options", "stochastic_enabled", "stochastic_intensity_percent",
    "stochastic_trigger_mode",
}
_V2_PARAMETER_FIELDS = {"musical_key", "mode_family"}
_V2_FILE_REQUIRED_FIELDS = {"musical_key", "scale", "mode_family", "seed_streams"}
_V2_FILE_OPTIONAL_FIELDS = {
    "inter_sample_peak_estimate", "stochastic_routes", "left_rms", "right_rms",
    "stereo_correlation", "dither", "dither_seed", "normalized",
    "normalization_skipped_silence", "integrated_lufs", "mastering",
}
_V2_MODE_FAMILIES = {"major", "minor", "modal"}
_V2_FILE_MODE_FAMILIES = _V2_MODE_FAMILIES | {"pitched_note"}


def _validate_v2_mastering_options(value: Any) -> dict[str, Any]:
    required = {
        "remove_dc", "high_pass_hz", "input_gain_db", "ceiling_dbtp",
        "lookahead_ms", "release_ms", "oversampling",
    }
    if not isinstance(value, Mapping) or set(value) != required:
        raise ValueError("mastering_options must contain exactly the supported mastering controls")
    if not isinstance(value["remove_dc"], bool):
        raise TypeError("mastering_options.remove_dc must be boolean")
    _integer(value["high_pass_hz"], "mastering_options.high_pass_hz", 0, 86400)
    _real(value["input_gain_db"], "mastering_options.input_gain_db", -24.0, 24.0)
    _real(value["ceiling_dbtp"], "mastering_options.ceiling_dbtp", -12.0, -0.1)
    _real(value["lookahead_ms"], "mastering_options.lookahead_ms", 0.0, 20.0)
    _real(value["release_ms"], "mastering_options.release_ms", 1.0, 1000.0)
    if _integer(value["oversampling"], "mastering_options.oversampling", 2, 8) not in {2, 4, 8}:
        raise ValueError("mastering_options.oversampling must be 2, 4 or 8")
    return dict(value)


def _validate_v2_file(item: Any, index: int) -> None:
    label = f"VentuSample pack.files[{index}]"
    required = _FILE_FIELDS | _V2_FILE_REQUIRED_FIELDS
    allowed = required | _V2_FILE_OPTIONAL_FIELDS
    if not isinstance(item, Mapping):
        raise TypeError(f"{label} must be an object")
    missing = required - set(item)
    extra = set(item) - allowed
    if missing or extra:
        raise ValueError(f"{label} fields are invalid; missing={sorted(missing)}, extra={sorted(extra)}")

    musical_key = item["musical_key"]
    if musical_key is not None and (
        not isinstance(musical_key, str) or not musical_key or len(musical_key) > 64
    ):
        raise ValueError(f"{label}.musical_key must be null or non-empty text up to 64 characters")
    scale = item["scale"]
    if scale is not None:
        _choice(scale, f"{label}.scale", _SCALES)
    mode_family = item["mode_family"]
    if mode_family is not None:
        _choice(mode_family, f"{label}.mode_family", _V2_FILE_MODE_FAMILIES)

    streams = item["seed_streams"]
    stream_fields = {"algorithm", "pattern", "pitch", "envelope", "noise", "modulation", "jitter"}
    if not isinstance(streams, Mapping) or set(streams) != stream_fields:
        raise ValueError(f"{label}.seed_streams must contain the seven versioned seed streams")
    if streams["algorithm"] != "vhs-domain-mix32-mt19937-v1":
        raise ValueError(f"{label}.seed_streams.algorithm is unsupported")
    for name in stream_fields - {"algorithm"}:
        _integer(streams[name], f"{label}.seed_streams.{name}", 0, 4294967295)

    if "inter_sample_peak_estimate" in item:
        _real(item["inter_sample_peak_estimate"], f"{label}.inter_sample_peak_estimate", 0.0, 1.0e12)
    if "stochastic_routes" in item:
        routes = item["stochastic_routes"]
        if not isinstance(routes, list) or len(routes) > 8 or any(
            not isinstance(route, str) or not route or len(route) > 512 for route in routes
        ):
            raise ValueError(f"{label}.stochastic_routes must be a list of at most eight route strings")
    for name in ("left_rms", "right_rms"):
        if name in item:
            _real(item[name], f"{label}.{name}", 0.0, 1.0)
    if "stereo_correlation" in item:
        _real(item["stereo_correlation"], f"{label}.stereo_correlation", -1.0, 1.0)
    if "dither" in item:
        _choice(item["dither"], f"{label}.dither", {"off", "tpdf"})
    if "dither_seed" in item:
        _integer(item["dither_seed"], f"{label}.dither_seed", 0, 4294967295)
    for name in ("normalized", "normalization_skipped_silence"):
        if name in item and not isinstance(item[name], bool):
            raise TypeError(f"{label}.{name} must be boolean")
    if "integrated_lufs" in item and item["integrated_lufs"] is not None:
        _real(item["integrated_lufs"], f"{label}.integrated_lufs", -70.0, 20.0)
    if "mastering" in item:
        mastering = item["mastering"]
        fields = {
            "input_true_peak_dbtp", "true_peak_dbtp", "max_gain_reduction_db",
            "input_dc_offset", "output_dc_offset",
        }
        if not isinstance(mastering, Mapping) or set(mastering) != fields:
            raise ValueError(f"{label}.mastering must contain the five declared mastering measurements")
        for name in ("input_true_peak_dbtp", "true_peak_dbtp"):
            _real(mastering[name], f"{label}.mastering.{name}", -300.0, 100.0)
        _real(mastering["max_gain_reduction_db"], f"{label}.mastering.max_gain_reduction_db", 0.0, 300.0)
        for name in ("input_dc_offset", "output_dc_offset"):
            _real(mastering[name], f"{label}.mastering.{name}", 0.0, 100.0)


def _validate_pack_v2(pack: Any) -> tuple[dict[str, float], dict[str, Any]]:
    label = "VentuSample pack v2"
    if not isinstance(pack, Mapping):
        raise TypeError(f"{label} must be a JSON object")
    missing = _TOP_LEVEL_FIELDS - set(pack)
    extra = set(pack) - (_TOP_LEVEL_FIELDS | _V2_TOP_LEVEL_FIELDS)
    if missing or extra:
        raise ValueError(f"{label} fields are invalid; missing={sorted(missing)}, extra={sorted(extra)}")
    if pack.get("schema") != VENTUSAMPLE_PACK_SCHEMA_V2:
        raise ValueError(f"{label}.schema must be {VENTUSAMPLE_PACK_SCHEMA_V2}")

    parameters = pack.get("parameters")
    if not isinstance(parameters, Mapping):
        raise TypeError(f"{label}.parameters must be an object")
    required_parameters = _PARAMETER_FIELDS | _V2_PARAMETER_FIELDS
    missing_parameters = required_parameters - set(parameters)
    extra_parameters = set(parameters) - required_parameters
    if missing_parameters or extra_parameters:
        raise ValueError(
            f"{label}.parameters fields are invalid; missing={sorted(missing_parameters)}, "
            f"extra={sorted(extra_parameters)}"
        )
    if not isinstance(parameters["musical_key"], str) or not parameters["musical_key"] or len(parameters["musical_key"]) > 64:
        raise ValueError(f"{label}.parameters.musical_key must be non-empty text up to 64 characters")
    _choice(parameters["mode_family"], f"{label}.parameters.mode_family", _V2_MODE_FAMILIES)

    for name, allowed in (
        ("measurement_basis", {"sample_domain", "sample_domain_and_interpolated_true_peak"}),
        ("loudness_standard", {"ITU-R BS.1770-5"}),
        ("mastering_algorithm", {"linked-lookahead-true-peak-v1"}),
        ("stochastic_trigger_mode", {"file", "fixed-blocks", "scheduled-onsets"}),
    ):
        if name in pack:
            _choice(pack[name], f"{label}.{name}", allowed)
    if "stochastic_enabled" in pack and not isinstance(pack["stochastic_enabled"], bool):
        raise TypeError(f"{label}.stochastic_enabled must be boolean")
    if "stochastic_intensity_percent" in pack:
        _integer(pack["stochastic_intensity_percent"], f"{label}.stochastic_intensity_percent", 0, 100)
    if "mastering_options" in pack:
        _validate_v2_mastering_options(pack["mastering_options"])

    files = pack.get("files")
    if not isinstance(files, list) or not 1 <= len(files) <= MAX_PACK_FILES:
        raise ValueError(f"{label}.files must contain 1..{MAX_PACK_FILES} audio records")
    for index, item in enumerate(files):
        _validate_v2_file(item, index)

    base_pack = {name: pack[name] for name in _TOP_LEVEL_FIELDS}
    base_pack["schema"] = VENTUSAMPLE_PACK_SCHEMA
    base_pack["parameters"] = {
        name: parameters[name] for name in _PARAMETER_FIELDS
    }
    base_pack["files"] = [
        {name: item[name] for name in _FILE_FIELDS}
        for item in files
    ]
    metrics, metadata = _validate_pack_v1(base_pack)
    metrics["stochastic_enabled"] = float(pack.get("stochastic_enabled", False))
    metrics["stochastic_intensity_normalized"] = (
        _integer(pack.get("stochastic_intensity_percent", 0), f"{label}.stochastic_intensity_percent", 0, 100)
        / 100.0
    )
    metadata.update({
        "schema": VENTUSAMPLE_PACK_SCHEMA_V2,
        "musical_key": parameters["musical_key"],
        "mode_family": parameters["mode_family"],
        "measurement_basis": pack.get("measurement_basis"),
        "loudness_standard": pack.get("loudness_standard"),
        "mastering_algorithm": pack.get("mastering_algorithm"),
        "mastering_options": pack.get("mastering_options"),
        "stochastic_enabled": pack.get("stochastic_enabled", False),
        "stochastic_intensity_percent": pack.get("stochastic_intensity_percent", 0),
        "stochastic_trigger_mode": pack.get("stochastic_trigger_mode"),
    })
    return metrics, metadata


def _validate_pack(pack: Any) -> tuple[dict[str, float], dict[str, Any]]:
    if isinstance(pack, Mapping) and pack.get("schema") == VENTUSAMPLE_PACK_SCHEMA_V2:
        return _validate_pack_v2(pack)
    return _validate_pack_v1(pack)


def ventusample_metrics(pack: Any) -> dict[str, float]:
    """Validate a complete VentuSample pack manifest and return normalized metrics."""
    metrics, _ = _validate_pack(pack)
    return dict(sorted(metrics.items()))


def compare_ventusample_packs(reference: Any, candidate: Any) -> dict[str, Any]:
    """Compare two validated pack manifests without opening or altering assets."""
    left, left_meta = _validate_pack(reference)
    right, right_meta = _validate_pack(candidate)
    if left_meta["schema"] != right_meta["schema"]:
        raise ValueError("VentuSample pack schema versions differ; refusing implicit comparison")
    if left.keys() != right.keys():
        raise ValueError("VentuSample metric dimensions differ; refusing implicit alignment")

    dimensions = list(sorted(left))
    reference_values = [left[name] for name in dimensions]
    candidate_values = [right[name] for name in dimensions]
    distance = math.sqrt(
        math.fsum((left_value - right_value) ** 2
                  for left_value, right_value in zip(reference_values, candidate_values, strict=True))
    )

    components = {
        name: {
            "reference": left[name],
            "candidate": right[name],
            "difference": right[name] - left[name],
        }
        for name in dimensions
    }
    result: dict[str, Any] = {
        "schema": VENTUSAMPLE_COMPARISON_SCHEMA,
        "mode": "read_only",
        "reference": left_meta,
        "candidate": right_meta,
        "same_schema": left_meta["schema"] == right_meta["schema"],
        "same_style": left_meta["style"] == right_meta["style"],
        "same_musical_key": left_meta["musical_key"] == right_meta["musical_key"],
        "same_mode_family": left_meta["mode_family"] == right_meta["mode_family"],
        "same_stochastic_contract": (
            left_meta["stochastic_enabled"] == right_meta["stochastic_enabled"]
            and left_meta["stochastic_intensity_percent"] == right_meta["stochastic_intensity_percent"]
            and left_meta["stochastic_trigger_mode"] == right_meta["stochastic_trigger_mode"]
        ),
        "same_target": left_meta["target"] == right_meta["target"],
        "same_key_and_scale": (
            left_meta["key"] == right_meta["key"] and left_meta["scale"] == right_meta["scale"]
        ),
        "same_sampler": left_meta["sampler"] == right_meta["sampler"],
        "same_timbre": left_meta["timbre"] == right_meta["timbre"],
        "same_seed": left_meta["seed"] == right_meta["seed"],
        "dimensions": dimensions,
        "dimension_count": len(dimensions),
        "euclidean_distance": distance,
        "distance_backend": "python-standard-library",
        "components": components,
    }
    canonical = json.dumps(
        result, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False
    ).encode("utf-8")
    result["report_sha256"] = hashlib.sha256(canonical).hexdigest()
    return result


def main(argv: list[str] | None = None) -> int:
    """Compare two explicit pack-v1 or pack-v2 metadata files without reading WAV assets."""
    import argparse
    from .federation import read_json, write_json

    parser = argparse.ArgumentParser(
        prog="reaper-ventusample-pack-compare",
        description="Validate and compare two VentuSample pack-v1 or pack-v2 metadata files.",
    )
    parser.add_argument("reference", help="explicit reference pack JSON file")
    parser.add_argument("candidate", help="explicit candidate pack JSON file")
    parser.add_argument("--output", help="optional explicit JSON report path")
    args = parser.parse_args(argv)
    report = compare_ventusample_packs(read_json(args.reference), read_json(args.candidate))
    if args.output:
        write_json(args.output, report)
    else:
        print(json.dumps(report, ensure_ascii=False, indent=2, allow_nan=False))
    return 0
