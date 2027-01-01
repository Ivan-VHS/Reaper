#ifndef REAPER_ECOSYSTEM_PROVIDER_HOST_H
#define REAPER_ECOSYSTEM_PROVIDER_HOST_H

/*
 * Reaper-internal bridge from portfolio provider dispatch to the existing
 * host capability grant model. Peer SDKs should include ecosystem_provider.h
 * only; this header deliberately exposes Reaper host-runtime types.
 */

#include "reaper/ecosystem_provider.h"
#include "reaper/host_gateway.h"

#ifdef __cplusplus
extern "C" {
#endif

ReaperEcosystemStatus rpr_ecosystem_invoke_with_host_grant_v1(
    const ReaperEcosystemRegistryV1 *registry,
    const char *repository_id,
    const ReaperEcosystemRequestV1 *request,
    const ReaperHostGatewayGrantV1 *host_grant,
    ReaperEcosystemResponseV1 *response
);

ReaperEcosystemStatus rpr_ecosystem_invoke_capability_with_host_grant_v1(
    const ReaperEcosystemRegistryV1 *registry,
    const ReaperEcosystemRequestV1 *request,
    const ReaperHostGatewayGrantV1 *host_grant,
    ReaperEcosystemResponseV1 *response
);

#ifdef __cplusplus
}
#endif

#endif /* REAPER_ECOSYSTEM_PROVIDER_HOST_H */
