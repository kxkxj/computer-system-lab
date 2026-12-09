#include "cache.h"
#include <stdio.h>
#include <stdlib.h>

void cache_init(cache_t *c, const char *name, int sets, int ways) {
    c->name = name;
    c->sets = sets;
    c->ways = ways;
    c->clock = 0;
    c->accesses = 0;
    c->misses = 0;
    c->line = calloc((size_t)sets * ways, sizeof(cache_line_t));
    if (c->line == NULL) {
        fprintf(stderr, "out of memory\n");
        exit(1);
    }
}


void cache_free(cache_t *c) {
    free(c->line);
    c->line = NULL;
}

/*有空位就用没有就剔除一个最长时间没用的*/
static int pick_victim(cache_t *c, int set) {
    uint32_t oldest = 0xffffffffu;
    int victim = 0;
    for (int i = 0; i < c->ways; i++) {
        cache_line_t *line = &c->line[set * c->ways + i];
        if (!line->valid) {
            return i;
        }
        if (line->lru < oldest) {
            oldest = line->lru;
            victim = i;
        }
    }
    return victim;
}

/*核心函数，模拟访问cache的过程，加上哈希映射*/
int cache_access(cache_t *c, uint32_t addr) {
    int block = addr / BLOCK_BYTES;
    uint32_t h = block ^ (block >> 8) ^ (block >> 16) ^ (block >> 24);
    int set = (int)(h % (uint32_t)c->sets);
    uint32_t tag  = block;
    int i;
    c->clock++;
    c->accesses++;
    /*组内判断*/
    for (i = 0; i < c->ways; i++) {
        cache_line_t* line = &c->line[set * c->ways + i];
        /*命中，更新lru*/
        if (line->valid == 1&& line->tag == tag) {
            line->lru = c->clock;
            return 1;
        }
    }
    /*未命中,更新cache*/
    {
        int v = pick_victim(c, set);
        cache_line_t* line = &c->line[set * c->ways + v];
        line->lru = c->clock;
        line->tag = tag;
        line->valid = 1;

    }
    c->misses++;
    return 0;
}

void cache_stats(const cache_t * c) {
    double rate = c->accesses ? (100.0 * c->misses / c->accesses) : 0.0;
    printf("%s:accesses=%u misses=%u miss_rate=%.2f%%\n",
        c->name, c->accesses, c->misses, rate);

}