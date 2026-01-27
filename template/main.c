#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <sview.h>
#include <da.h>
#include <hashmap.h>
#include <arena.h>
#include <macros.h>
#include <queue.h>
#include <minheap.h>
#include <mview.h>
#include <string_builder.h>
#include <file.h>
#include <flag.h>


int main(const int argc, const char** argv) {
    UNUSED(argc);
    UNUSED(argv);

    char* line = NULL;
    ssize_t len;
    size_t n = 0;
    while((len = getline(&line, &n, stdin)) != -1) {
        if(line[len - 1] == '\n')
            line[--len] = '\0';

        sview l = sview_create(line, len);

        if(l.len == 0)
            continue;

        // TODO: handle line
        printf("%.*s\n", (int) l.len, l.data);
    }

    free(line);
    return 0;
}

