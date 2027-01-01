#include "audit.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PATH_LIMIT 4096u
#define FILE_LIMIT (8u * 1024u * 1024u)
static void usage(void) {
    puts("Reaper Native Python Exit Audit v1\n"
         "Usage: git ls-files -z | reaper-python-exit-audit [--root DIR] [--strict]\n"
         "       reaper-python-exit-audit --self-test\n"
         "Reads NUL-delimited tracked paths. Does not invoke Python.");
}
static int safe_path(const char *p) {
    const char *part = p;
    if (!p || !*p || *p == '/' || *p == '\\' || (p[1] == ':' && p[0])) return 0;
    for (const char *q = p;; ++q) {
        if (*q == '/' || *q == '\\' || !*q) {
            if ((size_t)(q - part) == 2 && part[0] == '.' && part[1] == '.') return 0;
            if (!*q) break;
            part = q + 1;
        }
    }
    return 1;
}
static unsigned scan_file(const char *root, const char *rel, int *unreadable) {
    char full[PATH_LIMIT * 2u + 2u];
    char *text;
    long length;
    size_t got;
    FILE *f;
    unsigned flags = reaper_python_exit_path_flags(rel);
    int n = snprintf(full, sizeof(full), "%s/%s", root, rel);
    if (n < 0 || (size_t)n >= sizeof(full)) { *unreadable = 1; return flags; }
    f = fopen(full, "rb");
    if (!f) { if (!flags) *unreadable = 1; return flags; }
    if (fseek(f, 0, SEEK_END) || (length = ftell(f)) < 0 || (unsigned long)length > FILE_LIMIT || fseek(f, 0, SEEK_SET)) {
        fclose(f); *unreadable = 1; return flags;
    }
    text = malloc((size_t)length + 1u);
    if (!text) { fclose(f); *unreadable = 1; return flags; }
    got = fread(text, 1, (size_t)length, f);
    if (got != (size_t)length || ferror(f)) *unreadable = 1;
    else { text[got] = '\0'; flags |= reaper_python_exit_text_flags(rel, text); }
    free(text);
    fclose(f);
    return flags;
}
static void print_flags(unsigned f) {
    int sep = 0;
#define OUT(bit, name) do { if (f & (bit)) { printf("%s%s", sep ? "," : "", name); sep = 1; } } while (0)
    OUT(REAPER_PY_EXIT_SOURCE, "source"); OUT(REAPER_PY_EXIT_METADATA, "metadata");
    OUT(REAPER_PY_EXIT_CI, "ci"); OUT(REAPER_PY_EXIT_BUILD, "build"); OUT(REAPER_PY_EXIT_BUNDLE, "bundle");
#undef OUT
}
int main(int argc, char **argv) {
    const char *root = ".";
    int strict = 0, unreadable = 0, rejected = 0;
    size_t tracked = 0, hits = 0, sources = 0, metadata = 0, ci = 0, build = 0, bundle = 0;
    char path[PATH_LIMIT];
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0) {
        int rc = reaper_python_exit_self_test();
        puts(rc ? "REAPER_PYTHON_EXIT_AUDIT_SELF_TEST:FAIL" : "REAPER_PYTHON_EXIT_AUDIT_SELF_TEST:PASS");
        return rc ? 1 : 0;
    }
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) { usage(); return 0; }
        if (!strcmp(argv[i], "--strict")) strict = 1;
        else if (!strcmp(argv[i], "--root") && i + 1 < argc) root = argv[++i];
        else { usage(); return 2; }
    }
    puts("Reaper Python-exit audit v1");
    for (;;) {
        size_t used = 0;
        int ch, overlong = 0;
        while ((ch = getchar()) != EOF && ch != 0) {
            if (used + 1 < sizeof(path)) path[used++] = (char)ch;
            else overlong = 1;
        }
        if (ch == EOF && used == 0 && !overlong) break;
        path[used] = '\0';
        ++tracked;
        if (overlong || !safe_path(path)) { fprintf(stderr, "rejected unsafe/overlong path\n"); rejected = 1; if (ch == EOF) break; continue; }
        unsigned f = scan_file(root, path, &unreadable);
        if (f) {
            ++hits;
            if (f & REAPER_PY_EXIT_SOURCE) ++sources;
            if (f & REAPER_PY_EXIT_METADATA) ++metadata;
            if (f & REAPER_PY_EXIT_CI) ++ci;
            if (f & REAPER_PY_EXIT_BUILD) ++build;
            if (f & REAPER_PY_EXIT_BUNDLE) ++bundle;
            printf("BLOCKER\t"); print_flags(f); printf("\t%s\n", path);
        }
        if (ch == EOF) break;
    }
    printf("SUMMARY tracked=%lu findings=%lu source=%lu metadata=%lu ci=%lu build=%lu bundle=%lu unreadable=%s\n",
        (unsigned long)tracked, (unsigned long)hits, (unsigned long)sources, (unsigned long)metadata,
        (unsigned long)ci, (unsigned long)build, (unsigned long)bundle, unreadable ? "yes" : "no");
    if (ferror(stdin) || rejected) return 2;
    return strict && (hits || unreadable) ? 1 : 0;
}
