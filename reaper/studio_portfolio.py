"""Native, capability-aware portfolio workspace for Reaper Studio.

The module is deliberately an orchestration surface: domain operations stay in
source repositories and are invoked only through explicit, allow-listed
commands. Unknown and unavailable operations fail closed.
"""
from __future__ import annotations

from dataclasses import dataclass, field
import os
from pathlib import Path
import queue
import shlex
import shutil
import subprocess
import sys
import threading
import tkinter as tk
from tkinter import filedialog, messagebox, ttk
from typing import Iterable, Mapping

from .ui_theme import apply_studio_surface, fit_studio_window, studio_font


@dataclass(frozen=True, slots=True)
class PortfolioFeature:
    id: str
    title: str
    description: str
    maturity: str


@dataclass(frozen=True, slots=True)
class PortfolioProduct:
    id: str
    name: str
    repository: str
    description: str
    maturity: str
    features: tuple[PortfolioFeature, ...]
    actions: tuple[str, ...] = ()


@dataclass(frozen=True, slots=True)
class ActionResolution:
    action_id: str
    available: bool
    reason: str
    command: tuple[str, ...] = ()
    cwd: Path | None = None
    environment: Mapping[str, str] = field(default_factory=dict)
    target: Path | None = None
    timeout_seconds: int = 120


def _features(rows: Iterable[tuple[str, str, str, str]]) -> tuple[PortfolioFeature, ...]:
    return tuple(PortfolioFeature(*row) for row in rows)


