"""Bounded, provider-neutral OPLAG cloud-plan declarations.

The module produces deterministic data only. It never opens sockets, resolves
credentials, calls provider APIs, provisions resources or executes workloads.
"""
from __future__ import annotations

import re
from typing import Any

from .compiler import (
    Token,
    _expect_count,
    _fail,
    _keyword,
    _tokenize_line,
    _validate_id,
    _value,
)

CLOUD_DECLARATIONS = frozenset(
    {
        "cloud",
        "compute",
        "storage",
        "queue",
        "network",
        "identity",
        "service",
        "autoscale",
        "replica",
        "slo",
        "depends",
    }
)

MAX_CLOUD_PROVIDERS = 128
MAX_CLOUD_RESOURCES = 1024
MAX_CLOUD_DEPENDENCIES = 4096
_REGION_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$")
_PROVIDERS = {"generic", "aws", "azure", "gcp"}
_TOPOLOGIES = {"single_region", "multi_region", "edge_federated"}
_COMPUTE_CLASSES = {"serverless", "container", "virtual_machine"}
_STORAGE_KINDS = {"object", "block"}
_SERVICE_KINDS = {"api", "worker", "scheduler"}
_AUTOSCALE_METRICS = {"cpu", "queue_depth", "request_rate"}


# These named layers preserve the user's requested fantasy/martial-arts lexicon
# while assigning every name a concrete, English-language compiler capability.
CLOUD_LANGUAGE_FEATURES: tuple[dict[str, Any], ...] = (
    {
        "id": "martial_arts_fantasy",
        "name": "Martial Arts Fantasy",
        "role": "language_extension",
        "capability": "provider_neutral_cloud_model",
        "description": "Adds declarative cloud provider, region, topology and workload planning.",
    },
    {
        "id": "chinese_heroic_fantasy",
        "name": "Chinese Heroic Fantasy",
        "role": "capability_modifier",
        "capability": "resilient_workload_profiles",
        "description": "Models bounded replicas, autoscaling ranges and multi-region resilience.",
    },
    {
        "id": "chinese_martial_arts_fiction",
        "name": "Chinese Martial Arts Fiction",
        "role": "functional_extension",
        "capability": "typed_cloud_primitives",
        "description": "Provides typed compute, storage, queue, network, identity and service declarations.",
    },
    {
        "id": "wuxia_fantasy",
        "name": "Wuxia Fantasy",
        "role": "effect_mechanism",
        "capability": "explicit_cloud_effects",
        "description": "Makes planned compute, storage, identity and network boundaries explicit.",
    },
    {
        "id": "jianghu_fiction",
        "name": "Jianghu Fiction",
        "role": "syntax_extension",
        "capability": "provider_region_topology_syntax",
        "description": "Adds concise declarations for provider scopes, regions and deployment topologies.",
    },
    {
        "id": "eastern_martial_arts",
        "name": "Eastern Martial Arts",
        "role": "semantic_extension",
        "capability": "typed_reference_validation",
        "description": "Checks resource kinds, provider references, region constraints and capacity bounds.",
    },
    {
        "id": "oriental_fantasy",
        "name": "Oriental Fantasy",
        "role": "language_model_extension",
        "capability": "cloud_resource_graph",
        "description": "Represents cloud components as a deterministic, reviewable resource graph.",
    },
    {
        "id": "swordplay_fantasy",
        "name": "Swordplay Fantasy",
        "role": "system_modifier",
        "capability": "dependency_graph_integrity",
        "description": "Validates explicit dependencies and rejects cyclic resource graphs.",
    },
    {
        "id": "kung_fu_fantasy",
        "name": "Kung Fu Fantasy",
        "role": "expressive_extension",
        "capability": "autoscaling_and_slo_constraints",
        "description": "Expresses queue-aware scaling limits and measurable service-level objectives.",
    },
    {
        "id": "chinese_swordplay",
        "name": "Chinese Swordplay",
        "role": "language_operator",
        "capability": "depends_on_binding",
        "description": "Adds the explicit depends SOURCE on TARGET resource-relationship operator.",
    },
    {
        "id": "ancient_chinese_fantasy",
        "name": "Ancient Chinese Fantasy",
        "role": "language_construct",
        "capability": "cloud_provider_scope",
        "description": "Introduces named provider and region scopes for cloud plans.",
    },
    {
        "id": "wuxia",
        "name": "Wuxia",
        "role": "functional_extension",
        "capability": "deterministic_plan_lowering",
        "description": "Lowers validated declarations into canonical, data-only cloud plan records.",
    },
    {
        "id": "xianxia",
        "name": "Xianxia",
        "role": "type_system_extension",
        "capability": "cloud_resource_types",
        "description": "Defines distinct provider, compute, storage, queue, network, identity, service and SLO types.",
    },
    {
        "id": "wuxia_fiction",
        "name": "Wuxia Fiction",
        "role": "grammar_extension",
        "capability": "oplag_cloud_v2_grammar",
        "description": "Defines the versioned line-oriented grammar for cloud planning declarations.",
    },
    {
        "id": "martial_hero_fiction",
        "name": "Martial Hero Fiction",
        "role": "transformation_mechanism",
        "capability": "source_to_manifest_lowering",
        "description": "Transforms source declarations into the versioned OPLAG cloud manifest model.",
    },
    {
        "id": "chinese_action_fantasy",
        "name": "Chinese Action Fantasy",
        "role": "cloud_adapter",
        "capability": "provider_neutral_adapter_contracts",
        "description": "Keeps provider-specific mapping behind explicit adapter contracts without invoking them.",
    },
    {
        "id": "epic_swordsmanship",
        "name": "Epic Swordsmanship",
        "role": "compiler_modifier",
        "capability": "static_cloud_semantic_checks",
        "description": "Adds compile-time validation for cloud configuration and workload constraints.",
    },
    {
        "id": "eastern_swordplay",
        "name": "Eastern Swordplay",
        "role": "compilation_extension",
        "capability": "reference_resolution_and_ordering",
        "description": "Resolves resource references and computes stable dependency ordering.",
    },
    {
        "id": "historical_martial_arts_fantasy",
        "name": "Historical Martial Arts Fantasy",
        "role": "language_core_extension",
        "capability": "bounded_offline_cloud_planning",
        "description": "Keeps cloud planning bounded, deterministic, local-first and separate from provisioning.",
    },
    {
        "id": "mythic_martial_arts_fiction",
        "name": "Mythic Martial Arts Fiction",
        "role": "language_capability_superstructure",
        "capability": "composable_versioned_feature_registry",
        "description": "Publishes the named cloud-language layers as a composable, versioned capability registry.",
    },
)


