#include "reaper/typed_ir_v2.h"

#include <stdio.h>
#include <string.h>

#define REAPER_TIR_V2_FUNCTION_FLAGS_ALL \
    ((uint32_t)(REAPER_TIR_V2_FUNCTION_PURE | REAPER_TIR_V2_FUNCTION_ASYNC | \
                REAPER_TIR_V2_FUNCTION_ACTOR | REAPER_TIR_V2_FUNCTION_UNSAFE | \
                REAPER_TIR_V2_FUNCTION_FFI | REAPER_TIR_V2_FUNCTION_NO_PANIC | \
                REAPER_TIR_V2_FUNCTION_REALTIME))

static int reject_v2(
    ReaperTypedIrV2Error *error,
    ReaperTypedIrV2ErrorCode code,
    size_t index,
    const char *message
) {
    if (error != NULL) {
        error->code = code;
        error->item_index = index;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return 0;
}

static const ReaperTypedIrValue *find_base_value(
    const ReaperTypedIrModule *base, uint32_t id
) {
    for (size_t i = 0u; i < base->value_count; ++i) {
        if (base->values[i].id == id) return &base->values[i];
    }
    return NULL;
}

static const ReaperTypedIrBlock *find_base_block(
    const ReaperTypedIrModule *base, uint32_t id
) {
    for (size_t i = 0u; i < base->block_count; ++i) {
        if (base->blocks[i].id == id) return &base->blocks[i];
    }
    return NULL;
}

static const ReaperTypedIrFunction *find_base_function(
    const ReaperTypedIrModule *base, uint32_t id
) {
    for (size_t i = 0u; i < base->function_count; ++i) {
        if (base->functions[i].id == id) return &base->functions[i];
    }
    return NULL;
}

static const ReaperTypedIrV2FunctionContract *find_function_contract(
    const ReaperTypedIrV2Module *module, uint32_t id
) {
    for (size_t i = 0u; i < module->function_count; ++i) {
        if (module->functions[i].function_id == id) return &module->functions[i];
    }
    return NULL;
}

static const ReaperTypedIrV2ValueContract *find_value_contract(
    const ReaperTypedIrV2Module *module, uint32_t id
) {
    for (size_t i = 0u; i < module->value_count; ++i) {
        if (module->values[i].value_id == id) return &module->values[i];
    }
    return NULL;
}

static const ReaperTypedIrType *find_base_type(
    const ReaperTypedIrModule *base, uint32_t id
) {
    for (size_t i = 0u; i < base->type_count; ++i) {
        if (base->types[i].id == id) return &base->types[i];
    }
    return NULL;
}

static int scalar_trivial_type(ReaperTypedIrTypeKind kind) {
    return kind == REAPER_TIR_TYPE_UNIT ||
           kind == REAPER_TIR_TYPE_BOOL ||
           kind == REAPER_TIR_TYPE_I8 || kind == REAPER_TIR_TYPE_U8 ||
           kind == REAPER_TIR_TYPE_I16 || kind == REAPER_TIR_TYPE_U16 ||
           kind == REAPER_TIR_TYPE_I32 || kind == REAPER_TIR_TYPE_U32 ||
           kind == REAPER_TIR_TYPE_I64 || kind == REAPER_TIR_TYPE_U64 ||
           kind == REAPER_TIR_TYPE_F32 || kind == REAPER_TIR_TYPE_F64;
}

static uint64_t capabilities_for_effects(uint64_t effects) {
    uint64_t capabilities = 0u;
    if ((effects & REAPER_TIR_V2_EFFECT_ALLOC) != 0u) capabilities |= REAPER_TIR_V2_CAP_ALLOC;
    if ((effects & REAPER_TIR_V2_EFFECT_PANIC) != 0u) capabilities |= REAPER_TIR_V2_CAP_PANIC;
    if ((effects & REAPER_TIR_V2_EFFECT_IO) != 0u) capabilities |= REAPER_TIR_V2_CAP_IO;
    if ((effects & REAPER_TIR_V2_EFFECT_FS_READ) != 0u) capabilities |= REAPER_TIR_V2_CAP_FS_READ;
    if ((effects & REAPER_TIR_V2_EFFECT_FS_WRITE) != 0u) capabilities |= REAPER_TIR_V2_CAP_FS_WRITE;
    if ((effects & REAPER_TIR_V2_EFFECT_NETWORK) != 0u) capabilities |= REAPER_TIR_V2_CAP_NETWORK;
    if ((effects & REAPER_TIR_V2_EFFECT_PROCESS) != 0u) capabilities |= REAPER_TIR_V2_CAP_PROCESS;
    if ((effects & REAPER_TIR_V2_EFFECT_ENV_READ) != 0u) capabilities |= REAPER_TIR_V2_CAP_ENV_READ;
    if ((effects & REAPER_TIR_V2_EFFECT_CLOCK) != 0u) capabilities |= REAPER_TIR_V2_CAP_CLOCK;
    if ((effects & REAPER_TIR_V2_EFFECT_RANDOM) != 0u) capabilities |= REAPER_TIR_V2_CAP_RANDOM;
    if ((effects & REAPER_TIR_V2_EFFECT_DB_READ) != 0u) capabilities |= REAPER_TIR_V2_CAP_DB_READ;
    if ((effects & REAPER_TIR_V2_EFFECT_DB_WRITE) != 0u) capabilities |= REAPER_TIR_V2_CAP_DB_WRITE;
    if ((effects & REAPER_TIR_V2_EFFECT_UNSAFE) != 0u) capabilities |= REAPER_TIR_V2_CAP_UNSAFE;
    if ((effects & REAPER_TIR_V2_EFFECT_FFI) != 0u) capabilities |= REAPER_TIR_V2_CAP_FFI;
    if ((effects & REAPER_TIR_V2_EFFECT_MMIO) != 0u) capabilities |= REAPER_TIR_V2_CAP_MMIO;
    if ((effects & REAPER_TIR_V2_EFFECT_DMA) != 0u) capabilities |= REAPER_TIR_V2_CAP_DMA;
    if ((effects & (REAPER_TIR_V2_EFFECT_SPAWN | REAPER_TIR_V2_EFFECT_TASK)) != 0u)
        capabilities |= REAPER_TIR_V2_CAP_SCHEDULER;
    if ((effects & REAPER_TIR_V2_EFFECT_MESSAGE) != 0u) capabilities |= REAPER_TIR_V2_CAP_MESSAGE;
    if ((effects & REAPER_TIR_V2_EFFECT_BLOCKING) != 0u) capabilities |= REAPER_TIR_V2_CAP_BLOCKING;
    if ((effects & REAPER_TIR_V2_EFFECT_GPU) != 0u) capabilities |= REAPER_TIR_V2_CAP_GPU;
    return capabilities;
}

static int verify_module_policy(
    const ReaperTypedIrV2Module *module, ReaperTypedIrV2Error *error
) {
    if ((module->permitted_effects & ~REAPER_TIR_V2_EFFECT_ALL) != 0u ||
        (module->granted_capabilities & ~REAPER_TIR_V2_CAP_ALL) != 0u) {
        return reject_v2(error, REAPER_TIR_V2_ERROR_MODULE_POLICY, 0u,
                         "module policy contains unknown effect or capability bits");
    }
    return 1;
}

static int verify_function_contracts(
    const ReaperTypedIrV2Module *module, ReaperTypedIrV2Error *error
) {
    const ReaperTypedIrModule *base = module->base;
    if (module->function_count != base->function_count ||
        (module->function_count != 0u && module->functions == NULL)) {
        return reject_v2(error, REAPER_TIR_V2_ERROR_FUNCTION_CONTRACT, 0u,
                         "v2 function contract count must match the base module");
    }

    for (size_t i = 0u; i < module->function_count; ++i) {
        const ReaperTypedIrV2FunctionContract *contract = &module->functions[i];
        const ReaperTypedIrFunction *function =
            find_base_function(base, contract->function_id);
        const uint64_t effect_capabilities =
            capabilities_for_effects(contract->declared_effects);

        if (function == NULL ||
            (contract->declared_effects & ~REAPER_TIR_V2_EFFECT_ALL) != 0u ||
            (contract->required_capabilities & ~REAPER_TIR_V2_CAP_ALL) != 0u ||
            (contract->flags & ~REAPER_TIR_V2_FUNCTION_FLAGS_ALL) != 0u) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_FUNCTION_CONTRACT, i,
                             "function contract has an unknown function, effect, capability or flag");
        }
        if ((contract->declared_effects & ~module->permitted_effects) != 0u) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_EFFECT, i,
                             "function declares effects not permitted by its module profile");
        }
        if ((contract->required_capabilities & ~module->granted_capabilities) != 0u) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_CAPABILITY, i,
                             "function requires capabilities not granted by its module profile");
        }
        if ((effect_capabilities & ~contract->required_capabilities) != 0u) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_CAPABILITY, i,
                             "function effect set is missing a corresponding capability grant");
        }
        if ((contract->flags & REAPER_TIR_V2_FUNCTION_PURE) != 0u &&
            (contract->declared_effects != 0u ||
             contract->required_capabilities != 0u ||
             (contract->flags & (REAPER_TIR_V2_FUNCTION_ASYNC |
                                 REAPER_TIR_V2_FUNCTION_ACTOR |
                                 REAPER_TIR_V2_FUNCTION_UNSAFE |
                                 REAPER_TIR_V2_FUNCTION_FFI)) != 0u)) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_EFFECT, i,
                             "pure function cannot declare effects, capabilities, async, actor, unsafe or FFI");
        }
        if ((contract->flags & REAPER_TIR_V2_FUNCTION_ASYNC) != 0u &&
            ((contract->declared_effects & REAPER_TIR_V2_EFFECT_TASK) == 0u ||
             (contract->required_capabilities & REAPER_TIR_V2_CAP_SCHEDULER) == 0u)) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_CAPABILITY, i,
                             "async function requires task effect and scheduler capability");
        }
        if ((contract->flags & REAPER_TIR_V2_FUNCTION_ACTOR) != 0u &&
            ((contract->declared_effects & REAPER_TIR_V2_EFFECT_MESSAGE) == 0u ||
             (contract->required_capabilities & REAPER_TIR_V2_CAP_MESSAGE) == 0u)) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_CAPABILITY, i,
                             "actor function requires message effect and message capability");
        }
        if ((contract->flags & REAPER_TIR_V2_FUNCTION_UNSAFE) != 0u &&
            ((contract->declared_effects & REAPER_TIR_V2_EFFECT_UNSAFE) == 0u ||
             (contract->required_capabilities & REAPER_TIR_V2_CAP_UNSAFE) == 0u)) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_CAPABILITY, i,
                             "unsafe function requires unsafe effect and capability");
        }
        if ((contract->flags & REAPER_TIR_V2_FUNCTION_FFI) != 0u &&
            ((contract->declared_effects & REAPER_TIR_V2_EFFECT_FFI) == 0u ||
             (contract->required_capabilities & REAPER_TIR_V2_CAP_FFI) == 0u)) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_CAPABILITY, i,
                             "FFI function requires FFI effect and capability");
        }
        if ((contract->flags & REAPER_TIR_V2_FUNCTION_NO_PANIC) != 0u &&
            (contract->declared_effects & REAPER_TIR_V2_EFFECT_PANIC) != 0u) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_EFFECT, i,
                             "no_panic function cannot declare panic effects");
        }
        if ((contract->flags & REAPER_TIR_V2_FUNCTION_REALTIME) != 0u &&
            (contract->declared_effects &
             (REAPER_TIR_V2_EFFECT_ALLOC | REAPER_TIR_V2_EFFECT_BLOCKING |
              REAPER_TIR_V2_EFFECT_PROCESS | REAPER_TIR_V2_EFFECT_NETWORK |
              REAPER_TIR_V2_EFFECT_DB_READ | REAPER_TIR_V2_EFFECT_DB_WRITE |
              REAPER_TIR_V2_EFFECT_TASK | REAPER_TIR_V2_EFFECT_SPAWN)) != 0u) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_EFFECT, i,
                             "real-time function declares an allocating, blocking or unschedulable effect");
        }

        for (size_t prior = 0u; prior < i; ++prior) {
            if (module->functions[prior].function_id == contract->function_id) {
                return reject_v2(error, REAPER_TIR_V2_ERROR_FUNCTION_CONTRACT, i,
                                 "function contract identifiers must be unique");
            }
        }
    }

    for (size_t i = 0u; i < base->function_count; ++i) {
        if (find_function_contract(module, base->functions[i].id) == NULL) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_FUNCTION_CONTRACT, i,
                             "base function has no v2 function contract");
        }
    }
    return 1;
}

