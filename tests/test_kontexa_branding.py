from __future__ import annotations

from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]
BRANDED_SURFACES = (
    "assets/ivan-vhs-brand.svg",
    "README.md",
    "kontexa/provider.py",
    "kontexa/server.py",
    "kontexa/README.md",
    "kontexa/web/index.html",
    "kontexa/jora.manifest.json",
    "docs/KONTEXA.md",
    "docs/QWEN_FORGE_INTEGRATION_V1.md",
    ".github/merge-operations.json",
    "tests/test_kontexa.py",
    "tests/test_kontexa_provider.py",
    "tests/test_kontexa_server.py",
    "tests/test_kontexa_cognition_server.py",
)


class IvanVHSBrandingTests(unittest.TestCase):
    def test_parent_lockup_uses_the_exact_portfolio_wordmark(self):
        mark = (ROOT / "assets/ivan-vhs-brand.svg").read_text(encoding="utf-8")
        self.assertIn("Ivan=VHS", mark)
        self.assertNotIn("Ivan-VHS", mark)
        for forbidden in ("Open" + "AI", "Chat" + "GPT"):
            self.assertNotIn(forbidden, mark)

    def test_readme_references_the_local_parent_lockup_and_standard(self):
        readme = (ROOT / "README.md").read_text(encoding="utf-8")
        self.assertIn("assets/ivan-vhs-brand.svg", readme)
        self.assertIn("Ivan=VHS brand standard", readme)

    def test_first_party_surfaces_do_not_expose_third_party_assistant_branding(self):
        for relative_path in BRANDED_SURFACES:
            with self.subTest(path=relative_path):
                content = (ROOT / relative_path).read_text(encoding="utf-8")
                lowered = content.casefold()
                for forbidden in ("open" + "ai", "chat" + "gpt"):
                    self.assertNotIn(forbidden, lowered)

    def test_provider_name_and_manifest_component_share_the_vhs_contract(self):
        provider = (ROOT / "kontexa/provider.py").read_text(encoding="utf-8")
        server = (ROOT / "kontexa/server.py").read_text(encoding="utf-8")
        manifest = (ROOT / "kontexa/jora.manifest.json").read_text(encoding="utf-8")
        provider_tests = (ROOT / "tests/test_kontexa_provider.py").read_text(encoding="utf-8")

        self.assertIn("class VHSChatCompletionsProvider", provider)
        self.assertIn("VHSChatCompletionsProvider", server)
        self.assertIn("translation.provider.vhs-chat-completions", manifest)
        self.assertIn("test_vhs_chat_completions_contract", provider_tests)
        self.assertIn("/v1/chat/completions", provider_tests)


if __name__ == "__main__":
    unittest.main()
