import { createHash } from "node:crypto";

const STATES = new Set(["declared", "validated", "admitted", "running", "succeeded", "failed", "blocked", "cancelled"]);
const KINDS = new Set(["policy", "check", "operation", "artifact", "handoff"]);
const TRANSITIONS = {
  declared: new Set(["validated", "blocked"]),
  validated: new Set(["admitted", "blocked"]),
  admitted: new Set(["running", "blocked", "cancelled"]),
  running: new Set(["succeeded", "failed", "blocked", "cancelled"]),
  succeeded: new Set(),
  failed: new Set(),
  blocked: new Set(),
  cancelled: new Set()
};
const ID = /^[a-z][a-z0-9._-]{0,63}$/;
const SEMVER = /^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(?:-[0-9A-Za-z-]+(?:\.[0-9A-Za-z-]+)*)?(?:\+[0-9A-Za-z-]+(?:\.[0-9A-Za-z-]+)*)?$/;

function isRecord(value) {
  return value !== null && typeof value === "object" && !Array.isArray(value);
}

function add(errors, code, path, message) {
  errors.push({ code, path, message });
}

function compareText(left, right) {
  return left < right ? -1 : left > right ? 1 : 0;
}

function sortSet(values) {
  return [...values].sort(compareText);
}

function hasOnlyKeys(value, allowed) {
  return Object.keys(value).every((key) => allowed.includes(key));
}

export function validatePlan(plan) {
  const errors = [];
  if (!isRecord(plan)) return { ok: false, errors: [{ code: "RPR-PLAN-E001", path: "$", message: "plan must be an object" }] };

  const requiredTop = ["schema", "plan_id", "plan_version", "target", "compatibility", "nodes"];
  if (!hasOnlyKeys(plan, requiredTop) ||
      requiredTop.some((key) => !(key in plan)) || plan.schema !== "reaper.plan-ir/v1" ||
      !ID.test(plan.plan_id ?? "") || !SEMVER.test(plan.plan_version ?? "") ||
      !isRecord(plan.target) || !isRecord(plan.compatibility) || !Array.isArray(plan.nodes) || plan.nodes.length === 0) {
    add(errors, "RPR-PLAN-E001", "$", "missing or malformed required plan fields");
    return { ok: false, errors };
  }

  const target = plan.target;
  const targetKeys = ["triple", "architecture", "abi", "pointer_bits", "byte_order", "memory_model", "allocator"];
  if (!hasOnlyKeys(target, targetKeys) ||
      typeof target.triple !== "string" || target.triple.length === 0 ||
      typeof target.architecture !== "string" || target.architecture.length === 0 ||
      !["SYSV64", "DABI64", "OTHER"].includes(target.abi) ||
      ![32, 64].includes(target.pointer_bits) ||
      !["little", "big"].includes(target.byte_order) ||
      !["hosted", "freestanding"].includes(target.memory_model) ||
      !["system", "arena", "none"].includes(target.allocator) ||
      (target.abi === "SYSV64" && (target.architecture !== "x86_64" || target.pointer_bits !== 64 || target.byte_order !== "little")) ||
      (target.abi === "DABI64" && (target.architecture !== "x86_64" || target.pointer_bits !== 64 || target.byte_order !== "little"))) {
    add(errors, "RPR-PLAN-E006", "$.target", "target architecture, pointer width and ABI are inconsistent");
  }

  const compat = plan.compatibility;
  if (!hasOnlyKeys(compat, ["language_spec", "plan_ir", "contracts"]) ||
      !SEMVER.test(compat.language_spec ?? "") || compat.plan_ir !== "1.0.0" ||
      !Array.isArray(compat.contracts) ||
      compat.contracts.some((item) => typeof item !== "string" || item.length === 0) ||
      new Set(compat.contracts).size !== compat.contracts.length) {
    add(errors, "RPR-PLAN-E001", "$.compatibility", "invalid compatibility contract");
  }

  const byId = new Map();
  for (let index = 0; index < plan.nodes.length; index += 1) {
    const node = plan.nodes[index];
    const path = "$.nodes[" + index + "]";
    if (!isRecord(node) ||
        !hasOnlyKeys(node, ["id", "kind", "depends_on", "state", "state_history", "requires", "effects", "resource_budget"]) ||
        !ID.test(node.id ?? "") || !KINDS.has(node.kind) ||
        !Array.isArray(node.depends_on) || !STATES.has(node.state) ||
        !Array.isArray(node.state_history) || node.state_history.length === 0 ||
        node.state_history.some((state) => !STATES.has(state)) ||
        !Array.isArray(node.requires) || !Array.isArray(node.effects) ||
        !isRecord(node.resource_budget)) {
      add(errors, "RPR-PLAN-E001", path, "node shape or required field is invalid");
      continue;
    }
    if (byId.has(node.id)) add(errors, "RPR-PLAN-E002", path + ".id", "duplicate node id");
    else byId.set(node.id, node);
    if (new Set(node.depends_on).size !== node.depends_on.length ||
        node.depends_on.includes(node.id)) {
      add(errors, "RPR-PLAN-E003", path + ".depends_on", "duplicate or self dependency");
    }
    for (const field of ["depends_on", "requires", "effects"]) {
      if (node[field].some((value) => typeof value !== "string" || value.length === 0)) {
        add(errors, "RPR-PLAN-E001", path + "." + field, "entries must be non-empty strings");
      }
      if (new Set(node[field]).size !== node[field].length) {
        add(errors, "RPR-PLAN-E001", path + "." + field, "entries must be unique");
      }
    }
    const budget = node.resource_budget;
    if (!hasOnlyKeys(budget, ["max_steps", "max_bytes", "allocations"])) {
      add(errors, "RPR-PLAN-E001", path + ".resource_budget", "unknown resource budget field");
    }
    for (const field of ["max_steps", "max_bytes", "allocations"]) {
      if (!Number.isSafeInteger(budget[field]) || budget[field] < 0) {
        add(errors, "RPR-PLAN-E001", path + ".resource_budget." + field, "budget must be a non-negative safe integer");
      }
    }
    if (target.allocator === "none" && budget.allocations !== 0) {
      add(errors, "RPR-PLAN-E007", path + ".resource_budget.allocations", "allocator=none requires allocations=0");
    }
    let state = node.state_history[0];
    let invalidHistory = state !== "declared";
    if (invalidHistory) {
      add(errors, "RPR-PLAN-E005", path + ".state_history", "history must start at declared");
    }
    for (const next of node.state_history.slice(1)) {
      if (!TRANSITIONS[state]?.has(next)) {
        add(errors, "RPR-PLAN-E005", path + ".state_history", "illegal state transition " + state + " -> " + next);
        invalidHistory = true;
        break;
      }
      state = next;
    }
    if (!invalidHistory && state !== node.state) {
      add(errors, "RPR-PLAN-E005", path + ".state", "current state must equal the final history item");
    }
  }

  for (const [id, node] of byId) {
    for (const dependency of node.depends_on) {
      if (!byId.has(dependency)) add(errors, "RPR-PLAN-E003", "$.nodes." + id, "unknown dependency " + dependency);
    }
  }

  const hasInvalidDependency = errors.some((error) => error.code === "RPR-PLAN-E003");
  if (byId.size === plan.nodes.length && !hasInvalidDependency) {
    const ordering = topologicalOrder([...byId.values()]);
    if (ordering.length !== byId.size) add(errors, "RPR-PLAN-E004", "$.nodes", "dependency graph contains a cycle");
  }

  return { ok: errors.length === 0, errors };
}