static int verify_value_contracts(
    const ReaperTypedIrV2Module *module, ReaperTypedIrV2Error *error
) {
    const ReaperTypedIrModule *base = module->base;
    if (module->value_count != base->value_count ||
        (module->value_count != 0u && module->values == NULL)) {
        return reject_v2(error, REAPER_TIR_V2_ERROR_VALUE_CONTRACT, 0u,
                         "v2 value contract count must match the base module");
    }

    for (size_t i = 0u; i < module->value_count; ++i) {
        const ReaperTypedIrV2ValueContract *contract = &module->values[i];
        const ReaperTypedIrValue *value = find_base_value(base, contract->value_id);
        const ReaperTypedIrType *type =
            value == NULL ? NULL : find_base_type(base, value->type_id);
        const ReaperTypedIrBlock *block =
            value == NULL ? NULL : find_base_block(base, value->block_id);
        const ReaperTypedIrV2FunctionContract *function_contract =
            block == NULL ? NULL : find_function_contract(module, block->function_id);

        if (value == NULL || type == NULL || block == NULL || function_contract == NULL ||
            (contract->observed_effects & ~REAPER_TIR_V2_EFFECT_ALL) != 0u ||
            (contract->required_capabilities & ~REAPER_TIR_V2_CAP_ALL) != 0u) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_VALUE_CONTRACT, i,
                             "value contract references unknown data or mask bits");
        }
        if ((contract->observed_effects & ~function_contract->declared_effects) != 0u ||
            (contract->observed_effects & ~module->permitted_effects) != 0u) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_EFFECT, i,
                             "value effect is not included in its function and module contracts");
        }
        if ((contract->required_capabilities & ~function_contract->required_capabilities) != 0u ||
            (contract->required_capabilities & ~module->granted_capabilities) != 0u) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_CAPABILITY, i,
                             "value capability requirement is not granted by its function and module");
        }
        if ((capabilities_for_effects(contract->observed_effects) &
             ~contract->required_capabilities) != 0u) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_CAPABILITY, i,
                             "value effect is missing its corresponding capability requirement");
        }

        switch (contract->ownership) {
        case REAPER_TIR_V2_OWNERSHIP_TRIVIAL:
            if (!scalar_trivial_type(type->kind) ||
                contract->region_id != REAPER_TIR_V2_NO_REGION) {
                return reject_v2(error, REAPER_TIR_V2_ERROR_OWNERSHIP, i,
                                 "trivial ownership requires a scalar type and no region");
            }
            break;
        case REAPER_TIR_V2_OWNERSHIP_OWNED:
            if (scalar_trivial_type(type->kind) ||
                contract->region_id == REAPER_TIR_V2_NO_REGION) {
                return reject_v2(error, REAPER_TIR_V2_ERROR_OWNERSHIP, i,
                                 "owned non-scalar values require a non-zero region");
            }
            break;
        case REAPER_TIR_V2_OWNERSHIP_SHARED_BORROW:
        case REAPER_TIR_V2_OWNERSHIP_MUT_BORROW:
            if (scalar_trivial_type(type->kind) ||
                contract->region_id == REAPER_TIR_V2_NO_REGION) {
                return reject_v2(error, REAPER_TIR_V2_ERROR_OWNERSHIP, i,
                                 "borrowed non-scalar values require a non-zero region");
            }
            break;
        case REAPER_TIR_V2_OWNERSHIP_STATIC:
            if (contract->region_id != REAPER_TIR_V2_NO_REGION) {
                return reject_v2(error, REAPER_TIR_V2_ERROR_OWNERSHIP, i,
                                 "static ownership must not name a local region");
            }
            break;
        default:
            return reject_v2(error, REAPER_TIR_V2_ERROR_OWNERSHIP, i,
                             "value has an invalid or unsupported ownership state");
        }

        for (size_t prior = 0u; prior < i; ++prior) {
            if (module->values[prior].value_id == contract->value_id) {
                return reject_v2(error, REAPER_TIR_V2_ERROR_VALUE_CONTRACT, i,
                                 "value contract identifiers must be unique");
            }
        }
    }

    for (size_t i = 0u; i < base->value_count; ++i) {
        if (find_value_contract(module, base->values[i].id) == NULL) {
            return reject_v2(error, REAPER_TIR_V2_ERROR_VALUE_CONTRACT, i,
                             "base SSA value has no v2 value contract");
        }
    }
    return 1;
}