def _identifier(tokens: list[Token], index: int, description: str) -> str:
    value = str(_value(tokens, index, "identifier", description))
    return _validate_id(value, tokens[index])


def _region(tokens: list[Token], index: int, description: str) -> str:
    value = str(_value(tokens, index, "string", description))
    if not _REGION_RE.fullmatch(value):
        _fail(
            "OPLAG-E0058",
            f"{description} must be a 1-64 character ASCII region token",
            tokens[index].line,
            tokens[index].column,
            tokens[index].start,
        )
    return value


def _choice(tokens: list[Token], index: int, accepted: set[str], description: str) -> str:
    value = str(_value(tokens, index, "identifier", description))
    if value not in accepted:
        _fail(
            "OPLAG-E0058",
            f"unsupported {description} {value!r}",
            tokens[index].line,
            tokens[index].column,
            tokens[index].start,
        )
    return value


def _integer(
    tokens: list[Token],
    index: int,
    description: str,
    minimum: int,
    maximum: int,
) -> int:
    value = _value(tokens, index, "integer", description)
    if type(value) is not int or value < minimum or value > maximum:
        _fail(
            "OPLAG-E0058",
            f"{description} must be between {minimum} and {maximum}",
            tokens[index].line,
            tokens[index].column,
            tokens[index].start,
        )
    return value


