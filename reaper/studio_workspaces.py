"""Canonical module catalogue for Reaper Studio's persistent workspaces.

This file describes navigation and ownership only. It does not claim that a
workspace's optional native providers or external tools are installed.
"""
from __future__ import annotations

from dataclasses import dataclass
from types import MappingProxyType
from typing import Final


@dataclass(frozen=True, slots=True)
class StudioWorkspace:
    """A stable, user-visible Reaper Studio workspace."""

    id: str
    tab_label: str
    title: str
    description: str
    maturity: str
    source_paths: tuple[str, ...] = ()


STUDIO_WORKSPACES: Final[tuple[StudioWorkspace, ...]] = (
    StudioWorkspace(
        "ide",
        "IDE",
        "Reaper IDE",
        "Редактор, дерево проекта, language services, выполнение и вывод.",
        "Базовая рабочая среда",
        ("reaper/desktop.py", "reaper/parser.py", "reaper/runtime.py"),
    ),
    StudioWorkspace(
        "engine",
        "GAME ENGINE",
        "Game Engine",
        "Игровая логика Reaper, deterministic physics и GPU/audio/input/network contracts; реальные устройства обслуживаются доверенным host.",
        "Смешанная зрелость: source logic и контракты; native providers отдельно",
        (
            "backend/game_engine_logic.rpr",
            "backend/game_physics_solver.rpr",
            "backend/game_gpu.rpr",
            "backend/game_audio_device.rpr",
            "backend/game_input_service.rpr",
            "backend/game_network_stack.rpr",
            "backend/game_engine_roadmap_100.rpr",
            "tests/game_engine_logic.rpr",
            "tests/game_native_mechanisms.rpr",
            "hyr/README.md",
        ),
    ),
    StudioWorkspace(
        "visual",
        "GUI / UX",
        "GUI / UX Studio",
        "Визуальные редакторы RGUI и UI/UX поверх существующих Reaper contracts.",
        "Подключённые desktop tools",
        ("reaper/gui_builder_studio.py", "reaper/ui_ux_builder.py"),
    ),
    StudioWorkspace(
        "runtime",
        "RUNTIME",
        "Runtime & Debugger",
        "Интерпретатор Reaper, диагностика, выполнение и cooperative debugger.",
        "Существующие runtime services",
        ("reaper/runtime.py", "reaper/debugger.py", "reaper/language_service.py"),
    ),
    StudioWorkspace(
        "embedded",
        "EMBEDDED C",
        "Embedded C",
        "Профили MCU, инспекция исходников и подготовка ограниченного build plan.",
        "Инспекция и build planning; компилятор зависит от host toolchain",
        ("reaper/embedded.py",),
    ),
    StudioWorkspace(
        "products",
        "PRODUCTS",
        "Products & Extensions",
        "Каталог внутренних продуктов и API расширений с явной границей доверия.",
        "Каталог и plugin host API",
        ("reaper/plugins.py",),
    ),
    StudioWorkspace(
        "research",
        "RESEARCH",
        "Research Workbench",
        "Подключение выбранных локальных исследовательских проектов.",
        "Локальная интеграция",
        (),
    ),
)

WORKSPACE_BY_ID: Final = MappingProxyType(
    {workspace.id: workspace for workspace in STUDIO_WORKSPACES}
)


def get_workspace(workspace_id: str) -> StudioWorkspace:
    """Return workspace metadata or raise KeyError for an unknown ID."""
    try:
        return WORKSPACE_BY_ID[workspace_id]
    except KeyError as error:
        raise KeyError(f"Unknown Reaper Studio workspace: {workspace_id}") from error
