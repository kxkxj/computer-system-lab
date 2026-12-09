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

/* 两级 cache 访问：L1 命中不等待；L1 miss 时查 L2。
 * 注意 cache_access 在 miss 时会把块登记进去，所以：
 *   - L1 miss、L2 命中：L2 里有了，L1 也登记了；等 L2_LATENCY 拍后重试 L1 命中
 *   - 两级都 miss：两级都登记了；等 MEM_LATENCY 拍后重试 L1 命中 */
int cache_access_hier(cache_t *l1, cache_t *l2, uint32_t addr)
{
    if (cache_access(l1, addr))
        return 0;                  /* L1 命中 */
    if (cache_access(l2, addr))
        return L2_LATENCY;         /* L1 miss，L2 命中 */
    return MEM_LATENCY;            /* 两级都 miss，去内存 */
}


/*核心函数，模拟访问cache的过程*/
int cache_access(cache_t *c, uint32_t addr) {
    uint32_t block = addr / BLOCK_BYTES;                                   /* 44 */
    uint32_t h = block ^ (block >> 8) ^ (block >> 16) ^ (block >> 24);     /* 45 */
    int      set = (int)(h % (uint32_t)c->sets);                           /* 46 */
    uint32_t tag = block;                                                  /* 47 */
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