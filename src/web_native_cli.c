#include "reaper/web_native.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
typedef HMODULE WebModule;
#define web_module_open(path) LoadLibraryA(path)
#define web_module_symbol(module, name) GetProcAddress(module, name)
#define web_module_close(module) FreeLibrary(module)
#else
#include <dlfcn.h>
typedef void *WebModule;
static WebModule web_module_open(const char *path) { return dlopen(path, RTLD_NOW | RTLD_LOCAL); }
static void *web_module_symbol(WebModule module, const char *name) { return dlsym(module, name); }
static void web_module_close(WebModule module) { (void)dlclose(module); }
#endif

static volatile sig_atomic_t stop_requested = 0;

static void request_stop(int signal_number) {
    (void)signal_number;
    stop_requested = 1;
}

static void usage(FILE *stream) {
    (void)fprintf(stream,
        "Reaper native web host %s\n"
        "Usage: reaper-web-native --app FILE --database FILE [options]\n\n"
        "  --app FILE                 Application module (.dll/.so/.dylib)\n"
        "  --database FILE            Persistent SQLite database path\n"
        "  --bind IPv4                Numeric bind address (default 127.0.0.1)\n"
        "  --port PORT                TCP port (default 8080; 0 selects an ephemeral port)\n"
        "  --workers COUNT            Maximum concurrent connections (default 8)\n"
        "  --max-body BYTES           Maximum request body (default 1048576)\n"
        "  --max-response BYTES       Maximum response body (default 4194304)\n"
        "  --token-env NAME           Environment variable for route bearer tokens\n"
        "  --trusted-proxy-cidr CIDR  Peer allowlist required for non-loopback binds\n"
        "  --cookie-secure            Add Secure to session cookies (TLS proxy required)\n"
        "  --version                  Print native ABI/runtime version\n"
        "  --help                     Show this help\n",
        reaper_web_native_version());
}

static int parse_unsigned(const char *text, unsigned long maximum, unsigned long *value) {
    char *end = NULL;
    unsigned long parsed;
    if (text == NULL || text[0] == '\0' || value == NULL) return 0;
    errno = 0;
    parsed = strtoul(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || parsed > maximum) return 0;
    *value = parsed;
    return 1;
}