# Maturity describes the source-backed implementation boundary, not a visual
# completion score. "specified" means design/contract only; "partial" is not
# promoted to a working native service by appearing in this catalogue.
PORTFOLIO_PRODUCTS: tuple[PortfolioProduct, ...] = (
    PortfolioProduct(
        "reaper", "Reaper", "Reaper", "Flow-first language, compiler and IDE.",
        "implemented / partial backends",
        _features((
            ("editor", "Editor and projects", "Edit .rpr/.ka source, open/save projects and navigate code.", "implemented"),
            ("check", "Lexer, parser and diagnostics", "Syntax/semantic checks with stable source diagnostics.", "implemented"),
            ("run", "Reference runtime", "Run supported programs through the Python reference semantics.", "implemented"),
            ("debug", "Debugger", "Breakpoints, continue, step and runtime inspection.", "implemented"),
            ("native", "Native C17 backend", "Inspect the supported native subset; parity remains partial.", "partial"),
            ("lsp", "LSP / DAP", "Protocol services with capability-specific coverage.", "partial"),
            ("studio", "Studio experience", "Nine-region shell contracts, semantic view model and UI policy.", "contract implemented; host rendering partial"),
            ("plugins", "Extensions", "Inspect registered local extensions and explicit capability grants.", "implemented / bounded"),
        )), ("open-repository",),
    ),
    PortfolioProduct(
        "dak", "DAK", "DAK", "Operating-system foundation and Mora desktop/application concepts.",
        "kernel / native desktop integration in progress; app catalog mixed",
        _features((
            ("shell", "Mora desktop and workspaces", "Window/workspace shell contracts and app catalogue.", "partial / specified"),
            ("illidia", "Illidia game library", "Local library, manifest discovery, executable scan and launch profiles.", "host-side implementation"),
            ("po", "Po browser", "Vertical tabs, reader view and tracker controls.", "specified"),
            ("glovery", "Glovery automation", "Trigger/action rules, gestures and macros with host permission gates.", "specified / partial"),
            ("kabon", "Ka-bon finances", "Expense records, receipts and shared-budget concepts; no payment rails.", "specified"),
            ("kavun", "Kavun gallery", "Albums, non-destructive image workflows and memory collections.", "specified / partial"),
            ("unify", "Unify continuity", "Pairing, clipboard, notification and file-transfer permission model.", "specified"),
            ("jora", "Jora", "Documentation and knowledge assistance workspace.", "specified"),
            ("sestem", "Sestem", "System overview and local resource dashboard.", "specified"),
            ("setupup", "SetupUP", "Guided first-run setup and configuration review.", "specified"),
            ("orriganize", "Orriganize", "Project and task organisation.", "specified"),
            ("abriganza", "Abriganza", "Archive browsing and inspection.", "specified"),
            ("olaab", "Olaab", "Media collection organisation.", "specified"),
            ("seu-beu", "Seu-Beu", "Sharing review and explicit consent controls.", "specified"),
            ("love-il", "Love-IL", "Private journal and local reflection records.", "specified"),
            ("poi", "Poi", "Quick capture and inbox processing.", "specified"),
            ("poi-2", "Poi-2", "Knowledge cards and linked notes.", "specified"),
            ("po-2", "Po-2", "Manual route planning and saved itineraries.", "specified"),
            ("gamecharager", "GameCharager", "Local game-library organisation; overlaps with Illidia.", "specified / overlap review"),
            ("exedotexe", "EXEdotEXE", "Executable metadata inspection without launching the file.", "specified"),
            ("beelzebul", "Beelzebul", "User-space file scanning and policy reporting.", "specified / bounded"),
            ("cockos", "Cockos audio module", "Legacy audio/recording concept retained for traceability only.", "excluded: audio modules live only in VentuSample"),
            ("concrete-thump", "Concrete Thump", "Legacy beat/chant preparation concept retained for traceability only.", "excluded: audio modules live only in VentuSample"),
            ("kernel", "Kernel and desktop host", "Kernel services, compositor, IPC, drivers and native DABI64 host.", "in progress; not asserted as complete"),
        )), ("open-repository",),
    ),
    PortfolioProduct(
        "pytyliki", "Pytyliki", "Pytyliki", "C11 processor diagnostics and bounded benchmark workbench.",
        "native CLI / desktop workbench",
        _features((
            ("cpu-profile", "CPU profile", "Read-only processor identity, topology, memory and reported ISA.", "implemented"),
            ("cpu-benchmark", "Bounded benchmark suite", "Warm-up plus repeated CPU, memory and numerical workloads with checksums.", "implemented"),
            ("report", "Evidence report", "Versioned pytyliki.report.v1 output tied to host and run.", "implemented"),
            ("memory", "Memory primitives", "Checked views, slices, arenas and pools.", "implemented"),
            ("source", "Source diagnostics", "Inspect source and report diagnostics without rewriting it.", "implemented"),
            ("embedded", "Embedded examples", "MCU/register/MMIO contracts using fake/test backends.", "implemented; no physical device access"),
            ("tuning", "Hardware tuning", "Clock, voltage, firmware, affinity and device mutation.", "not supported"),
        )), ("open-repository", "open-workbench", "cpu-profile", "cpu-benchmark"),
    ),
    PortfolioProduct(
        "oplague", "OPlague", "OPlague", "Read-only device inventory and driver-package inspection.",
        "Python workbench / Rust-Slint desktop; read-only",
        _features((
            ("devices", "PnP device inventory", "Collect Windows Plug-and-Play identity and status metadata.", "Windows host only"),
            ("package", "Package inspection", "Bounded INF, ZIP and UDRV parsing, paths, hashes and metadata.", "implemented"),
            ("signature", "Signature metadata", "Inspect signer, signature and timestamp metadata.", "implemented"),
            ("hardware-id", "Hardware ID matching", "Normalize IDs and present candidate relations for manual review.", "implemented; not a compatibility verdict"),
            ("evidence", "Evidence cases", "Local source-attributed JSON records and append-only hash linkage.", "implemented; not a digital signature"),
            ("opl", "OPL inspection plans", "Check/run bounded workspace-confined inspection plans.", "implemented"),
            ("mutation", "Driver installation / modification", "Install, load, enable, disable or modify drivers and firmware.", "prohibited / not supported"),
        )), ("open-repository", "open-workbench", "inspect-package"),
    ),
    PortfolioProduct(
        "ventusample", "VentuSample", "VentuSample", "Deterministic offline sample and beat-production engine.",
        "Qt 6 workstation / offline renderer",
        _features((
            ("crate", "Crate Scout", "Bounded PCM16 WAV import and source notes.", "implemented"),
            ("chop", "Chop Bench", "Four-slice placement and semitone resampling.", "implemented"),
            ("pocket", "Pocket Engine", "BPM, swing, snare offset, triplet rolls and micro-humanization.", "implemented"),
            ("drums", "Drum Room", "Seeded kick/snare/hat voicing.", "implemented"),
            ("loop", "Loop Lab", "Melody, drums, bass, phrase and one-shot generation profiles.", "implemented"),
            ("arrangement", "Arrangement Grid", "Bar-based sections and seeded variations; not a full song timeline.", "bounded"),
            ("texture", "Texture Rack", "Offline DSP catalogue and reusable processing kernels.", "implemented"),
            ("routing", "Beat Router", "Deterministic offline routing through bounded processors.", "implemented"),
            ("mix", "Mix Booth", "Peak/RMS/crest and linked-stereo bus processing.", "implemented; no mastering certification"),
            ("print", "Pressing Plant", "PCM16 WAV export and pack manifest.", "implemented"),
            ("realtime", "Live DAW / recording / VST host", "Real-time tracking and plug-in hosting.", "not supported by offline engine"),
        )), ("open-repository", "open-workbench"),
    ),
    PortfolioProduct(
        "kaskad", "Kaskad", "Kaskad", "K3 mathematical research corpus and exact finite arithmetic.",
        "native research workbench / exact reference package",
        _features((
            ("notation", "K3 notation", "Canonical base-1000 positional groups and formatting.", "implemented"),
            ("arithmetic", "Exact finite arithmetic", "Parse, normalize, add, compare and serialize finite values.", "implemented"),
            ("claims", "Claim registry", "Definitions, claims, assumptions and proof obligations.", "repository records"),
            ("proofs", "Proof review", "Proof documents, counterexamples and independent review records.", "evidence-dependent"),
            ("experiments", "Finite experiments", "Reproducible finite computation with explicit input scope.", "implemented; not proof of conjecture"),
            ("corpus", "Research corpus", "Canonical source documents and reader navigation.", "implemented"),
        )), ("open-repository", "open-workbench"),
    ),
    PortfolioProduct(
        "ynifed", "Ynifed", "Ynifed", "Local decision archive, YNI graph language and proof prototype.",
        "independent local tools; proof core alpha",
        _features((
            ("archive", "Decision Archive", "Local SQLite timeline, revision history and stale-write checks.", "implemented"),
            ("graph", "YNI v1 graph", "C11 lexer/parser/validator and read-only repository identity tracer.", "implemented; no remote fetch/mutation"),
            ("proof", "Ynifed-Core", "Compiler/proof prototype for the supported .ynf subset; optional Z3.", "alpha"),
            ("sync", "Cloud synchronization", "Remote synchronization and service transport.", "not supported"),
        )), ("open-repository", "open-workbench"),
    ),
    PortfolioProduct(
        "memento", "MEMENTO", "MEMENTO", "Local-first tasks, memos and alerts built around RIFT.",
        "Qt 6 downloadable host application / native C11 contracts",
        _features((
            ("tasks", "Tasks, memos and alerts", "Typed, versioned RIFT stickers with bounded fields and lifecycle.", "implemented"),
            ("projection", "Notification projection", "Deterministic due-record projection using injected time.", "implemented; no background delivery"),
            ("capsules", "Capsule snapshots", "Atomic local snapshots with revision metadata.", "implemented"),
            ("history", "History and recovery", "Bounded history, stale-safe undo/redo and explicit restore.", "implemented"),
            ("sync", "Cloud sync / push notifications", "Remote synchronization and push delivery.", "not supported"),
        )), ("open-repository", "open-workbench"),
    ),
    PortfolioProduct(
        "sam", "SAM", "SAM", "Safe Auto-Merge policy, eligibility and queue control plane.",
        "multi-language policy; GitHub adapter is effectful",
        _features((
            ("allowlist", "Repository allow-list", "Only explicitly configured repository targets are inspected.", "implemented"),
            ("eligibility", "Eligibility gate", "Open, non-draft, title, CI, human approval, resolved threads, opt-in and labels.", "implemented; fail-closed"),
            ("queue", "Queue planning", "Speculative dependency-aware queue planning and idempotent attempts.", "implemented in host layers"),
            ("dry-run", "Fleet dry-run", "Run the configured fleet adapter with DRY_RUN=1.", "available when gh/config are present"),
            ("auto-merge", "GitHub auto-merge request", "Request GitHub auto-merge; GitHub still owns the final merge decision.", "implemented with explicit target/config; never immediate merge"),
            ("bypass", "Bypass / force-push", "Disable protections, bypass checks or rewrite branches.", "not supported"),
        )), ("open-repository", "fleet-dry-run"),
    ),
)