int reaper_typed_ir_v2_verify(
    const ReaperTypedIrV2Module *module, ReaperTypedIrV2Error *error
) {
    ReaperTypedIrError base_error;
    if (error != NULL) memset(error, 0, sizeof(*error));
    if (module == NULL || module->base == NULL) {
        return reject_v2(error, REAPER_TIR_V2_ERROR_BASE_IR, 0u,
                         "v2 module and verified v1 base are required");
    }
    if (module->version != REAPER_TIR_V2_VERSION) {
        return reject_v2(error, REAPER_TIR_V2_ERROR_VERSION, 0u,
                         "unsupported Typed IR v2 version");
    }
    if (!reaper_typed_ir_verify(module->base, &base_error)) {
        return reject_v2(error, REAPER_TIR_V2_ERROR_BASE_IR,
                         base_error.item_index, base_error.message);
    }
    if (!verify_module_policy(module, error)) return 0;
    if (!verify_function_contracts(module, error)) return 0;
    if (!verify_value_contracts(module, error)) return 0;
    return 1;
}

const char *reaper_typed_ir_v2_error_name(ReaperTypedIrV2ErrorCode code) {
    switch (code) {
    case REAPER_TIR_V2_ERROR_NONE: return "none";
    case REAPER_TIR_V2_ERROR_VERSION: return "version";
    case REAPER_TIR_V2_ERROR_BASE_IR: return "base_ir";
    case REAPER_TIR_V2_ERROR_MODULE_POLICY: return "module_policy";
    case REAPER_TIR_V2_ERROR_VALUE_CONTRACT: return "value_contract";
    case REAPER_TIR_V2_ERROR_FUNCTION_CONTRACT: return "function_contract";
    case REAPER_TIR_V2_ERROR_EFFECT: return "effect";
    case REAPER_TIR_V2_ERROR_CAPABILITY: return "capability";
    case REAPER_TIR_V2_ERROR_OWNERSHIP: return "ownership";
    default: return "unknown";
    }
}

const char *reaper_typed_ir_v2_ownership_name(ReaperTypedIrV2Ownership ownership) {
    switch (ownership) {
    case REAPER_TIR_V2_OWNERSHIP_TRIVIAL: return "trivial";
    case REAPER_TIR_V2_OWNERSHIP_OWNED: return "owned";
    case REAPER_TIR_V2_OWNERSHIP_SHARED_BORROW: return "shared_borrow";
    case REAPER_TIR_V2_OWNERSHIP_MUT_BORROW: return "mut_borrow";
    case REAPER_TIR_V2_OWNERSHIP_STATIC: return "static";
    default: return "invalid";
    }
}
