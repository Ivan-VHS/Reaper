#include "reaper/semantic_obligations.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const uint32_t function_one_calls[] = { 2u };
static const uint32_t function_two_calls[] = { 1u };
static const ReaperSemanticFunction valid_functions[] = {
    { 1u, REAPER_EFFECT_FILE_READ,
      REAPER_EFFECT_FILE_READ | REAPER_EFFECT_DEVICE_READ,
      function_one_calls, 1u },
    { 2u, REAPER_EFFECT_DEVICE_READ,
      REAPER_EFFECT_FILE_READ | REAPER_EFFECT_DEVICE_READ,
      function_two_calls, 1u }
};
static const ReaperSemanticRegion valid_regions[] = {
    { 0u, REAPER_SEMANTIC_NO_ID },
    { 1u, 0u },
    { 2u, REAPER_SEMANTIC_NO_ID }
};
static const ReaperSemanticResource valid_resources[] = {
    { 10u, 0u, REAPER_SEMANTIC_OWNED, 1u, 1u }
};
static const ReaperSemanticOwnershipEvent valid_events[] = {
    { 10u, REAPER_SEMANTIC_BORROW_SHARED, 100u, 1u },
    { 10u, REAPER_SEMANTIC_READ, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID },
    { 10u, REAPER_SEMANTIC_END_BORROW, 100u, REAPER_SEMANTIC_NO_ID },
    { 10u, REAPER_SEMANTIC_MOVE, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID }
};
static ReaperSemanticContract valid_contract(void) {
    ReaperSemanticContract contract = {
        REAPER_SEMANTIC_OBLIGATIONS_VERSION,
        { "x86_64-unknown-linux-gnu", 8u, 8u, REAPER_SEMANTIC_ABI_DABI64, 1u },
        REAPER_EFFECT_FILE_READ | REAPER_EFFECT_DEVICE_READ,
        valid_functions, sizeof valid_functions / sizeof valid_functions[0],
        valid_regions, sizeof valid_regions / sizeof valid_regions[0],
        valid_resources, sizeof valid_resources / sizeof valid_resources[0],
        valid_events, sizeof valid_events / sizeof valid_events[0],
        { 100u, 4096u, 1000u, 2u, 100u, 4096u, 1000u, 2u }
    };
    return contract;
}

static void valid_contract_computes_recursive_effect_closure(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    uint32_t inferred[2] = { 0u, 0u };
    assert(reaper_semantic_contract_verify(&contract, inferred, 2u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_NONE);
    assert(inferred[0] == (REAPER_EFFECT_FILE_READ | REAPER_EFFECT_DEVICE_READ));
    assert(inferred[1] == (REAPER_EFFECT_FILE_READ | REAPER_EFFECT_DEVICE_READ));
    assert(strcmp(reaper_semantic_error_name(REAPER_SEMANTIC_ERROR_CAPABILITY), "capability") == 0);
}

static void undeclared_transitive_effect_is_rejected(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticFunction functions[] = {
        { 1u, 0u, 0u, function_one_calls, 1u },
        { 2u, REAPER_EFFECT_DEVICE_READ, REAPER_EFFECT_DEVICE_READ, NULL, 0u }
    };
    ReaperSemanticError error;
    contract.functions = functions;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_UNDECLARED_EFFECT);
}

static void missing_capability_unknown_effect_and_unknown_callee_fail_closed(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    ReaperSemanticFunction one = { 1u, REAPER_EFFECT_DEVICE_WRITE,
        REAPER_EFFECT_DEVICE_WRITE, NULL, 0u };
    contract.functions = &one;
    contract.function_count = 1u;
    contract.granted_effects = 0u;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_CAPABILITY);

    one.direct_effects = 1u << 12;
    one.declared_effects = 1u << 12;
    contract.granted_effects = REAPER_EFFECT_ALL;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_EFFECT);

    one.direct_effects = 0u;
    one.declared_effects = 0u;
    one.callees = function_one_calls;
    one.callee_count = 1u;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_CALL);
}

