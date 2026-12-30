#if defined(_WIN32)
#define REAPER_TEST_EXPORT __declspec(dllexport)
#else
#define REAPER_TEST_EXPORT __attribute__((visibility("default")))
#endif

REAPER_TEST_EXPORT int reaper_test_native_module_api(void) {
    return 73;
}
