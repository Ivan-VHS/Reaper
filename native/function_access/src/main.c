#include "ivh/function_access.h"

#include <stdio.h>
#include <string.h>

#define FA_OUTPUT_CAPACITY 16384u
#define FA_REQUEST_CAPACITY 4096u
#define FA_MATCH_CAPACITY 512u

static void print_item(const fa_item *item)
{
    printf("%-24s %-12s %-8s %-8s %s\n",
           item->id,
           fa_status_name(item->status),
           fa_route_name(item->route),
           fa_registry_action_available(item->id) ? "RUN" : "INFO",
           item->name);
}

static void print_usage(const char *program)
{
    printf("Function Access // Native C11\n");
    printf("Usage:\n");
    printf("  %s list\n", program);
    printf("  %s search <text>\n", program);
    printf("  %s show <id>\n", program);
    printf("  %s run <id> [request]\n", program);
    printf("  %s check\n", program);
    printf("\nRUN invokes a connected C backend only. INFO entries remain visible\n");
    printf("but are not represented as executable actions.\n");
}

static int join_request(int argc, char **argv, int first, char *output, size_t capacity)
{
    int index;
    size_t used = 0u;

    if (capacity == 0u) {
        return 0;
    }
    output[0] = '\0';
    for (index = first; index < argc; ++index) {
        const size_t length = strlen(argv[index]);
        const size_t separator = used == 0u ? 0u : 1u;
        if (length > capacity - used - 1u ||
            separator > capacity - used - 1u - length) {
            return 0;
        }
        if (separator != 0u) {
            output[used++] = ' ';
        }
        memcpy(output + used, argv[index], length);
        used += length;
        output[used] = '\0';
    }
    return 1;
}

int main(int argc, char **argv)
{
    size_t count;
    size_t index;
    const fa_item *items = fa_registry_items(&count);

    if (!fa_registry_validate()) {
        fputs("Function registry is invalid.\n", stderr);
        return 2;
    }
    if (argc < 2) {
        print_usage(argv[0]);
        return 0;
    }
    if (strcmp(argv[1], "check") == 0) {
        printf("registry: valid; entries: %zu\n", count);
        for (index = 0u; index < count; ++index) {
            if (fa_registry_action_available(items[index].id)) {
                printf("action: %s\n", items[index].id);
            }
        }
        return 0;
    }
    if (strcmp(argv[1], "list") == 0) {
        printf("%-24s %-12s %-8s %-8s %s\n", "ID", "STATUS", "ROUTE", "ACTION", "NAME");
        for (index = 0u; index < count; ++index) {
            print_item(&items[index]);
        }
        printf("\n%zu entries\n", count);
        return 0;
    }
    if (strcmp(argv[1], "search") == 0 && argc >= 3) {
        char query[FA_REQUEST_CAPACITY];
        const fa_item *matches[FA_MATCH_CAPACITY];
        size_t found;
        size_t shown;

        if (!join_request(argc, argv, 2, query, sizeof(query))) {
            fputs("Search query exceeds the native input limit.\\n", stderr);
            return 2;
        }
        found = fa_registry_find_matches(query, matches, FA_MATCH_CAPACITY);
        shown = found < FA_MATCH_CAPACITY ? found : FA_MATCH_CAPACITY;
        for (index = 0u; index < shown; ++index) {
            print_item(matches[index]);
        }
        printf("%zu match(es)\\n", found);
        return found == 0u ? 1 : 0;
    }
    if (strcmp(argv[1], "show") == 0 && argc == 3) {
        const fa_item *item = fa_registry_find(argv[2]);
        if (item == NULL) {
            fprintf(stderr, "Unknown function ID: %s\n", argv[2]);
            return 1;
        }
        printf("ID:         %s\n", item->id);
        printf("Name:       %s\n", item->name);
        printf("Area:       %s\n", item->area);
        printf("Status:     %s\n", fa_status_name(item->status));
        printf("Route:      %s\n", fa_route_name(item->route));
        printf("Action:     %s\n", fa_registry_action_available(item->id) ? "connected" : "not connected");
        printf("Entry:      %s\n", item->entry_point);
        printf("Boundary:   %s\n", item->boundary);
        return 0;
    }
    if (strcmp(argv[1], "run") == 0 && argc >= 3) {
        char request[FA_REQUEST_CAPACITY];
        char output[FA_OUTPUT_CAPACITY];
        fa_action_result result;
        if (!join_request(argc, argv, 3, request, sizeof(request))) {
            fputs("Request exceeds the native action input limit.\n", stderr);
            return 2;
        }
        result = fa_registry_execute(argv[2], request, output, sizeof(output));
        printf("[%s] %s\n", fa_action_result_name(result), output);
        return result == FA_ACTION_OK ? 0 : 1;
    }

    print_usage(argv[0]);
    return 2;
}