_PRODUCT_BY_ID = {product.id: product for product in PORTFOLIO_PRODUCTS}


def portfolio_products() -> tuple[PortfolioProduct, ...]:
    """Return an immutable snapshot of the current nine-repository catalogue."""
    return tuple(list(PORTFOLIO_PRODUCTS))


def get_product(product_id: str) -> PortfolioProduct:
    try:
        return _PRODUCT_BY_ID[product_id.strip().casefold()]
    except (AttributeError, KeyError):
        raise KeyError(f"Unknown portfolio product: {product_id!r}") from None


def detect_workspace_root() -> Path:
    """Resolve the multi-repo parent without changing the process working dir."""
    configured = os.environ.get("REAPER_WORKSPACE_ROOT") or os.environ.get("IVHS_WORKSPACE_ROOT")
    if configured:
        return Path(configured).expanduser().resolve()
    return Path(__file__).resolve().parents[2]


def resolve_repository(product_id: str, workspace_root: Path | str | None = None) -> Path:
    product = get_product(product_id)
    override = os.environ.get(f"REAPER_REPO_{product.id.upper()}")
    if override:
        return Path(override).expanduser().resolve()
    root = Path(workspace_root).expanduser().resolve() if workspace_root is not None else detect_workspace_root()
    if root.name.casefold() == product.repository.casefold():
        return root
    return (root / product.repository).resolve()


