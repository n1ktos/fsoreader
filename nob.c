#define NOB_IMPLEMENTATION
#include <nob.h>

int main(int argc, char **argv) {
    NOB_GO_REBUILD_URSELF(argc, argv);

    const char *sources[] = {
        "main.c",
        "fso.c",
        "parser.c",
        "tokenizer.c",
        "fso.h"
    };

    int rebuild = nob_needs_rebuild("program.exe", sources, NOB_ARRAY_LEN(sources));

    if (rebuild < 0) return 1;

    if (rebuild) {
        Nob_Cmd cmd = {0};
        nob_cmd_append(&cmd, "gcc");
        nob_cmd_append(&cmd, "-Wall", "-Wextra");
        nob_cmd_append(&cmd, "main.c", "fso.c", "parser.c", "tokenizer.c", "debug.c");
        nob_cmd_append(&cmd, "-o", "program.exe");

        if (!nob_cmd_run(&cmd)) return 1;
    }

    Nob_Cmd cmd = {0};
    nob_cmd_append(&cmd, "program.exe");
    if(argc <= 1) nob_cmd_append(&cmd, "test.fso");

    for (int i = 1; i < argc; i++) {
        nob_cmd_append(&cmd, argv[i]);
    }

    return nob_cmd_run(&cmd) ? 0 : 1;
}
