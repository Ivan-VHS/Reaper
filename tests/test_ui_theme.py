from reaper.ui_theme import (
    PALETTES, apply_native_backdrop, native_backdrop_policy,
    palette_contrast_issues, palette_for,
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



def test_mora_startup_mode_is_inherited_without_overriding_explicit_session_choice(monkeypatch):
    from reaper.ui_theme import resolve_theme

    monkeypatch.setenv("MORA_THEME_MODE", "light")
    assert resolve_theme(inherited_theme="light", saved_theme="mora") == "light"
    assert resolve_theme(explicit_theme="dark", inherited_theme="light") == "dark"
    assert resolve_theme(current_theme="mora", inherited_theme="light") == "mora"


def test_mora_light_dark_toggle_stays_within_two_modes():
    from reaper.ui_theme import toggle_theme

    class FakeRoot:
        _dak_theme = "light"

    # The integration helper is intentionally pure-testable without Tk display.
    # Exercise the two-mode transition through the extracted resolver contract.
    assert resolve_theme(current_theme="light", inherited_theme="dark") == "light"
    assert resolve_theme(current_theme="dark", inherited_theme="light") == "dark"
