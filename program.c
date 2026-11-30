#include <stdio.h>
#include <string.h>

static void print_usage(const char *program_name) {
    printf("Usage: %s [name]\n", program_name);
    puts("Print a greeting from a C program compiled with mdcompiler.");
    puts("");
    puts("Examples:");
    printf("  mdcompiler run %s\n", program_name);
    printf("  mdcompiler run %s -- Ada\n", program_name);
}

int main(int argc, char *argv[]) {
    const char *name = "mdcompiler";

    if (argc > 2) {
        fprintf(stderr, "Error: expected at most one name argument.\n");
        print_usage(argv[0]);
        return 2;
    }

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        print_usage(argv[0]);
        return 0;
    }

    if (argc == 2) {
        name = argv[1];
    }

    printf("Hello, %s! This C program was compiled successfully.\n", name);
    return 0;
}
