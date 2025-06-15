#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>

#include <readline/readline.h>
#include <readline/history.h>
#include <getopt.h>

#include "da.h"
#include "calc.h"

static void report_error(
    size_t line, size_t column, const char* msg,
    size_t prompt_len, bool interactive
) {
    if (!interactive) {
        fprintf(stderr, "error at %zu:%zu: ", line, column);
        fputs(msg, stderr);
        fputc('\n', stderr);
        exit(EXIT_FAILURE);
    }
    for (size_t i = 0; i < column + prompt_len - 1; i++) fputc(' ', stdout);
    fputs("^\n", stdout);
    fputs(msg, stdout);
    fputc('\n', stdout);
}

static char* my_strdup(char* str) {
    size_t len = strlen(str);
    char* result = malloc((len + 1) * sizeof(char));
    memcpy(result, str, (len+1)*sizeof(char));
    return result;
}

static char* my_readline(const char* prompt, bool interactive) {
    if (interactive) {
        return readline(prompt);
    } else {
        struct {
            char* items;
            size_t len;
            size_t cap;
        } line = {0};
        int c;
        while (c = fgetc(stdin), c != '\n' && c != EOF) {
            da_append(&line, c);
        }
        if (line.len == 0 && c == EOF) {
            return NULL;
        } else {
            da_append(&line, '\0');
            return line.items;
        }
    }
}

static void print_usage(FILE* out, const char* exec_name) {
    fprintf(out, "Usage: %s [OPTION]...\n", exec_name);
    fprintf(out, "Options:\n");
    fprintf(out, "  -h, --help           show usage\n");
    fprintf(out, "  -i, --interactive    run in interactive mode\n");
    fprintf(out, "  -s, --script         run in script mode\n");
    fprintf(out, "  -p, --prompt PROMPT  set a custom prompt for interactive mode\n");
}

int main(int argc, char* argv[]) {
    int status = EXIT_SUCCESS;

    const char* exec_name = argv[0];

    int interactive = isatty(STDIN_FILENO) && isatty(STDOUT_FILENO);

    struct option long_options[] = {
        {.name = "help", .has_arg = no_argument, .flag = NULL, .val = 'h'},
        {.name = "interactive", .has_arg = no_argument, .flag = NULL, .val = 'i'},
        {.name = "script", .has_arg = no_argument, .flag = NULL, .val = 's'},
        {.name = "prompt", .has_arg = required_argument, .flag = NULL, .val = 'p'},
    };

    char* prompt = my_strdup("> ");
    for (int o; o = getopt_long(argc, argv, "hisp:", long_options, NULL), o != -1;) {
        switch (o) {
            case 'h': {
                print_usage(stdout, exec_name);
                goto cleanup;
            } break;
            case 'i': {
                interactive = true;
            } break;
            case 's': {
                interactive = false;
            } break;
            case 'p': {
                free(prompt);
                prompt = my_strdup(optarg);
            } break;
            case '?': {
                print_usage(stderr, exec_name);
                status = EXIT_FAILURE;
                goto cleanup;
            } break;
            default: {
                assert(!"unreachable"); abort();
            } break;
        }
    }
    
    if (optind != argc) {
        fprintf(stderr, "%s: unexpected positional arguments\n", exec_name);
        print_usage(stderr, exec_name);
        status = EXIT_FAILURE;
        goto cleanup;
    }

    size_t prompt_len = strlen(prompt);

    struct calc_state st = {0};
    size_t line_number = 0;
    for (char* line; line = my_readline(prompt, interactive), line != NULL; line_number++) {
        if (line[0] != '\0') {
            struct calc_result result = calc(&st, line);
            if (result.kind == CALC_ERROR) {
                report_error(
                    line_number + 1, result.error_pos + 1, result.error_msg,
                    prompt_len, interactive
                );
            } else {
                if (interactive) {
                    printf("$%zu = %.15g\n", st.history.len, result.value);
                } else {
                    printf("%.15g\n", result.value);
                }
                da_append(&st.history, result.value);
            }
            add_history(line);
        }
        free(line);
    }
    da_free(&st.history);

    cleanup:
    free(prompt);

    return status;
}