export function topologicalOrder(nodes) {
  const byId = new Map(nodes.map((node) => [node.id, node]));
  const indegree = new Map(nodes.map((node) => [node.id, 0]));
  const outgoing = new Map(nodes.map((node) => [node.id, []]));
  for (const node of nodes) {
    for (const dependency of node.depends_on) {
      if (!byId.has(dependency)) return [];
      indegree.set(node.id, indegree.get(node.id) + 1);
      outgoing.get(dependency).push(node.id);
    }
  }
  for (const children of outgoing.values()) children.sort((a, b) => compareText(a, b));
  const ready = [...nodes.filter((node) => indegree.get(node.id) === 0).map((node) => node.id)].sort((a, b) => compareText(a, b));
  const result = [];
  while (ready.length > 0) {
    const current = ready.shift();
    result.push(current);
    for (const next of outgoing.get(current)) {
      indegree.set(next, indegree.get(next) - 1);
      if (indegree.get(next) === 0) {
        ready.push(next);
        ready.sort((a, b) => compareText(a, b));
      }
    }
  }
  return result;
}

export function canonicalPlan(plan) {
  const canonical = {
    schema: plan.schema,
    plan_id: plan.plan_id,
    plan_version: plan.plan_version,
    target: Object.fromEntries(Object.entries(plan.target).sort(([a], [b]) => compareText(a, b))),
    compatibility: {
      language_spec: plan.compatibility.language_spec,
      plan_ir: plan.compatibility.plan_ir,
      contracts: sortSet(plan.compatibility.contracts)
    },
    nodes: plan.nodes.map((node) => ({
      id: node.id,
      kind: node.kind,
      depends_on: sortSet(node.depends_on),
      state: node.state,
      state_history: [...node.state_history],
      requires: sortSet(node.requires),
      effects: sortSet(node.effects),
      resource_budget: Object.fromEntries(Object.entries(node.resource_budget).sort(([a], [b]) => compareText(a, b)))
    })).sort((a, b) => compareText(a.id, b.id))
  };
  return JSON.stringify(canonical, null, 2) + "\n";
}

export function canonicalPlanDigest(plan) {
  return createHash("sha256").update(canonicalPlan(plan), "utf8").digest("hex");
}
