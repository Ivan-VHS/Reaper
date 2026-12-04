from reaper.ui_theme import (
    PALETTES, apply_native_backdrop, native_backdrop_policy,
    palette_contrast_issues, palette_for, persona_palette_for, syntax_palette_for,
)


def test_light_and_dark_palettes_are_distinct_and_complete():
    light = palette_for("light")
    dark = palette_for("dark")
    assert light["page"] != dark["page"]
    assert light["accent"] and dark["accent"]
    assert light["editor_text"] and dark["editor_text"]


def test_system_mode_can_be_resolved_deterministically():
    assert palette_for("system", system_dark=True)["mode"] == "dark"
    assert palette_for("system", system_dark=False)["mode"] == "light"


def test_unknown_theme_is_rejected():
    try:
        palette_for("neon")
    except ValueError as error:
        assert "system" in str(error)
    else:
        raise AssertionError("unknown themes must be rejected")


def test_every_palette_meets_stage_0_1_text_contrast():
    required_status_tokens = {"success", "warning", "error", "info"}
    for name, palette in PALETTES.items():
        assert required_status_tokens.issubset(palette), name
        assert palette_contrast_issues(palette) == [], name



def test_native_backdrop_uses_windows_mica_with_portable_fallback():
    assert native_backdrop_policy("win32") == "mica"
    assert native_backdrop_policy("linux") == "opaque"
    assert native_backdrop_policy("darwin") == "opaque"
    if __import__("sys").platform != "win32":
        assert apply_native_backdrop(object()) is False


def test_mora_persona_accents_are_distinct_and_fall_back_safely():
    names = ("cable", "harper", "ging", "shanks", "mora")
    accents = {persona_palette_for(name)["accent"] for name in names}
    assert len(accents) == len(names)
    assert persona_palette_for("unknown") == persona_palette_for("harper")


def test_mora_syntax_palette_exposes_all_semantic_roles():
    required = {"declaration", "control", "import", "reserved", "type", "function", "builtin", "string", "escape", "number", "constant", "operator", "pipeline", "punctuation", "comment", "identifier", "property", "parameter", "invalid"}
    for mode in ("dark", "light", "high_contrast"):
        assert required.issubset(syntax_palette_for(mode))