def _register_id(
    value: str,
    token: Token,
    identifiers: set[str],
) -> None:
    if value in identifiers:
        _fail(
            "OPLAG-E0052",
            f"duplicate cloud or platform identifier {value!r}",
            token.line,
            token.column,
            token.start,
        )
    identifiers.add(value)


def _source_of(token: Token) -> dict[str, int]:
    return {
        "line": token.line,
        "column": token.column,
        "byte_offset": token.start,
    }


def _raise_reference(message: str, source: dict[str, int], code: str = "OPLAG-E0056") -> None:
    _fail(code, message, source["line"], source["column"], source["byte_offset"])


def _validate_acyclic(
    dependencies: list[dict[str, str]],
    entities: dict[str, dict[str, Any]],
) -> list[str]:
    remaining = {identifier: 0 for identifier in entities}
    dependents: dict[str, list[str]] = {}
    for dependency in dependencies:
        source_id = dependency["from"]
        target_id = dependency["to"]
        remaining[source_id] += 1
        dependents.setdefault(target_id, []).append(source_id)

    ready = [identifier for identifier, count in remaining.items() if count == 0]
    import heapq

    heapq.heapify(ready)
    ordered: list[str] = []
    while ready:
        identifier = heapq.heappop(ready)
        ordered.append(identifier)
        for dependent in dependents.get(identifier, []):
            remaining[dependent] -= 1
            if remaining[dependent] == 0:
                heapq.heappush(ready, dependent)

    if len(ordered) != len(entities):
        offender = min(identifier for identifier, count in remaining.items() if count > 0)
        _raise_reference(
            f"cloud dependency graph contains a cycle at {offender!r}",
            entities[offender]["_source"],
            "OPLAG-E0060",
        )
    return ordered


