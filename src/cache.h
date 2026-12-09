#ifndef _CACHE_H_
#define _CACHE_H_
#include <stdint.h>
/*访存周期*/
#define MEM_LATENCY 50

/*块大小,几个字*/
#define BLOCK_BYTES 32
#define BLOCK_WORDS (BLOCK_BYTES / 4)

/*L2*/
#define L2_SETS 1024        /* 256KB / 32B / 8 路 = 1024 组 */

#define L2_WAYS 8

#define L2_LATENCY 10       /* L2 命中的代价（拍） */

/*一个cache行*/
typedef struct {
    int valid;
    uint32_t tag;
    uint32_t lru; /*最近使用的时间戳，越小越长时间没有用*/

} cache_line_t;

typedef struct {
    cache_line_t* line;
    int sets;
    int ways;
    uint32_t clock;
    uint32_t accesses;
    uint32_t misses;
    const char *name;
} cache_t;

/*初始化cache*/
void cache_init(cache_t *c, const char *name, int sets, int ways);
/*释放cache*/
void cache_free(cache_t *c);

/* 命中返回 1，缺失返回 0（缺失时已把该块标为有效，重试必然命中） */
int cache_access(cache_t *c, uint32_t addr);

void cache_stats(const cache_t *c);

/* 两级 cache：返回需要等的周期数
 *   0           = L1 命中
 *   L2_LATENCY  = L1 miss，L2 命中
 *   MEM_LATENCY = 两级都 miss */
int cache_access_hier(cache_t *l1, cache_t *l2, uint32_t addr);

#endif