/*
 * solver.c - Cache Lab Bonus: reverse-engineer a mystery cache.
 */
#include "solver.h"

#define MAX_E 16

/* (2j+3) * 2^(b+9)：低 9 位全 0，对任何 s <= 9 都落在第 0 组 */
static uint32_t block_addr(int index, int b)
{
    return ((uint32_t)(2 * index + 3)) << (b + 9);
}

static int log2_of(uint32_t v)
{
    int k = 0;
    while (v > 1) {
        v >>= 1;
        k++;
    }
    return k;
}

/* 1. 块大小：块 0 覆盖 [0, 2^b)，第一个 miss 的偏移就是 2^b */
static int probe_b(void)
{
    int k;

    cache_flush();
    cache_load(0);
    for (k = 1; k <= 255; k++)
        if (!cache_load((uint32_t)k))
            return log2_of((uint32_t)k);
    return 7;
}

/* 2. 相联度：同一组能同时留住几个块 */
static int probe_E(int b)
{
    int k, j;

    for (k = 1; k <= MAX_E + 1; k++) {
        cache_flush();
        for (j = 0; j < k; j++)
            cache_load(block_addr(j, b));
        for (j = 0; j < k; j++)
            if (!cache_load(block_addr(j, b)))
                return k - 1;
    }
    return MAX_E;
}

/* 3. 组索引位数：2^(b+k) 第一次落回第 0 组时的 k */
static int probe_s(int b, int E)
{
    int k, j;

    for (k = 1; k <= 9; k++) {
        cache_flush();
        for (j = 0; j < E; j++)
            cache_load(block_addr(j, b));
        cache_load((uint32_t)1 << (b + k));
        for (j = 0; j < E; j++)
            if (!cache_load(block_addr(j, b)))
                return k;
    }
    return 9;
}

/* 4. 写分配：空缓存里写一次，看块有没有被搬进来 */
static int probe_write_allocate(void)
{
    cache_flush();
    cache_store(0);
    return cache_load(0) ? 1 : 0;
}

/* 5. 替换策略 */
static int probe_policy(int b, int E)
{
    uint32_t fresh = block_addr(E + 1, b);
    int trial, j;

    if (E <= 1)
        return POLICY_LRU;              /* E = 1 不评分 */

    /* 第一步：随机策略下，最老的块有 (E-1)/E 的概率躲过一次替换 */
    for (trial = 0; trial < 20; trial++) {
        cache_flush();
        for (j = 0; j < E; j++)
            cache_load(block_addr(j, b));
        cache_load(fresh);
        if (cache_load(block_addr(0, b)))
            return POLICY_RANDOM;
    }

    /* 第二步：LRU 下「再摸一次」会让 0 号变新，FIFO 不会 */
    cache_flush();
    for (j = 0; j < E; j++)
        cache_load(block_addr(j, b));
    cache_load(block_addr(0, b));
    cache_load(fresh);
    return cache_load(block_addr(0, b)) ? POLICY_LRU : POLICY_FIFO;
}

void solve(void)
{
    int b = probe_b();
    int E = probe_E(b);
    int s = probe_s(b, E);
    int wa = probe_write_allocate();
    int policy = probe_policy(b, E);

    report(b, s, E, policy, wa);
}