def _unavailable(action_id: str, reason: str) -> ActionResolution:
    return ActionResolution(action_id=action_id, available=False, reason=reason)


def _inside_workspace(path: Path, root: Path) -> bool:
    try:
        path.relative_to(root)
        return True
    except ValueError:
        return False


def resolve_action(
    product_id: str,
    action_id: str,
    workspace_root: Path | str | None = None,
    input_path: Path | str | None = None,
    bash_path: str | None = None,
) -> ActionResolution:
    """Resolve a known operation to a concrete command or an explanatory denial.

    Commands are argv arrays (never shell strings), constrained to documented
    app entrypoints. This function performs no process launch and no mutation.
    """
    try:
        product = get_product(product_id)
    except KeyError:
        return _unavailable(action_id, f"Unknown product: {product_id!r}")
    if action_id not in product.actions:
        return _unavailable(action_id, f"Unknown action for {product.name}: {action_id}")

    root = Path(workspace_root).expanduser().resolve() if workspace_root is not None else detect_workspace_root()
    repo = resolve_repository(product.id, root)
    if not repo.is_dir():
        return _unavailable(action_id, f"Repository checkout not found: {repo}. Set REAPER_REPO_{product.id.upper()} or REAPER_WORKSPACE_ROOT.")

    if action_id == "open-repository":
        return ActionResolution(action_id, True, "Open local repository folder", cwd=repo, target=repo)

    if action_id in {"cpu-profile", "cpu-benchmark"}:
        candidates = (
            repo / "build/Release/pytyliki-workbench-cli.exe",
            repo / "build/bin/pytyliki-workbench-cli",
            repo / "build/pytyliki-workbench-cli",
        )
        binary = next((path for path in candidates if path.is_file()), None)
        if binary is None:
            return _unavailable(action_id, "Build the documented pytyliki-workbench-cli target first.")
        args = ("--profile", "--json") if action_id == "cpu-profile" else ("--suite", "--repeat", "3", "--json")
        return ActionResolution(action_id, True, "Read-only CPU profile" if action_id == "cpu-profile" else "Bounded benchmark: three recorded passes",
                                (str(binary.resolve()), *args), repo, timeout_seconds=60 if action_id == "cpu-profile" else 180)

    if action_id == "inspect-package":
        if input_path is None:
            return _unavailable(action_id, "Choose an INF, ZIP or UDRV package file to inspect.")
        package = Path(input_path).expanduser().resolve()
        if not package.is_file():
            return _unavailable(action_id, f"Package file does not exist: {package}")
        if not _inside_workspace(package, root):
            return _unavailable(action_id, "For safety, inspect only files inside the configured workspace root.")
        inspector = repo / "tools/udrv_inspector.py"
        if not inspector.is_file():
            return _unavailable(action_id, "OPlague tools/udrv_inspector.py was not found in this checkout.")
        return ActionResolution(action_id, True, "Read-only bounded package inspection",
                                (sys.executable, str(inspector), str(package), "--json"), repo, timeout_seconds=90)

    if action_id == "fleet-dry-run":
        script = repo / "scripts/fleet_automerge.sh"
        config = repo / ".github/federation-repos.json"
        shell = bash_path or shutil.which("bash")
        if not script.is_file() or not config.is_file():
            return _unavailable(action_id, "SAM fleet script or explicit repository allow-list is missing.")
        if not shell:
            return _unavailable(action_id, "Bash is required to run the SAM dry-run adapter.")
        return ActionResolution(action_id, True, "Non-mutating SAM fleet dry-run (DRY_RUN=1)",
                                (str(Path(shell).resolve()), "scripts/fleet_automerge.sh", ".github/federation-repos.json"),
                                repo, {"DRY_RUN": "1"}, timeout_seconds=180)

    if action_id == "open-workbench":
        candidates: dict[str, tuple[Path, ...]] = {
            "pytyliki": (
                repo / "dist/Pytyliki-Workbench.exe",
                repo / "desktop/pytyliki_desktop.py",
            ),
            "oplague": (repo / "oplague_app.py",),
            "ventusample": (
                repo / "build/Release/VentuSample.exe",
                repo / "build/VentuSample.exe",
                repo / "build/Release/VentuSample",
                repo / "build/VentuSample",
            ),
            "kaskad": (repo / "desktop/kaskad_desktop.py",),
            "ynifed": (repo / "desktop/ynifed_desktop.py",),
            "memento": (
                repo / "build/desktop/Release/memento-desktop.exe",
                repo / "build/desktop/memento-desktop.exe",
                repo / "build/desktop/Release/memento-desktop",
                repo / "build/desktop/memento-desktop",
            ),
        }
        target = next((path for path in candidates.get(product.id, ()) if path.is_file()), None)
        if target is not None:
            command = (str(target.resolve()),) if target.suffix.lower() in {".exe", ".app"} or os.access(target, os.X_OK) else (sys.executable, str(target))
            return ActionResolution(action_id, True, "Launch verified local workbench",
                                    command, repo, timeout_seconds=120)
        return _unavailable(action_id, "No built workbench or documented desktop entrypoint was found in this checkout.")

    return _unavailable(action_id, "Action is not supported by the native portfolio adapter.")


