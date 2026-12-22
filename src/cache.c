#include "cache_project.h"

void cache_init(Cache* cache,
    int capacity,
    int replacement_policy,
    int write_policy,
    int allocation_policy)
{
    for (short i = 0; i < capacity; i++) {
        cache->lines[i].valid = 0;
        cache->lines[i].dirty = 0;
    }

    cache->capacity = capacity;
    cache->replacement_policy = replacement_policy;
    cache->write_policy = write_policy;
    cache->allocation_policy = allocation_policy;
    cache->clock = 0;
    cache->random_state = 1;

    cache->hits = 0;
    cache->misses = 0;
    cache->evictions = 0;
    cache->write_backs = 0;
    cache->lower_level_writes = 0;
}

int cache_find_line(const Cache* cache, int line_number)
{
    for (short i = 0; i < cache->capacity; i++) {
        if (cache->lines[i].valid && cache->lines[i].line_number == line_number) {
            return i;
        }
    }
    return -1;
}

int choose_fifo(const Cache* cache)
{
    int min_ts = cache->clock;
    int oldest_row = 0;
    for (short i = 0; i < cache->capacity; i++) {
        if (cache->lines[i].inserted_at < min_ts) {
            min_ts = cache->lines[i].inserted_at;
            oldest_row = i;
        }
    }
    return oldest_row;
}

int choose_lru(const Cache* cache)
{
    int min_ts = cache->clock;
    int stalest_row = 0;
    for (short i = 0; i < cache->capacity; i++) {
        if (cache->lines[i].last_used_at < min_ts) {
            min_ts = cache->lines[i].last_used_at;
            stalest_row = i;
        }
    }
    return stalest_row;
}

int choose_random(Cache* cache)
{
    return supplied_random_slot(cache);
}

static int choose(Cache* cache)
{
    // find unoccupied line if there is one
    for (short i = 0; i < cache->capacity; i++) {
        if (!cache->lines[i].valid) {
            return i;
        }
    }

    // otherwise evict per policy
    if (cache->replacement_policy == REPLACEMENT_FIFO) {
        return choose_fifo(cache);
    } else if (cache->replacement_policy == REPLACEMENT_LRU) {
        return choose_lru(cache);
    } else {
        return choose_random(cache);
    }
}

static void write_allocated(Cache* cache, CacheLine* cache_line)
{
    if (cache->write_policy == WRITE_THROUGH) {
        cache->lower_level_writes++;
    } else {
        cache_line->dirty = 1;
    }
}

void cache_access(Cache* cache, int byte_address, int is_write)
{
    int mem_line = byte_address / CACHE_LINE_BYTES;
    int cache_idx = cache_find_line(cache, mem_line);

    if (cache_idx != -1) {
        cache->hits++;
        CacheLine* cache_line = &cache->lines[cache_idx];
        cache_line->last_used_at = cache->clock;

        if (is_write) {
            write_allocated(cache, cache_line);
        }

    } else if (is_write && cache->allocation_policy == NO_WRITE_ALLOCATE) {
        cache->misses++;
        cache->lower_level_writes++;

    } else {
        cache->misses++;

        cache_idx = choose(cache);
        CacheLine* cache_line = &cache->lines[cache_idx];

        if (cache_line->valid) {
            cache->evictions++;
            if (cache_line->dirty) {
                cache->write_backs++;
                cache->lower_level_writes++;
            }
        }
        cache_line->valid = 1;
        cache_line->line_number = mem_line;
        cache_line->inserted_at = cache->clock;
        cache_line->last_used_at = cache->clock;
        cache_line->dirty = 0;

        if (is_write) {
            // implies write-allocate or would have caught on the elif
            write_allocated(cache, cache_line);
        }
    }

    cache->clock++;
}

void cache_flush(Cache* cache)
{
    for (short i = 0; i < cache->capacity; i++) {
        if (cache->lines[i].valid && cache->lines[i].dirty) {
            cache->write_backs++;
            cache->lower_level_writes++;
            cache->lines[i].dirty = 0;
        }
    }
}
