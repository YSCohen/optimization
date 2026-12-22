#include "cache_project.h"

void process_grid_optimized_simulated(Tile* grid,
    int rows,
    int columns,
    Cache* cache)
{

    for (int row = 0; row < rows; row++) {
        for (int col = 0; col < columns; col++) {
            Tile* tile = &grid[row * columns + col];

            int sum = 0;
            for (int lane = 0; lane < TILE_LANES; lane++) {
                long value_address = value_byte_offset(row, col, lane, columns);
                cache_access(cache, (int)value_address, 0);
                cache_access(cache, (int)delta_byte_offset(row, col, lane, columns), 0);
                int newVal = tile->values[lane] + tile->deltas[lane];

                cache_access(cache, (int)value_address, 1);
                tile->values[lane] = newVal;

                sum += newVal;
            }

            cache_access(cache, (int)checksum_byte_offset(row, col, columns), 1);
            tile->checksum = sum;

            cache_access(cache, (int)dirty_byte_offset(row, col, columns), 1);
            tile->dirty = 1;
        }
    }
}

CacheChoice choose_cache_configuration(void)
{
    CacheChoice choice;

    /* TODO: choose one supported replacement, write, and allocation policy. */
    choice.replacement_policy = REPLACEMENT_LRU;
    choice.write_policy = WRITE_BACK;
    choice.allocation_policy = WRITE_ALLOCATE;
    return choice;
}