static void module_tables_are_bounded_before_traversal(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    contract.function_count = 4097u;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_MODULE);
    contract = valid_contract();
    contract.ownership_event_count = 4097u;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_MODULE);
}

static void target_abi_and_output_capacity_are_checked(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    uint32_t too_small[1] = { 0u };
    assert(!reaper_semantic_contract_verify(&contract, too_small, 1u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_MEMORY);

    contract.target.target_triple = "aarch64-unknown-linux-gnu";
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_TARGET);
}

static void budget_limits_are_inclusive_and_overruns_rejected(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    assert(reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    contract.budget.estimated_memory_bytes++;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_BUDGET);
}

static void borrow_exclusivity_and_end_lifetime_are_enforced(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    ReaperSemanticOwnershipEvent conflict[] = {
        { 10u, REAPER_SEMANTIC_BORROW_SHARED, 100u, 1u },
        { 10u, REAPER_SEMANTIC_WRITE, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_END_BORROW, 100u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_DROP, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID }
    };
    contract.ownership_events = conflict;
    contract.ownership_event_count = sizeof conflict / sizeof conflict[0];
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_OWNERSHIP);

    ReaperSemanticOwnershipEvent unbalanced[] = {
        { 10u, REAPER_SEMANTIC_BORROW_MUT, 101u, 1u }
    };
    contract.ownership_events = unbalanced;
    contract.ownership_event_count = sizeof unbalanced / sizeof unbalanced[0];
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_OWNERSHIP);
}

static void borrowed_reads_and_writes_require_matching_authority(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    ReaperSemanticOwnershipEvent allowed[] = {
        { 10u, REAPER_SEMANTIC_BORROW_SHARED, 301u, 1u },
        { 10u, REAPER_SEMANTIC_BORROW_READ, 301u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_END_BORROW, 301u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_BORROW_MUT, 302u, 1u },
        { 10u, REAPER_SEMANTIC_BORROW_READ, 302u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_BORROW_WRITE, 302u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_END_BORROW, 302u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_DROP, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID }
    };
    contract.ownership_events = allowed;
    contract.ownership_event_count = sizeof allowed / sizeof allowed[0];
    assert(reaper_semantic_contract_verify(&contract, NULL, 0u, &error));

    ReaperSemanticOwnershipEvent denied[] = {
        { 10u, REAPER_SEMANTIC_BORROW_SHARED, 303u, 1u },
        { 10u, REAPER_SEMANTIC_BORROW_WRITE, 303u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_END_BORROW, 303u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_DROP, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID }
    };
    contract.ownership_events = denied;
    contract.ownership_event_count = sizeof denied / sizeof denied[0];
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_OWNERSHIP);
}

static void use_after_move_borrowed_move_and_reused_borrow_fail(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    ReaperSemanticOwnershipEvent use_after_move[] = {
        { 10u, REAPER_SEMANTIC_MOVE, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_READ, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID }
    };
    contract.ownership_events = use_after_move;
    contract.ownership_event_count = sizeof use_after_move / sizeof use_after_move[0];
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_OWNERSHIP);

    ReaperSemanticResource borrowed = { 10u, 0u, REAPER_SEMANTIC_BORROWED, 0u, 0u };
    ReaperSemanticOwnershipEvent borrowed_move = {
        10u, REAPER_SEMANTIC_MOVE, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID
    };
    contract.resources = &borrowed;
    contract.resource_count = 1u;
    contract.ownership_events = &borrowed_move;
    contract.ownership_event_count = 1u;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));

    contract.resources = valid_resources;
    contract.ownership_events = valid_events;
    contract.ownership_event_count = sizeof valid_events / sizeof valid_events[0];
    ReaperSemanticOwnershipEvent reused[] = {
        { 10u, REAPER_SEMANTIC_BORROW_SHARED, 100u, 1u },
        { 10u, REAPER_SEMANTIC_END_BORROW, 100u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_BORROW_SHARED, 100u, 1u },
        { 10u, REAPER_SEMANTIC_END_BORROW, 100u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_DROP, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID }
    };
    contract.ownership_events = reused;
    contract.ownership_event_count = sizeof reused / sizeof reused[0];
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
}