def parse_cloud_source(source: str, existing_ids: set[str]) -> dict[str, Any]:
    """Parse and validate OPLAG v2 cloud declarations without side effects."""
    providers: dict[str, dict[str, Any]] = {}
    resources: list[dict[str, Any]] = []
    entities: dict[str, dict[str, Any]] = {}
    dependencies: list[dict[str, str]] = []
    identifiers = set(existing_ids)
    dependency_pairs: set[tuple[str, str]] = set()
    byte_offset = 0

    for line_number, raw_line in enumerate(source.splitlines(keepends=True), start=1):
        line = raw_line.rstrip("\r\n")
        tokens = _tokenize_line(line, line_number, byte_offset)
        byte_offset += len(raw_line.encode("utf-8"))
        if not tokens or tokens[0].kind != "identifier":
            continue

        command = str(tokens[0].value)
        if command not in CLOUD_DECLARATIONS:
            continue

        command_token = tokens[0]
        record: dict[str, Any]
        identifier: str

        if command == "cloud":
            _expect_count(tokens, {8}, "cloud")
            identifier = _identifier(tokens, 1, "cloud scope identifier")
            _keyword(tokens, 2, "provider")
            provider = _choice(tokens, 3, _PROVIDERS, "cloud provider")
            _keyword(tokens, 4, "region")
            region = _region(tokens, 5, "cloud region")
            _keyword(tokens, 6, "topology")
            topology = _choice(tokens, 7, _TOPOLOGIES, "cloud topology")
            _register_id(identifier, tokens[1], identifiers)
            providers[identifier] = {
                "id": identifier,
                "provider": provider,
                "region": region,
                "topology": topology,
                "_source": _source_of(command_token),
            }
            if len(providers) > MAX_CLOUD_PROVIDERS:
                _fail("OPLAG-E0062", "cloud provider count exceeds the 128-scope limit", command_token.line, command_token.column, command_token.start)
            continue

        if command == "compute":
            _expect_count(tokens, {14}, "compute")
            identifier = _identifier(tokens, 1, "compute pool identifier")
            _keyword(tokens, 2, "cloud")
            cloud_id = _identifier(tokens, 3, "cloud scope reference")
            _keyword(tokens, 4, "class")
            compute_class = _choice(tokens, 5, _COMPUTE_CLASSES, "compute class")
            _keyword(tokens, 6, "min")
            minimum = _integer(tokens, 7, "minimum instances", 0, 128)
            _keyword(tokens, 8, "max")
            maximum = _integer(tokens, 9, "maximum instances", 1, 128)
            _keyword(tokens, 10, "cpu_millis")
            cpu_millis = _integer(tokens, 11, "CPU millicores", 1, 64000)
            _keyword(tokens, 12, "memory_mib")
            memory_mib = _integer(tokens, 13, "memory MiB", 16, 1048576)
            if minimum > maximum:
                _fail("OPLAG-E0055", "compute minimum instances cannot exceed maximum instances", tokens[7].line, tokens[7].column, tokens[7].start)
            record = {
                "id": identifier,
                "kind": "compute",
                "cloud": cloud_id,
                "class": compute_class,
                "min_instances": minimum,
                "max_instances": maximum,
                "cpu_millis": cpu_millis,
                "memory_mib": memory_mib,
            }
        elif command == "storage":
            _expect_count(tokens, {12}, "storage")
            identifier = _identifier(tokens, 1, "storage identifier")
            _keyword(tokens, 2, "cloud")
            cloud_id = _identifier(tokens, 3, "cloud scope reference")
            _keyword(tokens, 4, "kind")
            storage_kind = _choice(tokens, 5, _STORAGE_KINDS, "storage kind")
            _keyword(tokens, 6, "retention_days")
            retention_days = _integer(tokens, 7, "retention days", 1, 3650)
            _keyword(tokens, 8, "encryption")
            encryption = _choice(tokens, 9, {"required"}, "storage encryption policy")
            _keyword(tokens, 10, "residency")
            residency = _region(tokens, 11, "data residency region")
            record = {
                "id": identifier,
                "kind": "storage",
                "cloud": cloud_id,
                "storage_kind": storage_kind,
                "retention_days": retention_days,
                "encryption": encryption,
                "residency": residency,
            }
        elif command == "queue":
            _expect_count(tokens, {8}, "queue")
            identifier = _identifier(tokens, 1, "queue identifier")
            _keyword(tokens, 2, "cloud")
            cloud_id = _identifier(tokens, 3, "cloud scope reference")
            _keyword(tokens, 4, "max_messages")
            max_messages = _integer(tokens, 5, "queue message limit", 1, 1000000)
            _keyword(tokens, 6, "visibility_seconds")
            visibility = _integer(tokens, 7, "queue visibility timeout", 1, 43200)
            record = {
                "id": identifier,
                "kind": "queue",
                "cloud": cloud_id,
                "max_messages": max_messages,
                "visibility_seconds": visibility,
            }
        elif command == "network":
            _expect_count(tokens, {6}, "network")
            identifier = _identifier(tokens, 1, "network identifier")
            _keyword(tokens, 2, "cloud")
            cloud_id = _identifier(tokens, 3, "cloud scope reference")
            _keyword(tokens, 4, "exposure")
            exposure = _choice(tokens, 5, {"private"}, "network exposure")
            record = {
                "id": identifier,
                "kind": "network",
                "cloud": cloud_id,
                "exposure": exposure,
            }
        elif command == "identity":
            _expect_count(tokens, {6}, "identity")
            identifier = _identifier(tokens, 1, "workload identity identifier")
            _keyword(tokens, 2, "cloud")
            cloud_id = _identifier(tokens, 3, "cloud scope reference")
            _keyword(tokens, 4, "auth")
            auth = _choice(tokens, 5, {"workload_identity"}, "identity authentication mode")
            record = {
                "id": identifier,
                "kind": "identity",
                "cloud": cloud_id,
                "auth": auth,
            }
        elif command == "service":
            _expect_count(tokens, {14}, "service")
            identifier = _identifier(tokens, 1, "service identifier")
            _keyword(tokens, 2, "cloud")
            cloud_id = _identifier(tokens, 3, "cloud scope reference")
            _keyword(tokens, 4, "kind")
            service_kind = _choice(tokens, 5, _SERVICE_KINDS, "service kind")
            _keyword(tokens, 6, "replicas")
            replicas = _integer(tokens, 7, "service replica count", 1, 128)
            _keyword(tokens, 8, "compute")
            compute_id = _identifier(tokens, 9, "compute pool reference")
            _keyword(tokens, 10, "network")
            network_id = _identifier(tokens, 11, "network reference")
            _keyword(tokens, 12, "identity")
            identity_id = _identifier(tokens, 13, "workload identity reference")
            record = {
                "id": identifier,
                "kind": "service",
                "cloud": cloud_id,
                "service_kind": service_kind,
                "replicas": replicas,
                "compute": compute_id,
                "network": network_id,
                "identity": identity_id,
            }
        elif command == "autoscale":
            _expect_count(tokens, {10}, "autoscale")
            identifier = _identifier(tokens, 1, "autoscaling policy identifier")
            _keyword(tokens, 2, "target")
            target = _identifier(tokens, 3, "autoscaling service reference")
            _keyword(tokens, 4, "min")
            minimum = _integer(tokens, 5, "minimum autoscale instances", 0, 128)
            _keyword(tokens, 6, "max")
            maximum = _integer(tokens, 7, "maximum autoscale instances", 1, 128)
            _keyword(tokens, 8, "metric")
            metric = _choice(tokens, 9, _AUTOSCALE_METRICS, "autoscaling metric")
            if minimum > maximum:
                _fail("OPLAG-E0055", "autoscale minimum cannot exceed maximum", tokens[5].line, tokens[5].column, tokens[5].start)
            record = {
                "id": identifier,
                "kind": "autoscale",
                "target": target,
                "min_instances": minimum,
                "max_instances": maximum,
                "metric": metric,
            }
        elif command == "replica":
            _expect_count(tokens, {8}, "replica")
            identifier = _identifier(tokens, 1, "replica identifier")
            _keyword(tokens, 2, "source")
            source_id = _identifier(tokens, 3, "source storage reference")
            _keyword(tokens, 4, "region")
            region = _region(tokens, 5, "replica target region")
            _keyword(tokens, 6, "mode")
            mode = _choice(tokens, 7, {"async", "sync"}, "replication mode")
            record = {
                "id": identifier,
                "kind": "replica",
                "source": source_id,
                "region": region,
                "mode": mode,
            }
        elif command == "slo":
            _expect_count(tokens, {8}, "slo")
            identifier = _identifier(tokens, 1, "service objective identifier")
            _keyword(tokens, 2, "target")
            target = _identifier(tokens, 3, "SLO service reference")
            _keyword(tokens, 4, "availability_milli")
            availability = _integer(tokens, 5, "availability in thousandths of a percent", 95000, 99999)
            _keyword(tokens, 6, "latency_ms")
            latency = _integer(tokens, 7, "latency budget in milliseconds", 1, 600000)
            record = {
                "id": identifier,
                "kind": "slo",
                "target": target,
                "availability_milli": availability,
                "latency_ms": latency,
            }
        else:
            _expect_count(tokens, {4}, "depends")
            source_id = _identifier(tokens, 1, "dependency source")
            _keyword(tokens, 2, "on")
            target_id = _identifier(tokens, 3, "dependency target")
            if source_id == target_id:
                _fail("OPLAG-E0060", "a cloud resource cannot depend on itself", command_token.line, command_token.column, command_token.start)
            pair = (source_id, target_id)
            if pair in dependency_pairs:
                _fail("OPLAG-E0059", f"duplicate cloud dependency {source_id!r} on {target_id!r}", command_token.line, command_token.column, command_token.start)
            if len(dependencies) >= MAX_CLOUD_DEPENDENCIES:
                _fail("OPLAG-E0062", "cloud dependency count exceeds the 4096-edge limit", command_token.line, command_token.column, command_token.start)
            dependency_pairs.add(pair)
            dependencies.append({"from": source_id, "to": target_id})
            continue

        _register_id(identifier, tokens[1], identifiers)
        record["_source"] = _source_of(command_token)
        entities[identifier] = record
        resources.append(record)
        if len(resources) > MAX_CLOUD_RESOURCES:
            _fail("OPLAG-E0062", "cloud resource count exceeds the 1024-resource limit", command_token.line, command_token.column, command_token.start)

    if not providers:
        _fail("OPLAG-E0050", "OPLAG v2 requires at least one cloud provider declaration", 1, 1, 0)
    if not resources:
        _fail("OPLAG-E0050", "OPLAG v2 requires at least one cloud resource declaration", 1, 1, 0)

    for record in resources:
        source = record["_source"]
        cloud_id = record["cloud"]
        provider = providers.get(cloud_id)
        if provider is None:
            _raise_reference(f"cloud resource {record['id']!r} references unknown provider scope {cloud_id!r}", source, "OPLAG-E0051")

        kind = record["kind"]
        if kind == "storage" and record["residency"] != provider["region"]:
            if provider["topology"] == "single_region":
                _raise_reference("storage residency must match the provider region for a single-region topology", source, "OPLAG-E0057")
        elif kind == "service":
            references = (
                ("compute", "compute"),
                ("network", "network"),
                ("identity", "identity"),
            )
            for field, expected_kind in references:
                target = entities.get(record[field])
                if target is None or target["kind"] != expected_kind:
                    _raise_reference(
                        f"service {record['id']!r} requires a declared {expected_kind} resource in {field!r}",
                        source,
                    )
                if target["cloud"] != cloud_id:
                    _raise_reference("service dependencies must use the same provider scope", source, "OPLAG-E0057")
            compute = entities[record["compute"]]
            if record["replicas"] > compute["max_instances"]:
                _raise_reference("service replicas cannot exceed its compute pool maximum", source, "OPLAG-E0055")
        elif kind == "autoscale":
            target = entities.get(record["target"])
            if target is None or target["kind"] != "service":
                _raise_reference("autoscale target must reference a declared service", source)
            compute = entities[target["compute"]]
            if record["max_instances"] > compute["max_instances"]:
                _raise_reference("autoscale maximum cannot exceed the target compute pool maximum", source, "OPLAG-E0055")
        elif kind == "replica":
            target = entities.get(record["source"])
            if target is None or target["kind"] != "storage":
                _raise_reference("replica source must reference a declared storage resource", source)
            provider = providers[target["cloud"]]
            source_region = target["residency"]
            if record["region"] == source_region:
                _raise_reference("replica target region must differ from the source data-residency region", source, "OPLAG-E0061")
            if provider["topology"] == "single_region":
                _raise_reference("replication requires multi_region or edge_federated topology", source, "OPLAG-E0061")
        elif kind == "slo":
            target = entities.get(record["target"])
            if target is None or target["kind"] != "service":
                _raise_reference("SLO target must reference a declared service", source)

    for dependency in dependencies:
        source = entities.get(dependency["from"])
        target = entities.get(dependency["to"])
        if source is None or target is None:
            missing = dependency["from"] if source is None else dependency["to"]
            _fail("OPLAG-E0056", f"cloud dependency references undeclared resource {missing!r}", 1, 1, 0)
        dependency_kinds = {"compute", "storage", "queue", "network", "identity", "service"}
        if source["kind"] not in dependency_kinds or target["kind"] not in dependency_kinds:
            _raise_reference(
                "depends edges may connect compute, storage, queue, network, identity or service resources only",
                source["_source"],
            )
        if source["cloud"] != target["cloud"]:
            _raise_reference("cloud dependencies must remain within one provider scope", source["_source"], "OPLAG-E0057")

    dependency_order = _validate_acyclic(dependencies, entities)

    clean_providers = [
        {key: value for key, value in record.items() if not key.startswith("_")}
        for record in providers.values()
    ]
    clean_resources = [
        {key: value for key, value in record.items() if not key.startswith("_")}
        for record in resources
    ]
    clean_dependencies = sorted(dependencies, key=lambda item: (item["from"], item["to"]))

    return {
        "providers": sorted(clean_providers, key=lambda item: item["id"]),
        "resources": sorted(clean_resources, key=lambda item: item["id"]),
        "dependencies": clean_dependencies,
        "dependency_order": dependency_order,
        "language_features": [dict(feature) for feature in CLOUD_LANGUAGE_FEATURES],
    }
