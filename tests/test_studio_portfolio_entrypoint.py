from pathlib import Path


def test_portfolio_workspace_is_wired_into_native_studio_menu_palette_and_shortcut():
    source = (Path(__file__).resolve().parents[1] / "reaper" / "desktop.py").read_text(encoding="utf-8")
    assert "from reaper.studio_portfolio import PortfolioWorkspaceWindow, detect_workspace_root" in source
    assert "def open_portfolio_workspace(self)" in source
    assert 'label="Открыть Portfolio Workspace…"' in source
    assert '("Portfolio Workspace · все проекты", self.open_portfolio_workspace)' in source
    assert '"<Control-Shift-p>": self.open_portfolio_workspace' in source