static void shared_borrowed_resources_cannot_mutate_or_mutably_reborrow(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    ReaperSemanticResource borrowed_shared = {
        10u, 0u, REAPER_SEMANTIC_BORROWED, 0u, 0u
    };
    ReaperSemanticOwnershipEvent direct_write = {
        10u, REAPER_SEMANTIC_WRITE, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID
    };
    contract.resources = &borrowed_shared;
    contract.resource_count = 1u;
    contract.ownership_events = &direct_write;
    contract.ownership_event_count = 1u;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_OWNERSHIP);

    ReaperSemanticOwnershipEvent mutable_reborrow = {
        10u, REAPER_SEMANTIC_BORROW_MUT, 401u, 1u
    };
    contract.ownership_events = &mutable_reborrow;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));

    ReaperSemanticResource borrowed_mut = {
        10u, 0u, REAPER_SEMANTIC_BORROWED, 0u, 1u
    };
    ReaperSemanticOwnershipEvent allowed[] = {
        { 10u, REAPER_SEMANTIC_BORROW_MUT, 402u, 1u },
        { 10u, REAPER_SEMANTIC_BORROW_WRITE, 402u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_END_BORROW, 402u, REAPER_SEMANTIC_NO_ID }
    };
    contract.resources = &borrowed_mut;
    contract.ownership_events = allowed;
    contract.ownership_event_count = sizeof allowed / sizeof allowed[0];
    assert(reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
}

static void region_escape_and_unconsumed_owner_are_rejected(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    ReaperSemanticOwnershipEvent wrong_region[] = {
        { 10u, REAPER_SEMANTIC_BORROW_SHARED, 200u, 2u },
        { 10u, REAPER_SEMANTIC_END_BORROW, 200u, REAPER_SEMANTIC_NO_ID },
        { 10u, REAPER_SEMANTIC_DROP, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID }
    };
    contract.ownership_events = wrong_region;
    contract.ownership_event_count = sizeof wrong_region / sizeof wrong_region[0];
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_REGION);

    ReaperSemanticOwnershipEvent no_consume = {
        10u, REAPER_SEMANTIC_READ, REAPER_SEMANTIC_NO_ID, REAPER_SEMANTIC_NO_ID
    };
    contract.ownership_events = &no_consume;
    contract.ownership_event_count = 1u;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_OWNERSHIP);
}

static void region_cycles_and_duplicate_ids_are_rejected(void) {
    ReaperSemanticContract contract = valid_contract();
    ReaperSemanticError error;
    ReaperSemanticRegion cycle[] = { { 0u, 1u }, { 1u, 0u } };
    contract.regions = cycle;
    contract.region_count = 2u;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_REGION);

    ReaperSemanticRegion duplicate[] = {
        { 0u, REAPER_SEMANTIC_NO_ID }, { 0u, REAPER_SEMANTIC_NO_ID }
    };
    contract.regions = duplicate;
    assert(!reaper_semantic_contract_verify(&contract, NULL, 0u, &error));
    assert(error.code == REAPER_SEMANTIC_ERROR_REGION);
}

int main(void) {
    valid_contract_computes_recursive_effect_closure();
    undeclared_transitive_effect_is_rejected();
    missing_capability_unknown_effect_and_unknown_callee_fail_closed();
    target_abi_and_output_capacity_are_checked();
    module_tables_are_bounded_before_traversal();
    budget_limits_are_inclusive_and_overruns_rejected();
    borrow_exclusivity_and_end_lifetime_are_enforced();
    borrowed_reads_and_writes_require_matching_authority();
    use_after_move_borrowed_move_and_reused_borrow_fail();
    shared_borrowed_resources_cannot_mutate_or_mutably_reborrow();
    region_escape_and_unconsumed_owner_are_rejected();
    region_cycles_and_duplicate_ids_are_rejected();
    puts("semantic obligations v1: 12 groups passed");
    return 0;
}
