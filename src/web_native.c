/* Native Reaper web runtime.
 * Ordered implementation fragments remain one C17 translation unit so its
 * private ABI and helpers cannot leak into public headers.
 */
#include "web_native_parts/01_platform_http_response.inc"
#include "web_native_parts/02_database_sessions_cookie.inc"
#include "web_native_parts/03_router_dispatch_http_helpers.inc"
#include "web_native_parts/04_server_lifecycle.inc"
