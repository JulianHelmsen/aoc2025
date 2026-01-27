#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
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
#include <file.h>
#include <flag.h>

#define MAX_LENGTH 4096

struct rule {
    int from;
    int to[10];
    size_t len;
};





struct rules {
    struct rule* items;
    size_t size;
    size_t capacity;
};

void parse_elem(int* dst, sview* psrc) {
    sview src = *psrc;
    assert(src.len > 0);

    if(src.len == 1 || isupper(src.data[1])) {
        *dst = src.data[0];
        *psrc = sview_chop_left(src, 1);
    }else{
        *dst = src.data[0] + 256 * src.data[1];
        *psrc = sview_chop_left(src, 2);
    }
}


bool append_rule(struct rules* rules, sview rule_string) {
    UNUSED(rules);
    sview lhs, rhs;
    if(!sview_split(rule_string, sview_create_lit("=>"), &lhs, &rhs)) {
        return false;
    }

    lhs = sview_trim(lhs);
    rhs = sview_trim(rhs);

    struct rule r = { 0 };
    parse_elem(&r.from, &lhs);
    size_t idx = 0;
    while(rhs.len > 0) {
        parse_elem(&r.to[idx++], &rhs);
    }

    r.len = idx;

    da_append(rules, r);
    return true;
}

struct compound {
    int elements[MAX_LENGTH];
    size_t size;
};

struct compounds {
    struct compound* items;
    size_t size;
    size_t capacity;
};


bool append_unique(struct compounds* c, struct compound* derived) {
    for(size_t i = 0; i < c->size; ++i) {
        struct compound* cmp = &c->items[i];
        if(cmp->size == derived->size) {
            if(memcmp(cmp->elements, derived->elements, sizeof(int) * derived->size) == 0)
                return false;
        }
    }

    da_append(c, *derived);
    return true;
}


bool compound_replace_nth(struct compound* dst, struct rule* r, size_t occur) {
    for(size_t i = 0; i < dst->size; ++i) {
        if(dst->elements[i] == r->from) {
            if(occur == 0) {
                assert(dst->size - 1 + r->len <= MAX_LENGTH);
                memmove(&dst->elements[i + r->len], &dst->elements[i + 1], (dst->size - i) * sizeof(int));
                dst->size = dst->size - 1 + r->len;
                memcpy(&dst->elements[i], r->to, r->len * sizeof(int));
                return true;
            }
            occur -= 1;
        }
    }
    return false;
}

void print_element(FILE* f, int elem) {
    if(elem > 0xFFFF) {
        fprintf(f, "$%d", elem - 256*256);
    }else if(elem > 256) {
        int c1 = elem % 256;
        int c2 = elem / 256;
        fprintf(f, "%c%c", c1, c2);
    }else{
        fprintf(f, "%c", elem);
    }

}

void print_rule(FILE* file, const struct rule* r) {
    print_element(file, r->from);
    fprintf(file, " -> ");
    for(size_t i = 0; i < r->len; ++i) {
        print_element(file, r->to[i]);
    }
}

void print_compound(FILE* file, const struct compound* comp) {
    for(size_t i = 0; i < comp->size; ++i) {
        print_element(file, comp->elements[i]);
    }
}

int task1(struct compound compound, const struct rule* rules, size_t nrules) {

    struct compounds result_list = { 0 };

    for(size_t i = 0; i < nrules; ++i) {
        struct rule r = rules[i];

        size_t ith = 0;
        while(ith < compound.size) {
            struct compound derived = compound;
            if(!compound_replace_nth(&derived, &r, ith++)) {
                break;
            }
            append_unique(&result_list, &derived);
        }

    }

    size_t len = result_list.size;
    da_free(&result_list);
    return len;
}

void insert_normalized(struct rules* dst, const struct rule* r) {
    static int alloc_element = 256 * 256;
    if(r->len <= 2) {
        da_append(dst, *r);
        return;
    }
    // A -> BCDE
    // ----------
    // A -> B1
    // 1 -> C2
    // 2 -> DE
    int curr_from = r->from;
    for(size_t i = 0; i + 2 < r->len; ++i) {
        int next = alloc_element++;
        struct rule nr = {
            .from = curr_from,
            .to = {r->to[i], next},
            .len = 2,
        };
        curr_from = next;
        da_append(dst, nr);
    }
    struct rule nr = {
        .from = curr_from,
        .to = {r->to[r->len - 2], r->to[r->len - 1]},
        .len = 2,
    };
    da_append(dst, nr);

}

struct rules normalize_cfg(struct rules rules) {
    struct rules result = { 0 };
    for(size_t i = 0; i < rules.size; ++i) {
        insert_normalized(&result, &rules.items[i]);
    }

    return result;
}

