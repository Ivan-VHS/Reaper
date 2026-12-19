"""Resolve dependency graphs and optionally execute registered Reaper app handlers."""
from __future__ import annotations

import heapq
from typing import Any

from .common import ApplicationInputError, require_array, require_object, require_text

_MAX_TASKS = 256
_RECURSIVE_HANDLERS = {"dag_runner", "api_gateway"}


def run(payload: dict[str, Any]) -> dict[str, Any]:
    raw_tasks = require_array(payload, "tasks")
    if len(raw_tasks) > _MAX_TASKS:
        raise ApplicationInputError(f"tasks exceeds the {_MAX_TASKS}-task execution limit")

    tasks: dict[str, dict[str, Any]] = {}
    for index, item in enumerate(raw_tasks):
        task = require_object(item, f"tasks[{index}]")
        task_id = require_text(task.get("id"), f"tasks[{index}].id")
        if len(task_id) > 100:
            raise ApplicationInputError(f"tasks[{index}].id exceeds 100 characters")
        if task_id in tasks:
            raise ApplicationInputError(f"duplicate_task_id: {task_id}")
        raw_deps = task.get("deps", [])
        if not isinstance(raw_deps, list):
            raise ApplicationInputError(f"tasks[{index}].deps must be an array")
        deps = [require_text(dep, f"tasks[{index}].deps[]") for dep in raw_deps]
        if len(set(deps)) != len(deps):
            raise ApplicationInputError(f"tasks[{index}].deps contains duplicates")
        tasks[task_id] = task
        task["_validated_deps"] = deps

    for task_id, task in tasks.items():
        missing = sorted(set(task["_validated_deps"]) - tasks.keys())
        if missing:
            raise ApplicationInputError(f"task {task_id} depends on unknown task(s): {', '.join(missing)}")

    indegree = {task_id: len(task["_validated_deps"]) for task_id, task in tasks.items()}
    dependents: dict[str, list[str]] = {task_id: [] for task_id in tasks}
    for task_id, task in tasks.items():
        for dependency in task["_validated_deps"]:
            dependents[dependency].append(task_id)
    ready = [task_id for task_id, degree in indegree.items() if degree == 0]
    heapq.heapify(ready)
    order: list[str] = []
    levels: list[list[str]] = []
    completed: set[str] = set()

    while ready:
        current_level = sorted(ready)
        ready = []
        levels.append(current_level)
        for task_id in current_level:
            order.append(task_id)
            completed.add(task_id)
        for task_id in current_level:
            for dependent in sorted(dependents[task_id]):
                indegree[dependent] -= 1
                if indegree[dependent] == 0:
                    heapq.heappush(ready, dependent)

    if len(order) != len(tasks):
        cycle_nodes = sorted(set(tasks) - completed)
        raise ApplicationInputError("dependency_cycle: " + ", ".join(cycle_nodes))

    execute = payload.get("execute", False)
    if not isinstance(execute, bool):
        raise ApplicationInputError("execute must be a boolean")

    result: dict[str, Any] = {
        "order": order,
        "parallel_levels": levels,
        "task_count": len(tasks),
        "execution_requested": execute,
        "execution_performed": False,
    }
    if not execute:
        return result

    approval = require_object(payload.get("approval"), "approval")
    if set(approval) != {"approved", "scope", "acknowledged_risks"}:
        raise ApplicationInputError("approval must contain exactly approved, scope and acknowledged_risks")
    if approval.get("approved") is not True or approval.get("acknowledged_risks") is not True:
        raise ApplicationInputError("explicit approval and risk acknowledgement are required")
    if approval.get("scope") != "registered-app-handlers":
        raise ApplicationInputError("approval.scope must be registered-app-handlers")

    # Import lazily because the application registry imports this module at startup.
    from . import run_app

    results: dict[str, Any] = {}
    steps: list[dict[str, Any]] = []
    for position, task_id in enumerate(order):
        task = tasks[task_id]
        app_id = require_text(task.get("app_id"), f"tasks[{task_id}].app_id")
        if app_id in _RECURSIVE_HANDLERS:
            raise ApplicationInputError(f"recursive app dispatch is not supported: {app_id}")
        task_payload = require_object(task.get("payload"), f"tasks[{task_id}].payload")
        try:
            app_result = run_app(app_id, task_payload)
        except Exception as error:
            steps.append({
                "task_id": task_id,
                "app_id": app_id,
                "status": "failed",
                "error_type": type(error).__name__,
                "error": str(error)[:1024],
            })
            steps.extend(
                {"task_id": pending, "status": "skipped", "reason": "prior_task_failed"}
                for pending in order[position + 1:]
            )
            result.update({
                "status": "failed",
                "execution_performed": True,
                "completed_count": len(results),
                "steps": steps,
                "results": results,
            })
            return result
        results[task_id] = app_result
        steps.append({"task_id": task_id, "app_id": app_id, "status": "passed", "result": app_result})

    result.update({
        "status": "passed",
        "execution_performed": True,
        "completed_count": len(results),
        "steps": steps,
        "results": results,
        "execution_policy": {
            "dispatch": "registered-first-party-app-handlers-only",
            "arbitrary_shell_commands": False,
            "recursive_gateway_or_dag_calls": False,
            "individual_side_effects": "must satisfy each app handler's own approval contract",
        },
    })
    return result
