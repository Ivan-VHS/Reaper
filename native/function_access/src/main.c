#include "ivh/function_access.h"

#include <stdio.h>
#include <string.h>

static void print_item(const fa_item *item)
{
    printf("%-22s %-12s %-8s %s\n",
           item->id,
           fa_status_name(item->status),
           fa_route_name(item->route),
           item->name);
}

static void print_usage(const char *program)
{
    printf("Function Access · native C registry\n");
    printf("Usage:\n");
    printf("  %s list\n", program);
    printf("  %s search <text>\n", program);
    printf("  %s show <id>\n", program);
    printf("  %s check\n", program);
    printf("\nThis tool exposes verified routes and maturity. It does not pretend\n");
    printf("to execute a backend whose C action adapter has not been connected.\n");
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
        return 0;
    }

    if (strcmp(argv[1], "list") == 0) {
        printf("%-22s %-12s %-8s %s\n", "ID", "STATUS", "ROUTE", "NAME");
        for (index = 0u; index < count; ++index) {
            print_item(&items[index]);
        }
        printf("\n%zu entries\n", count);
        return 0;
    }

    if (strcmp(argv[1], "search") == 0 && argc >= 3) {
        const fa_item *matches[256];
        const size_t found = fa_registry_find_matches(argv[2], matches, 256u);
        const size_t shown = found < 256u ? found : 256u;
        for (index = 0u; index < shown; ++index) {
            print_item(matches[index]);
        }
        printf("%zu match(es)\n", found);
        return found == 0u ? 1 : 0;
    }

    if (strcmp(argv[1], "show") == 0 && argc == 3) {
        const fa_item *item = fa_registry_find(argv[2]);
        if (item == NULL) {
            fprintf(stderr, "Unknown function id: %s\n", argv[2]);
            return 1;
        }
        printf("ID:         %s\n", item->id);
        printf("Name:       %s\n", item->name);
        printf("Area:       %s\n", item->area);
        printf("Status:     %s\n", fa_status_name(item->status));
        printf("Route:      %s\n", fa_route_name(item->route));
        printf("Entry:      %s\n", item->entry_point);
        printf("Boundary:   %s\n", item->boundary);
        return 0;
    }

    print_usage(argv[0]);
    return 2;
}
