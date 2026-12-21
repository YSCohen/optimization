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
    int oldest_row;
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
    int stalest_row;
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

void cache_access(Cache* cache, int byte_address, int is_write)
{
    int mem_line = byte_address / CACHE_LINE_BYTES;
    int cache_slot = cache_find_line(cache, mem_line);

    if (cache_slot != -1) {
        cache->hits++;
        cache->lines[cache_slot].last_used_at = cache->clock;

    } else {
        cache->misses++;
        cache_slot = choose(cache);
        if (cache->lines[cache_slot].valid) {
            cache->evictions++;
            // TODO: if dirty, write evicted line?
        }
        // TODO: load new line?
        cache->lines[cache_slot].valid = 1;
        cache->lines[cache_slot].line_number = mem_line;
        cache->lines[cache_slot].inserted_at = cache->clock;
        cache->lines[cache_slot].last_used_at = cache->clock;
        cache->lines[cache_slot].dirty = 0;
    }

    (void)is_write;
    cache->clock++;
}

void cache_flush(Cache* cache)
{
    /* TODO */
    (void)cache;
}
