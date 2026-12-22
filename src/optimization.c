#include "cache_project.h"

long process_grid_locality(Tile grid[][GRID_COLS], int rows)
{
    long total = 0;

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            Tile* tile = &grid[r][c];
            int sum = 0;
            for (int l = 0; l < TILE_LANES; l++) {
                int newVal = tile->values[l] + tile->deltas[l];
                tile->values[l] = newVal;
                sum += newVal;
            }
            tile->checksum = sum;
            tile->dirty = 1;
            total += sum;
        }
    }

    return total;
}

int sum_values_unrolled(const short values[TILE_LANES])
{
    int sum = 0;
    for (int l = 0; l < TILE_LANES; l += 4) {
        sum += values[l];
        sum += values[l + 1];
        sum += values[l + 2];
        sum += values[l + 3];
    }
    return sum;
}

void add_values_simd(short values[TILE_LANES],
    const short deltas[TILE_LANES])
{
    /* TODO */
    (void)values;
    (void)deltas;
}

long process_grid_optimized(Tile grid[][GRID_COLS], int rows)
{
    /* TODO */
    (void)grid;
    (void)rows;
    return 0;
}
