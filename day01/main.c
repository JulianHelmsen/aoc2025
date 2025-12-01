#include <sview.h>
#include <errno.h>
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

    int dial = 50;
    int pwd = 0;
    int pwd2 = 0;
    while((len = getline(&line, &n, stdin)) != -1) {
        if(line[len - 1] == '\n')
            line[--len] = '\0';

        sview l = sview_create(line, len);

        if(l.len == 0)
            continue;

        const char d = l.data[0];
        l = sview_chop_left(l, 1);
        const int count = sview_to_i(l);
        if(errno != 0) {
            perror("sview_to_i");
            exit(1);
        }


        int rest = count;
        if(d == 'L') {
            if(dial <= rest && dial != 0) {
                pwd2 += 1;
                rest -= dial;
            }
            pwd2 += rest / 100;
            dial = (dial + count * 100 - count) % 100;

        }else if(d == 'R') {
            if(dial + rest >= 100 && dial != 0) {
                pwd2 += 1;
                rest -= (100 - dial);
            }
            pwd2 += rest / 100;

            dial = (dial + count) % 100;
        }else{
            printf("Invalid char\n");
            exit(1);
        }

        if(dial == 0) {
            pwd += 1;
        }

    }
    printf("task 1: %d\n", pwd);
    printf("task 2: %d\n", pwd2);

    free(line);
    return 0;
}

