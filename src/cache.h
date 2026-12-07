#ifndef _CACHE_H_
#define _CACHE_H_
#include <stdint.h>
/*访存周期*/
#define MEM_LATENCY 50

/*块大小,几个字*/
#define BLOCK_BYTES 32
#define BLOCK_WORDS (BLOCK_BYTES / 4);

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


#endif