class PortfolioWorkspaceWindow:
    """A native ttk control room for the linked project portfolio."""

    def __init__(
        self,
        parent: tk.Misc,
        workspace_root: Path | str | None = None,
        *,
        host: tk.Misc | None = None,
    ) -> None:
        self.parent = parent
        self.host = host or parent
        self.workspace_root = Path(workspace_root).expanduser().resolve() if workspace_root else detect_workspace_root()
        self.window = tk.Toplevel(parent)
        apply_studio_surface(self.window)
        self.window.title("Reaper Studio · Portfolio Workspace")
        fit_studio_window(self.window, preferred_width=1600, preferred_height=1000,
                          min_width=900, min_height=600, aspect_ratio=16 / 9)
        self._selected_id = "reaper"
        self._closed = False
        self._action_queue: queue.Queue[tuple[str, str]] = queue.Queue()
        self._busy = False
        self._build()
        self._select_product("reaper")
        self.window.after(80, self._drain_actions)

    def _build(self) -> None:
        shell = ttk.Frame(self.window, padding=12)
        shell.pack(fill="both", expand=True)
        header = ttk.Frame(shell)
        header.pack(fill="x", pady=(0, 10))
        ttk.Label(header, text="PROJECT UNIVERSE", font=studio_font(self.window, "ui", 16, "bold")).pack(side="left")
        ttk.Label(header, text="Reaper native control room · local repositories", style="Muted.TLabel").pack(side="left", padx=14)
        self.workspace_label = ttk.Label(header, text=str(self.workspace_root), style="Muted.TLabel")
        self.workspace_label.pack(side="right")

        panes = ttk.Panedwindow(shell, orient="horizontal")
        panes.pack(fill="both", expand=True)
        left = ttk.Frame(panes, padding=(0, 0, 8, 0), width=220)
        center = ttk.Frame(panes, padding=8)
        right = ttk.Frame(panes, padding=(8, 0, 0, 0), width=285)
        panes.add(left, weight=1)
        panes.add(center, weight=4)
        panes.add(right, weight=2)

        ttk.Label(left, text="REPOSITORIES", font=studio_font(self.window, "ui", 10, "bold")).pack(anchor="w", pady=(0, 8))
        self.project_list = tk.Listbox(left, activestyle="none", exportselection=False, height=18, borderwidth=0, highlightthickness=1)
        self.project_list.pack(fill="both", expand=True)
        for product in portfolio_products():
            self.project_list.insert("end", f"{product.name}  ·  {product.id.upper()}")
        self.project_list.bind("<<ListboxSelect>>", self._on_product_select)

        self.title_var = tk.StringVar(value="")
        self.description_var = tk.StringVar(value="")
        ttk.Label(center, textvariable=self.title_var, font=studio_font(self.window, "ui", 15, "bold")).pack(anchor="w")
        ttk.Label(center, textvariable=self.description_var, wraplength=620, justify="left").pack(anchor="w", pady=(4, 10))
        self.feature_table = ttk.Treeview(center, columns=("maturity", "description"), show="tree headings", height=14)
        self.feature_table.heading("#0", text="FEATURE")
        self.feature_table.heading("maturity", text="STATE / MATURITY")
        self.feature_table.heading("description", text="SCOPE")
        self.feature_table.column("#0", width=190, minwidth=140)
        self.feature_table.column("maturity", width=170, minwidth=120)
        self.feature_table.column("description", width=470, minwidth=210)
        self.feature_table.pack(fill="both", expand=True)
        self.feature_table.bind("<<TreeviewSelect>>", self._on_feature_select)

        action_bar = ttk.LabelFrame(center, text="PROJECT ACTIONS", padding=8)
        action_bar.pack(fill="x", pady=(10, 8))
        self.actions_frame = ttk.Frame(action_bar)
        self.actions_frame.pack(fill="x")

        ttk.Label(center, text="ACTIVITY / COMMAND OUTPUT", font=studio_font(self.window, "ui", 9, "bold")).pack(anchor="w", pady=(4, 4))
        self.output = tk.Text(center, height=8, wrap="word", state="disabled", font=studio_font(self.window, "mono", 9), borderwidth=0)
        self.output.pack(fill="both", expand=False)

        ttk.Label(right, text="INSPECTOR", font=studio_font(self.window, "ui", 10, "bold")).pack(anchor="w", pady=(0, 8))
        self.inspector_title = ttk.Label(right, text="Project context", font=studio_font(self.window, "ui", 12, "bold"))
        self.inspector_title.pack(anchor="w")
        self.inspector = tk.Text(right, height=17, width=35, wrap="word", state="disabled", borderwidth=0)
        self.inspector.pack(fill="both", expand=True, pady=(6, 8))
        self.status_var = tk.StringVar(value="Ready · actions are resolved from local capabilities")
        ttk.Label(right, textvariable=self.status_var, wraplength=260).pack(anchor="w", pady=(4, 0))

        footer = ttk.Frame(shell)
        footer.pack(fill="x", pady=(10, 0))
        ttk.Label(footer, text="Ctrl+K: Reaper commands · Ctrl+Shift+P: Portfolio Workspace", style="Muted.TLabel").pack(side="left")
        ttk.Button(footer, text="Refresh", command=lambda: self._select_product(self._selected_id)).pack(side="right")

    def _on_product_select(self, _event: tk.Event | None = None) -> None:
        selection = self.project_list.curselection()
        if selection:
            product = portfolio_products()[selection[0]]
            self._select_product(product.id)

    def _select_product(self, product_id: str) -> None:
        product = get_product(product_id)
        self._selected_id = product.id
        index = [item.id for item in portfolio_products()].index(product.id)
        self.project_list.selection_clear(0, "end")
        self.project_list.selection_set(index)
        self.project_list.activate(index)
        self.title_var.set(f"{product.name}  /  {product.repository}")
        self.description_var.set(product.description)
        self.feature_table.delete(*self.feature_table.get_children())
        for feature in product.features:
            self.feature_table.insert("", "end", iid=feature.id, text=feature.title,
                                      values=(feature.maturity, feature.description))
        repo = resolve_repository(product.id, self.workspace_root)
        self.inspector_title.configure(text=product.name)
        details = [f"Repository: {product.repository}", f"Local path: {repo}",
                   f"Maturity: {product.maturity}", "", "Maturity legend:",
                   "implemented — source-backed workflow",
                   "partial / alpha — constrained capability",
                   "specified — design or contract only",
                   "not supported — intentionally unavailable",
                   "", "Trust boundary:",
                   "This workspace calls only documented local entrypoints. It does not claim backend parity or silently grant system privileges."]
        self._set_text(self.inspector, "\n".join(details))
        self._rebuild_actions(product)
        self.status_var.set("Repository available" if repo.is_dir() else f"Checkout not found: {repo}")

    def _on_feature_select(self, _event: tk.Event | None = None) -> None:
        selection = self.feature_table.selection()
        if not selection:
            return
        feature_id = selection[0]
        feature = next((item for item in get_product(self._selected_id).features if item.id == feature_id), None)
        if feature:
            self._set_text(self.inspector,
                f"{feature.title}\n\n{feature.description}\n\nMaturity: {feature.maturity}\n\n"
                "Actions are available only when a verified local adapter exists.")

    def _rebuild_actions(self, product: PortfolioProduct) -> None:
        for child in self.actions_frame.winfo_children():
            child.destroy()
        specs = [("open-repository", "Open repository")]
        if "open-workbench" in product.actions:
            specs.append(("open-workbench", "Launch workbench"))
        if product.id == "pytyliki":
            specs.extend((("cpu-profile", "CPU profile"), ("cpu-benchmark", "Run benchmark ×3")))
        if product.id == "oplague":
            specs.append(("inspect-package", "Inspect package…"))
        if product.id == "sam":
            specs.append(("fleet-dry-run", "Fleet dry-run"))
        for action_id, label in specs:
            resolution = resolve_action(product.id, action_id, self.workspace_root)
            enabled = resolution.available or action_id == "inspect-package"
            button = ttk.Button(self.actions_frame, text=label,
                                 command=lambda key=action_id: self._invoke_action(key),
                                 state="normal" if enabled else "disabled")
            button.pack(side="left", padx=(0, 6), pady=3)
            if not resolution.available and action_id != "inspect-package":
                button.configure(command=lambda reason=resolution.reason: self._log(f"Unavailable: {reason}"))

    def _invoke_action(self, action_id: str) -> None:
        product_id = self._selected_id
        input_path: Path | None = None
        if action_id == "inspect-package":
            selected = filedialog.askopenfilename(parent=self.window, title="Choose driver package",
                filetypes=(("Driver packages", "*.inf *.zip *.udrv"), ("All files", "*.*")))
            if not selected:
                return
            input_path = Path(selected)
        action = resolve_action(product_id, action_id, self.workspace_root, input_path=input_path)
        if not action.available:
            self._log(f"Unavailable: {action.reason}")
            self.status_var.set(action.reason)
            return
        if action.target is not None:
            self._open_folder(action.target)
            self._log(f"Opened folder: {action.target}")
            return
        if self._busy:
            self.status_var.set("Another command is still running")
            return
        self._busy = True
        self.status_var.set(f"Running: {action_id}")
        self._log(f"$ {shlex.join(action.command)}")
        threading.Thread(target=self._run_worker, args=(action,), daemon=True).start()

    def _run_worker(self, action: ActionResolution) -> None:
        env = os.environ.copy()
        env.update(action.environment)
        try:
            completed = subprocess.run(action.command, cwd=action.cwd, env=env,
                stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                text=True, encoding="utf-8", errors="replace", timeout=action.timeout_seconds,
                check=False, shell=False)
            self._action_queue.put(("result", f"Exit code: {completed.returncode}\n{completed.stdout[-50000:]}"))
        except subprocess.TimeoutExpired as exc:
            partial = exc.stdout or ""
            if isinstance(partial, bytes):
                partial = partial.decode("utf-8", errors="replace")
            self._action_queue.put(("error", f"Command timed out after {action.timeout_seconds}s\n{partial[-10000:]}"))
        except OSError as exc:
            self._action_queue.put(("error", f"Could not start command: {exc}"))

    def _drain_actions(self) -> None:
        if self._closed:
            return
        try:
            while True:
                kind, content = self._action_queue.get_nowait()
                self._busy = False
                self._log(content)
                self.status_var.set("Command finished" if kind == "result" else "Command failed")
        except queue.Empty:
            pass
        if not self._closed and self.window.winfo_exists():
            self.window.after(80, self._drain_actions)

    def close(self) -> None:
        self._closed = True

    def _open_folder(self, path: Path) -> None:
        try:
            if sys.platform == "win32":
                os.startfile(str(path))  # type: ignore[attr-defined]
            elif sys.platform == "darwin":
                subprocess.Popen(("open", str(path)), close_fds=True)
            else:
                subprocess.Popen(("xdg-open", str(path)), close_fds=True)
        except (OSError, AttributeError) as exc:
            messagebox.showerror("Open repository", str(exc), parent=self.window)

    def _set_text(self, widget: tk.Text, value: str) -> None:
        widget.configure(state="normal")
        widget.delete("1.0", "end")
        widget.insert("1.0", value)
        widget.configure(state="disabled")

    def _log(self, message: str) -> None:
        self.output.configure(state="normal")
        self.output.insert("end", message.rstrip() + "\n\n")
        self.output.see("end")
        self.output.configure(state="disabled")