struct derivation_subtree {
    int root;
    int steps;
};


static inline struct derivation_subtree make_tree(int nroot, int nsteps) {
    return (struct derivation_subtree) {.root = nroot, .steps = nsteps };
}

struct cell {
    struct derivation_subtree* items;
    size_t size;
    size_t capacity;
};

void append_deriv_unique(struct cell* dst_cell, int new_root, int total_steps) {
    for(size_t i = 0; i < dst_cell->size; ++i) {
        struct derivation_subtree* st = &dst_cell->items[i];
        if(st->root == new_root) {
            if(st->steps > total_steps)
                st->steps = total_steps;
            return;
        }
    }
    da_append(dst_cell, make_tree(new_root, total_steps));
}

void merge(struct cell* dst_cell, struct cell l, struct cell r, struct rules rules) {
    for(size_t i = 0; i < rules.size; ++i) {
        if(rules.items[i].len != 2) continue;
        const struct rule rule = rules.items[i];

        int lsteps = -1;
        for(size_t j = 0; j < l.size; ++j) {
            if(l.items[j].root == rule.to[0]) {
                lsteps = l.items[j].steps;
                break;
            }
        }

        if(lsteps == -1) continue;
        int rsteps = -1;
        for(size_t j = 0; j < r.size; ++j) {
            if(r.items[j].root == rule.to[1]) {
                rsteps = r.items[j].steps;
                break;
            }
        }
        if(rsteps == -1) continue;

        int total_steps = lsteps + rsteps;
        if(rule.from <= 0xFFFF) total_steps += 1;
        append_deriv_unique(dst_cell, rule.from, total_steps);
    }
}

void self_loops(struct cell* dst_cell, struct rules rules) {
    for(size_t i = 0; i < rules.size; ++i) {
        struct rule r = rules.items[i];
        if(r.len != 1) continue;
        for(size_t j = 0; j < dst_cell->size; ++j) {
            struct derivation_subtree* st = &dst_cell->items[j];
            int total_steps = st->steps + 1;
            if(r.from <= 0xFFFF) total_steps += 1;
            if(r.to[0] == st->root)
                append_deriv_unique(dst_cell, r.from, total_steps);
        }
    }

}

int task2(struct compound* target, struct rules rules) {
#define at(i, j) ((i) + (j) * target->size)
    struct rules normal_cfg = normalize_cfg(rules);

    // Idea: a cell at (i, j) contains the minimum number of (excluding from $n rules)
    // to derive the subword target[i:i + j] (inclusive)
    struct cell* table = calloc(target->size * target->size, sizeof(struct cell));
    if(table == NULL) {
        perror("calloc");
        exit(1);
    }


    for(size_t i = 0; i < target->size; ++i) {
        da_append(&table[at(i, 0)], make_tree(target->elements[i], 0));
    }


    // (0, 0) (1, 0), (2, 0), (3, 0), (4, 0)
    // (0, 1) (1, 1), (2, 1), (3, 1)
    // (0, 2) (1, 2), (3, 2)
    // (0, 3) (1, 3)
    // (0, 4)


    for(size_t j = 1; j < target->size; ++j) { // j is substring len
        for(size_t i = 0; i < target->size - j; ++i) { // i is starting position
            struct cell* dst_cell = &table[at(i, j)];
            for(size_t k = 0; k < j; ++k) {
                const struct cell left_substring = table[at(i, k)];
                const struct cell right_substring = table[at(i + 1 + k, j - k - 1)];

                merge(dst_cell, left_substring, right_substring, normal_cfg);
                self_loops(dst_cell, normal_cfg);
            }
        }
    }


    struct cell root = table[at(0, target->size - 1)];
    for(size_t i = 0; i < root.size; ++i) {
        if(root.items[i].root == 'e') return root.items[i].steps;
    }
    return -1; // No possible derivation of target from starting symbol "e"
}


int main(const int argc, const char** argv) {
    UNUSED(argc);
    UNUSED(argv);

    char* line = NULL;
    ssize_t len;
    size_t n = 0;

    struct compound c = { 0 };
    struct rules rules = { 0 };
    while((len = getline(&line, &n, stdin)) != -1) {
        if(line[len - 1] == '\n')
            line[--len] = '\0';

        sview l = sview_create(line, len);

        if(l.len == 0)
            continue;

        if(!append_rule(&rules, l)) {
            // input string
            size_t idx = 0;
            while(l.len > 0) {
                parse_elem(&c.elements[idx++], &l);
            }
            c.size = idx;
        }
    }

    int res1 = task1(c, rules.items, rules.size);
    printf("Task 1: %d\n", res1);
    int res2 = task2(&c, rules);
    printf("Task 2: %d\n", res2);

    free(line);
    return 0;
}

