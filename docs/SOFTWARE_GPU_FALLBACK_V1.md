# Reaper Software GPU fallback v1

**Policy owner:** Reaper (.rpr)  
**Execution owner:** Pytyliki native C11  
**Evidence inspector:** OPlague

The Reaper module at backend/software_gpu_fallback.rpr admits requests for the Pytyliki CPU software backend. It validates a generation-qualified software-device handle, fixed feature list, caller memory budget, dimensions, operation ceiling and the explicit hardware_accelerated=false declaration.

The route chooser prefers a valid native GPU descriptor. It selects the software backend only when the hardware descriptor is unavailable and the software request passes all bounds. Invalid requests return an unavailable route; no kernel is run from Reaper.

## Request envelope

A software device descriptor is a nine-field record:

~~~text
[reaper.software-gpu/v1, [slot, generation], state, provider,
 max_width, max_height, memory_budget_bytes, features,
 hardware_accelerated]
~~~

A request envelope is:

~~~text
[reaper.software-gpu-request/v1, slot, generation, sequence,
 operation, working_set_bytes, scalar_operations, width, height]
~~~

Supported operation names are vector_add_f32, matrix_multiply_f32, clear_rgba8 and triangle_rgba8. The host adapter must still validate the calling process, buffer ownership, actual pointer capacities, arithmetic overflow, deadline/cancellation policy and current device generation at dispatch time.

## Trust boundary

The .rpr policy is not a GPU driver or compute runtime. It does not provide memory mappings, privileged operations, kernel execution or physical-device control. Pytyliki owns the actual CPU work. OPlague validates an exported report as untrusted local evidence; report validation does not attest publisher identity or runtime integrity.

## Verification

The Reaper conformance fixture imports this module and checks hardware preference, valid software fallback, budget rejection and attempted hardware-acceleration claims. Run it on both supported Reaper interpreters using the repository's game-native-mechanisms test command.