int main(int argc, char **argv) {
    const char *app_path = NULL;
    const char *database_path = NULL;
    const char *bind_address = "127.0.0.1";
    const char *token_env = "REAPER_WEB_BEARER_TOKEN";
    const char *trusted_proxy_cidr = NULL;
    const char *bearer_token;
    unsigned long number;
    ReaperWebNativeConfig config;
    ReaperWebNativeServer *server = NULL;
    const ReaperWebNativeApp *application;
    ReaperWebNativeGetApp get_application;
    WebModule module = NULL;
    char error_message[512];
    ReaperWebNativeStatus status;
    int index;

    memset(&config, 0, sizeof(config));
    config.bind_address = bind_address;
    config.port = 8080u;
    config.max_workers = REAPER_WEB_NATIVE_DEFAULT_WORKERS;
    config.max_body_bytes = REAPER_WEB_NATIVE_DEFAULT_BODY_BYTES;
    config.max_response_bytes = REAPER_WEB_NATIVE_DEFAULT_RESPONSE_BYTES;
    config.idle_timeout_seconds = 15u;

    for (index = 1; index < argc; ++index) {
        const char *option = argv[index];
        const char *value;
        if (strcmp(option, "--help") == 0) { usage(stdout); return 0; }
        if (strcmp(option, "--version") == 0) {
            (void)printf("Reaper Web Native %s (ABI %u)\n", reaper_web_native_version(), reaper_web_native_abi_version());
            return 0;
        }
        if (strcmp(option, "--cookie-secure") == 0) {
            config.cookie_secure = 1;
            continue;
        }
        value = index + 1 < argc ? argv[index + 1] : NULL;
        if (value == NULL || strncmp(option, "--", 2u) != 0) {
            (void)fprintf(stderr, "invalid or incomplete option: %s\n", option);
            usage(stderr);
            return 2;
        }
        if (strcmp(option, "--app") == 0) app_path = value;
        else if (strcmp(option, "--database") == 0) database_path = value;
        else if (strcmp(option, "--bind") == 0) bind_address = value;
        else if (strcmp(option, "--token-env") == 0) token_env = value;
        else if (strcmp(option, "--trusted-proxy-cidr") == 0) trusted_proxy_cidr = value;
        else if (strcmp(option, "--port") == 0) {
            if (!parse_unsigned(value, 65535ul, &number)) { (void)fprintf(stderr, "invalid --port\n"); return 2; }
            config.port = (uint16_t)number;
        } else if (strcmp(option, "--workers") == 0) {
            if (!parse_unsigned(value, 256ul, &number) || number == 0ul) { (void)fprintf(stderr, "invalid --workers\n"); return 2; }
            config.max_workers = (unsigned int)number;
        } else if (strcmp(option, "--max-body") == 0) {
            if (!parse_unsigned(value, 16ul * 1024ul * 1024ul, &number) || number == 0ul) { (void)fprintf(stderr, "invalid --max-body\n"); return 2; }
            config.max_body_bytes = (size_t)number;
        } else if (strcmp(option, "--max-response") == 0) {
            if (!parse_unsigned(value, 16ul * 1024ul * 1024ul, &number) || number == 0ul) { (void)fprintf(stderr, "invalid --max-response\n"); return 2; }
            config.max_response_bytes = (size_t)number;
        } else {
            (void)fprintf(stderr, "unknown option: %s\n", option);
            return 2;
        }
        ++index;
    }
    if (app_path == NULL || database_path == NULL) {
        (void)fprintf(stderr, "--app and --database are required\n");
        usage(stderr);
        return 2;
    }
    config.bind_address = bind_address;
    config.database_path = database_path;
    config.trusted_proxy_cidr = trusted_proxy_cidr;
    bearer_token = token_env != NULL ? getenv(token_env) : NULL;
    config.bearer_token = bearer_token;

    module = web_module_open(app_path);
    if (module == NULL) {
#ifndef _WIN32
        (void)fprintf(stderr, "cannot load application module '%s': %s\n", app_path, dlerror());
#else
        (void)fprintf(stderr, "cannot load application module '%s' (Windows error %lu)\n", app_path, (unsigned long)GetLastError());
#endif
        return 1;
    }
#ifdef _WIN32
    get_application = (ReaperWebNativeGetApp)web_module_symbol(module, "reaper_web_native_app_v1");
#else
    {
        void *symbol = web_module_symbol(module, "reaper_web_native_app_v1");
        memcpy(&get_application, &symbol, sizeof(get_application));
    }
#endif
    if (get_application == NULL) {
        (void)fprintf(stderr, "application module does not export reaper_web_native_app_v1\n");
        web_module_close(module);
        return 1;
    }
    application = get_application();
    error_message[0] = '\0';
    status = reaper_web_native_server_open(&config, application, &server, error_message, sizeof(error_message));
    if (status != REAPER_WEB_NATIVE_OK) {
        (void)fprintf(stderr, "native web startup failed: %s (status %d)\n", error_message, (int)status);
        web_module_close(module);
        return 1;
    }
    (void)signal(SIGINT, request_stop);
    (void)signal(SIGTERM, request_stop);
    (void)printf("Reaper Web Native %s | app=%s | http://%s:%u | workers=%u\n",
                 reaper_web_native_version(), application->name, bind_address,
                 (unsigned int)reaper_web_native_server_port(server), config.max_workers);
    (void)fflush(stdout);
    error_message[0] = '\0';
    status = reaper_web_native_server_run(server, (const volatile int *)&stop_requested,
                                          error_message, sizeof(error_message));
    if (status != REAPER_WEB_NATIVE_OK) {
        (void)fprintf(stderr, "native web server stopped with an error: %s\n", error_message);
    }
    reaper_web_native_server_close(&server);
    web_module_close(module);
    return status == REAPER_WEB_NATIVE_OK ? 0 : 1;
}
