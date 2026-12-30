"""Reaper Studio executable entry point with a headless package check."""
from __future__ import annotations

import sys


def package_smoke_test() -> int:
    """Validate the frozen desktop entry point without opening a Tk window."""
    from reaper.desktop import APP_TITLE, bounded_editor_font_size
    from reaper.language_service import LanguageService
    from reaper.chat_assistant import ReaperChatAssistant

    if APP_TITLE != "Clo Reaper Studio 2027 · Ivan-VHS":
        print("REAPER_DESKTOP_PACKAGE_SMOKE: application identity mismatch", file=sys.stderr)
        return 1
    if bounded_editor_font_size(11, 1) != 12:
        print("REAPER_DESKTOP_PACKAGE_SMOKE: editor zoom contract failed", file=sys.stderr)
        return 1
    if not callable(LanguageService):
        print("REAPER_DESKTOP_PACKAGE_SMOKE: language service is unavailable", file=sys.stderr)
        return 1
    if not callable(ReaperChatAssistant):
        print("REAPER_DESKTOP_PACKAGE_SMOKE: chat assistant is unavailable", file=sys.stderr)
        return 1
    print("REAPER_DESKTOP_PACKAGE_SMOKE:PASS")
    return 0


if "--smoke-test" in sys.argv:
    raise SystemExit(package_smoke_test())

from reaper.desktop import main

raise SystemExit(main())
