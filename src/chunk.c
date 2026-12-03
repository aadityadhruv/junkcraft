#include "chunk.h"
#include "block.h"
#include "cglm/cglm.h"
#include "shader.h"
#include "util.h"
#include "world.h"
#include <junk/vector.h>
#include <stdbool.h>
#include <stdlib.h>
#include "random.h"
#include <string.h>


#define MIN(x, y) (x < y) ? x : y
#define MAX(x, y) (x > y) ? x : y
#define ARRAY_SIZE(array) (sizeof(array) / sizeof(array[0]))

extern struct block_config block_config;
extern enum biome chunk_biomes[WORLD_WIDTH][WORLD_LENGTH];
extern int32_t seed;
BLOCK_ID _chunk_plains_gen(struct chunk* chunk, float x, float y, float z, float max_z);
BLOCK_ID _chunk_desert_gen(struct chunk* chunk, float x, float y, float z, float max_z);
BLOCK_ID _chunk_ocean_gen(struct chunk* chunk, float x, float y, float h, float max_z);
BLOCK_ID _chunk_beach_gen(struct chunk* chunk, float x, float y, float z, float max_z);
BLOCK_ID _chunk_snow_gen(struct chunk* chunk, float x, float y, float z, float max_z);
BLOCK_ID _chunk_mountains_gen(struct chunk* chunk, float x, float y, float h, float max_z);
BLOCK_ID _chunk_high_plains_gen(struct chunk* chunk, float x, float y, float h, float max_z);

BLOCK_ID chunk_ore_gen(int h) {
    // Graphite spawns below layer 20
    if (h < 20) {
        return (CC_SPAWN >= ((rand() % 1000))) ? block_config.BLOCK_GRAPHITE : block_config.BLOCK_ROCK;
    }
    if (h < 30) {
        if(C_SPAWN >= ((rand() % 1000))) {
            return block_config.BLOCK_DIAMOND_ORE;
        }
        else if (AU_SPAWN >= ((rand() % 1000))) {
            return block_config.BLOCK_COPPER_ORE;
        }
    }
    if (h < 50) {
        if(FE_SPAWN >= ((rand() % 1000))) {
            return block_config.BLOCK_IRON_ORE;
        }
        else if (CU_SPAWN >= ((rand() % 1000))) {
            return block_config.BLOCK_COPPER_ORE;
        }
    }
    if (h < 60) {
        if(COAL_SPAWN >= ((rand() % 1000))) {
            return block_config.BLOCK_COAL_ORE;
        }
        else if (AL_SPAWN >= ((rand() % 1000))) {
            return block_config.BLOCK_ALUMINIUM_ORE;
        }
    }
    return block_config.BLOCK_STONE;
}

void chunk_tree_gen(int x, int y, struct world* world, struct chunk* chunk) {
            // Generate tree at the point
            if (rand() % 100 == 0.0f) {
                vec3 world_chunk_coords = { chunk->data.coord[0]*CHUNK_WIDTH, chunk->data.coord[1]*CHUNK_LENGTH, 0.0f };
                // Get z-value at x,y
                int z = 0;
                for (int i = 0; i < CHUNK_HEIGHT; i++) {
                    // Don't spawn trees underground, and only on empty blocks
                    if ( i > CAVERN_LAYER && chunk->data.blocks[x][y][i] == block_config.BLOCK_NONE) break;
                        z+=1;
                }
                // Terminate early, we don't want to create trees on non-grass blocks
                if (chunk->data.blocks[x][y][z - 1] != block_config.BLOCK_GRASS && chunk->data.blocks[x][y][z - 1] != block_config.BLOCK_TALL_GRASS) {
                    return;
                }
                // If we are on tall grass, overwrite it
                if (chunk->data.blocks[x][y][z - 1] == block_config.BLOCK_TALL_GRASS) {
                    z -= 1;
                }
                int max_height = MIN(CHUNK_HEIGHT, z + 4);
                for (int h = z; h < max_height; h++) {
                    chunk->data.blocks[x][y][h] = block_config.BLOCK_WOOD;
                }
                for (int i = -2; i <= 2; i++) {
                    for (int j = -2; j <= 2; j++) {
                        vec3 pos1 = { x + i, y + j, max_height - 2};
                        glm_vec3_add(pos1, world_chunk_coords, pos1);
                        world_chunk_block_place(world, pos1, block_config.BLOCK_LEAF);
                    }
                }
                for (int i = -1; i <= 1; i++) {
                    for (int j = -1; j <= 1; j++) {
                        vec3 pos1 = { x + i, y + j, max_height - 1};
                        glm_vec3_add(pos1, world_chunk_coords, pos1);
                        world_chunk_block_place(world, pos1, block_config.BLOCK_LEAF);
                    }
                }
                vec3 pos0 = { x, y, max_height };
                glm_vec3_add(pos0, world_chunk_coords, pos0);
                world_chunk_block_place(world, pos0, block_config.BLOCK_LEAF);
                vec3 pos1 = { x, y + 1, max_height };
                glm_vec3_add(pos1, world_chunk_coords, pos1);
                world_chunk_block_place(world, pos1, block_config.BLOCK_LEAF);
                vec3 pos2 = { x + 1, y, max_height };
                glm_vec3_add(pos2, world_chunk_coords, pos2);
                world_chunk_block_place(world, pos2, block_config.BLOCK_LEAF);
                vec3 pos3 = { x - 1, y, max_height };
                glm_vec3_add(pos3, world_chunk_coords, pos3);
                world_chunk_block_place(world, pos3, block_config.BLOCK_LEAF);
                vec3 pos4 = { x, y - 1, max_height };
                glm_vec3_add(pos4, world_chunk_coords, pos4);
                world_chunk_block_place(world,  pos4, block_config.BLOCK_LEAF);
            }
}

enum biome chunk_block_gen(int x, int y, float z_val, struct chunk* chunk) {
    enum biome b = JUNK_BIOME_PLAINS;
    float mountain_min = 0.6f;
    float snow_min = 0.5f;
    float high_plains_min = 0.4f;
    float plains_min = 0.25f;
    float beach_min = 0.15f;
    int z = (int) (BIOME_BASE + (z_val) * BIOME_MAX);
    if (z > CHUNK_HEIGHT) fprintf(stderr, "EXCEEDED %f\n", z_val);

    if (z_val > mountain_min) {
        b = JUNK_BIOME_MOUNTAINS;
        for (int h = 0; h < z; h++) {
            BLOCK_ID blk = _chunk_mountains_gen(chunk, x, y, h, z);
            chunk->data.blocks[x][y][h] = blk;
        }
    }
    else if (z_val > snow_min) {
        b = JUNK_BIOME_SNOW;
        for (int h = 0; h < z; h++) {
            BLOCK_ID blk = _chunk_snow_gen(chunk, x, y, h, z);
            chunk->data.blocks[x][y][h] = blk;
        }
    }
    else if (z_val > high_plains_min) {
            b = JUNK_BIOME_HIGH_PLAINS;
            for (int h = 0; h <= z; h++) {
                BLOCK_ID blk = _chunk_high_plains_gen(chunk, x, y, h, z);
                chunk->data.blocks[x][y][h] = blk;
            }
    }
    else if (z_val > plains_min) {
        float heat = noise_heat(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH);
        if (heat > 0.5f) {
            b = JUNK_BIOME_DESERT;
            for (int h = 0; h < z; h++) {
                BLOCK_ID blk = _chunk_desert_gen(chunk, x, y, h, z);
                chunk->data.blocks[x][y][h] = blk;
            }
            for (int h = z; h <= SEA_LEVEL; h++) {
                chunk->data.blocks[x][y][h] = block_config.BLOCK_SAND;
            }
        }
        else {
            b = JUNK_BIOME_PLAINS;
            for (int h = 0; h <= z; h++) {
                BLOCK_ID blk = _chunk_plains_gen(chunk, x, y, h, z);
                chunk->data.blocks[x][y][h] = blk;
            }
            for (int h = z; h <= SEA_LEVEL; h++) {
                chunk->data.blocks[x][y][h] = block_config.BLOCK_WATER;
            }
        }
    }
    else if (z_val > beach_min) {
            b = JUNK_BIOME_BEACH;
            for (int h = 0; h < z; h++) {
                BLOCK_ID blk = _chunk_beach_gen(chunk, x, y, h, z);
                chunk->data.blocks[x][y][h] = blk;
            }
            for (int h = z; h <= SEA_LEVEL; h++) {
                chunk->data.blocks[x][y][h] = block_config.BLOCK_WATER;
            }
    }
    else {
            b = JUNK_BIOME_OCEAN;
            for (int h = 0; h < z; h++) {
                BLOCK_ID blk = _chunk_ocean_gen(chunk, x, y, h, z);
                chunk->data.blocks[x][y][h] = blk;
            }
            for (int h = z; h <= SEA_LEVEL; h++) {
                chunk->data.blocks[x][y][h] = block_config.BLOCK_WATER;
            }
    }

    return b;
}

int chunk_terrain_gen(struct world* world, vec2 coord, struct chunk **c) {
    struct chunk* chunk = malloc(sizeof(struct chunk));
    memset(chunk, 0, sizeof(struct chunk));
    memcpy(chunk->data.coord,coord, sizeof(vec2));
    for (int i = 0; i < CHUNK_WIDTH; i++) {
        for (int j = 0; j < CHUNK_LENGTH; j++) {
            for (int k = 0; k < CHUNK_HEIGHT; k++) {
                chunk->data.blocks[i][j][k] = block_config.BLOCK_NONE;
            }
        }
    }
    enum biome chunk_biome_counter[JUNK_BIOME_COUNT];
    memset(chunk_biome_counter, 0, sizeof(chunk_biome_counter));
    // fprintf(stderr, "=================== CHUNK (%f, %f) ===================\n", chunk->data.coord[0], chunk->data.coord[1]);
    for (int x = 0; x < CHUNK_WIDTH; x++) {
        for (int y = 0; y < CHUNK_LENGTH; y++) {
            float z_val = noise_terrain(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH);
            z_val = MAX(0, z_val);
            chunk_biome_counter[chunk_block_gen(x, y, z_val, chunk)] += 1;
        }
    }
    // The biome of a chunk is the biome for which the highest number of blocks
    // were created. Basically if 70% of this chunk is PLAINS and 30% desert,
    // this chunk is a desert
    enum biome max_biome = JUNK_BIOME_PLAINS;
    int max_biome_counter = 0;
    for (int i = 0; i < JUNK_BIOME_COUNT; i++) {
        if ((int)chunk_biome_counter[i] > max_biome_counter) {
            max_biome = i;
            max_biome_counter = chunk_biome_counter[i];
        }
    }
    chunk->data.biome = max_biome;
    *c = chunk;
    return 0;
}

int chunk_structure_gen(struct world* world, struct chunk* chunk) {
    if (chunk->data.generated_structures == 1) return 1;
    // Ensure neighbors have at least terrain generated
    for (int i = -1; i <= 1; i++) {
        for (int j = -1; j <= 1; j++) {
            int coords[2] = { chunk->data.coord[0] + i, chunk->data.coord[1] + j };
            struct chunk* chunk;
            world_get_chunk_no_gen(world, coords, &chunk);
            if (chunk == NULL) {
                return -1;
            }
        }
    }
    if (chunk->data.biome == JUNK_BIOME_PLAINS) {
        // Only gen trees for PLAINS biomes
        for (int x = 0; x < CHUNK_WIDTH; x++) {
            for (int y = 0; y < CHUNK_LENGTH; y++) {
                chunk_tree_gen(x, y, world, chunk);
            }
        }
    }
    chunk->data.generated_structures = 1;
    chunk->data.dirty = 1;
    return 0;
}



/**
 * Check if a given block at coord in chunk is a block or not. It is useful to calculate neighbours
 * of a block
 *
 * @param chunk Target chunk
 * @param coord block to test in the target chunk
 * @param block at coordinates, NULL if nothing. Can pass NULL to do nothing
 * @return 1 if there is a block at coordinates coord, 0 otherwise
 */
int _chunk_check_neighbor_block(struct world* world, struct chunk* chunk, vec3 coord, BLOCK_ID *blk) {
    int x = coord[0];
    int y = coord[1];
    int z = coord[2];
    // ==== Pre-checks for neighbor chunks =====
    //
    // If we are a boundary block (x,y only, don't care for z), check if there is a neighboring
    // block in the neighboring chunk
    if (x == -1.0) {
        vec2 c = { 0 };
        vec2 left = { -1.0f, 0.0f };
        glm_vec2_add(left, chunk->data.coord, c);
        int neighbor[] = { c[0], c[1] };
        struct chunk* left_chunk = { 0 };
        world_get_chunk_no_gen(world, neighbor, &left_chunk);
        // If not created, we don't care, it's not being rendered, so mark as no neighbor
        // TODO: Previously had chunk->data.loaded == 0, but this causes a problem. When we move
        // from one chunk to another, everything gets unloaded, and then we start loading everything. 
        // This means that sometimes because of order of evaluation a chunk might think it's neighbor
        // isn't loaded even though it will be
        if (left_chunk == NULL) {
            if (blk != NULL) *blk = block_config.BLOCK_NONE;
            return 0;
        }
        // Otherwise we check if the neighbor block exists
        vec3 left_neighbor_block = { CHUNK_WIDTH - 1, y, z };
        return _chunk_check_neighbor_block(world, left_chunk, left_neighbor_block, blk);
    }
    if (x == CHUNK_WIDTH) {
        vec2 c = { 0 };
        vec2 right = { 1.0f,  0.0f };
        glm_vec2_add(right, chunk->data.coord, c);
        int neighbor[] = { c[0], c[1] };
        struct chunk* right_chunk = { 0 };
        world_get_chunk_no_gen(world, neighbor, &right_chunk);
        // If unloaded, we don't care, it's not being rendered, so mark as no neighbor
        if (right_chunk == NULL) {
            if (blk != NULL) *blk = block_config.BLOCK_NONE;
            return 0;
        }
        // Otherwise we check if the neighbor block exists
        vec3 left_neighbor_block = { 0, y, z };
        return _chunk_check_neighbor_block(world, right_chunk, left_neighbor_block, blk);
    }
    if (y == -1.0) {
        vec2 c = { 0 };
        vec2 bottom = { 0.0f, -1.0f };
        glm_vec2_add(bottom, chunk->data.coord, c);
        int neighbor[] = { c[0], c[1] };
        struct chunk* bottom_chunk = { 0 };
        world_get_chunk_no_gen(world, neighbor, &bottom_chunk);
        // If unloaded, we don't care, it's not being rendered, so mark as no neighbor
        if (bottom_chunk == NULL) {
            if (blk != NULL) *blk = block_config.BLOCK_NONE;
            return 0;
        }
        // Otherwise we check if the neighbor block exists
        vec3 left_neighbor_block = { x, CHUNK_LENGTH - 1, z };
        return _chunk_check_neighbor_block(world, bottom_chunk, left_neighbor_block, blk);
    }
    if (y == CHUNK_LENGTH) {
        vec2 c = { 0 };
        vec2 top = { 0.0f,  1.0f };
        glm_vec2_add(top, chunk->data.coord, c);
        int neighbor[] = { c[0], c[1] };
        struct chunk* top_chunk = { 0 };
        world_get_chunk_no_gen(world, neighbor, &top_chunk);
        // If unloaded, we don't care, it's not being rendered, so mark as no neighbor
        if (top_chunk == NULL) {
            if (blk != NULL) *blk = block_config.BLOCK_NONE;
            return 0;
        }
        // Otherwise we check if the neighbor block exists
        vec3 left_neighbor_block = { x, 0, z };
        return _chunk_check_neighbor_block(world, top_chunk, left_neighbor_block, blk);
    }
    if (x < 0 || y < 0 || z < 0) {
        if (blk != NULL) *blk = block_config.BLOCK_NONE;
        return 0;
    }
    if (x >= CHUNK_WIDTH  || y >= CHUNK_LENGTH || z >= CHUNK_HEIGHT) { 
        if (blk != NULL) *blk = block_config.BLOCK_NONE;
        return 0;
    }
    // Air block
    if (chunk->data.blocks[x][y][z] == block_config.BLOCK_NONE) {
        if (blk != NULL) *blk = block_config.BLOCK_NONE;
        return 0;
    }
    if (blk != NULL) *blk = chunk->data.blocks[x][y][z];
    // See-through block TODO: Might want to rename this function or handle it differently.
    // Despite there being a leaf block we mark as no neighbor because leaves are see-through.
    if (
            chunk->data.blocks[x][y][z] == block_config.BLOCK_LEAF ||
            chunk->data.blocks[x][y][z] == block_config.BLOCK_TALL_GRASS ||
            chunk->data.blocks[x][y][z] == block_config.BLOCK_POPPY

            ) {
        return 0;
    }
    return 1;
}

/**
 * Basic Mountain chunk generation
 *
 */
BLOCK_ID _chunk_mountains_gen(struct chunk* chunk, float x, float y, float h, float max_z) {
    float z_val = noise_caves(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, h);
    if (h <= UNDERGROUND_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_ROCK;
    }
    else if (h <= CAVERN_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_STONE;
    } 
    else if (h <= max_z - 5.0f) {
        return block_config.BLOCK_STONE;
    }
    else {
        // float erosion = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 128);
        // float erosion_threshold = 0.4;
        // if (erosion <= erosion_threshold) {
        //     return block_config.BLOCK_NONE;
        // }
        return block_config.BLOCK_SNOW;
    }
}

/**
 * Basic Snow chunk generation
 *
 */
BLOCK_ID _chunk_snow_gen(struct chunk* chunk, float x, float y, float h, float max_z) {
    float z_val = noise_caves(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, h);
    if (h <= UNDERGROUND_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_ROCK;
    }
    else if (h <= CAVERN_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_STONE;
    } 
    else if (h <= max_z - 3.0f) {
        return block_config.BLOCK_STONE;
    }
    else {
        // float erosion = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 128);
        // float erosion_threshold = 0.4;
        // if (erosion <= erosion_threshold) {
        //     return block_config.BLOCK_NONE;
        // }
        float p = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 128);
        if (p <= 0.2) {
            return block_config.BLOCK_GRASS;
        } 
        else {
            return block_config.BLOCK_SNOW;
        }
    }
}

/**
 * Basic ocean chunk generation
 *
 */
BLOCK_ID _chunk_ocean_gen(struct chunk* chunk, float x, float y, float h, float max_z) {
    float z_val = noise_caves(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, h);
    if (h <= UNDERGROUND_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_ROCK;
    }
    else if (h <= CAVERN_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_STONE;
    } else {
        float p = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 16);
        if (p <= 0.3) {
            return block_config.BLOCK_SAND;
        } else {
            return block_config.BLOCK_STONE;
        }
    }
}
/**
 * Basic beach chunk generation
 *
 */
BLOCK_ID _chunk_beach_gen(struct chunk* chunk, float x, float y, float h, float max_z) {
    float z_val = noise_caves(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, h);
    if (h <= UNDERGROUND_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_ROCK;
    }
    else if (h <= CAVERN_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_STONE;
    } 
    else if (h <= max_z - 3.0f) {
        return block_config.BLOCK_STONE;
    }
    else {
        float p = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 128);
        if (p <= 0.9) {
            return block_config.BLOCK_SAND;
        } else {
            return block_config.BLOCK_STONE;
        }
    }
}
/**
 * Basic Desert chunk generation
 *
 */
BLOCK_ID _chunk_desert_gen(struct chunk* chunk, float x, float y, float h, float max_z) {
    float z_val = noise_caves(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, h);
    if (h <= UNDERGROUND_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_ROCK;
    }
    else if (h <= CAVERN_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_STONE;
    } 
    else if (h <= max_z - 5.0f) {
        return block_config.BLOCK_STONE;
    }
    else {
        // float erosion = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 128);
        // float erosion_threshold = 0.4;
        // if (erosion <= erosion_threshold) {
        //     return block_config.BLOCK_NONE;
        // }
        return block_config.BLOCK_SAND;
    }
}/**
 * Basic Desert chunk generation
 *
 */
BLOCK_ID _chunk_high_plains_gen(struct chunk* chunk, float x, float y, float h, float max_z) {
    float z_val = noise_caves(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, h);
    if (h <= UNDERGROUND_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_ROCK;
    }
    else if (h <= CAVERN_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return block_config.BLOCK_STONE;
    }
    else if (h <= max_z - 3.0f) {
        return block_config.BLOCK_STONE;
    }
    else if (h == max_z) {
        float grass_noise = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 256);
        if (grass_noise >= 0.8) {
            return block_config.BLOCK_TALL_GRASS;
        }
        else {
            return block_config.BLOCK_NONE;
        }

    }
    else {
        // float erosion = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 128);
        // float erosion_threshold = 0.4;
        // if (erosion <= erosion_threshold) {
        //     return block_config.BLOCK_NONE;
        // }
        float p = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 64);
        if (p <= 0.6) {
            return block_config.BLOCK_GRASS;
        } else {
            return block_config.BLOCK_SNOW;
        }
    }
    return block_config.BLOCK_GRASS;
}
/**
 * Basic Plains chunk generation
 *
 */
BLOCK_ID _chunk_plains_gen(struct chunk* chunk, float x, float y, float h, float max_z) {
    float z_val = noise_caves(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, h);
    if (h <= UNDERGROUND_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return chunk_ore_gen(h);
    }
    else if (h <= CAVERN_LAYER) {
        if (h != 0 && z_val <= CAVE_THRESHOLD && h <= CAVE_GEN_LAYER) {
            return block_config.BLOCK_NONE;
        }
        return chunk_ore_gen(h);
    }
    else if (h <= max_z - 3.0f) {
        return block_config.BLOCK_STONE;
    }
    else if (h == max_z) {
        float grass_noise = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 2048);
        if (grass_noise >= 0.7) {
            float flower_noise = noise_variety(x + chunk->data.coord[0]*CHUNK_WIDTH, y + chunk->data.coord[1]*CHUNK_LENGTH, 4096);
            if (flower_noise >= 0.8) {
                return block_config.BLOCK_POPPY;
            }
            return block_config.BLOCK_TALL_GRASS;
        } else {
            return block_config.BLOCK_NONE;
        }
    }
    return block_config.BLOCK_GRASS;
}

void chunk_block_face_vertex_set(float* face, enum block_face face_side, BLOCK_ID block) {
    struct block_config_data bcd = block_config.data[block];
    struct block_model_face face_model = bcd.model->face_model[face_side];
    // Vertex data - copy from loaded model
    int f_start = 0;
    int f_step = 8;
    memcpy(face + f_start, face_model.top_right, sizeof(vec3));
    f_start += f_step;
    memcpy(face + f_start, face_model.top_left, sizeof(vec3));
    f_start += f_step;
    memcpy(face + f_start, face_model.bottom_left, sizeof(vec3));
    f_start += f_step;
    memcpy(face + f_start, face_model.bottom_right, sizeof(vec3));
    f_start += f_step;

    // Normal data
    f_start = 3;
    memcpy(face + f_start, face_model.normal, sizeof(vec3));
    f_start += f_step;
    memcpy(face + f_start, face_model.normal, sizeof(vec3));
    f_start += f_step;
    memcpy(face + f_start, face_model.normal, sizeof(vec3));
    f_start += f_step;
    memcpy(face + f_start, face_model.normal, sizeof(vec3));
    f_start += f_step;
    

    // Texture data
    int x_start = 6;
    int y_start = 7;
    // To next vertex in face (face has 4 vertex and each is 8 floats)
    int step = 8;
    
    face[x_start] = bcd.texture_coord[face_side].top_right[0];
    face[y_start] = bcd.texture_coord[face_side].top_right[1];

    x_start += step;
    y_start += step;

    face[x_start] = bcd.texture_coord[face_side].top_left[0];
    face[y_start] = bcd.texture_coord[face_side].top_left[1];

    x_start += step;
    y_start += step;

    face[x_start] = bcd.texture_coord[face_side].bottom_left[0];
    face[y_start] = bcd.texture_coord[face_side].bottom_left[1];

    x_start += step;
    y_start += step;

    face[x_start] = bcd.texture_coord[face_side].bottom_right[0];
    face[y_start] = bcd.texture_coord[face_side].bottom_right[1];
}


int* chunk_face_order_add(int* face_order, int size, int idx) {
    int* buf = malloc(size);
    memcpy(buf, face_order, size);
    int array_size = size / sizeof(int);
    for (int i = 0; i < array_size; i++) {
        buf[i] += idx;
    }
    return buf;
}
/**
 * Generates a face in chunk local coordinates
 */
float* _chunk_face_add(float* face, int size, vec3 pos) {
    // "Hack" to update the face coords,
    // glm_vec3_add just does a[0] = a[0] + b[0], so using
    // offsets will work
    int unit = 8;
    float* buf = malloc(size);
    memcpy(buf, face, size);
    glm_vec3_add(buf, pos, buf);
    glm_vec3_add(buf + unit, pos, buf + unit);
    glm_vec3_add(buf + 2 * unit, pos, buf + 2 * unit);
    glm_vec3_add(buf + 3 * unit, pos, buf + 3 * unit);
    return buf;
}

/**
 * Two step function:
 * 1. Generate mesh based on neighboring block data
 * 2. Send data to GPU 
 *
 * NOTE: GPU
 */
void chunk_load(struct world* world, struct chunk *chunk, int coord[2]) {
    // If we are already loaded, no need to do any GPU work at all. Just update the coordinates
    if (chunk->graphics.loaded == 1) {
    vec3 translation = {CHUNK_WIDTH * coord[0], 0, - (CHUNK_LENGTH * coord[1])};
    // Set the matrix for world coordinate translation
    glm_mat4_identity(chunk->graphics.model);
    glm_translate(chunk->graphics.model, translation);
    chunk->graphics.loaded = 1;
    return;
    }
    // fprintf(stderr, "Loaded chunk (%d, %d)\n", coord[0], coord[1]);
    // ================ OpenGL work ================
    // Initalize vertices and vertex order vectors. These will be dynamically
    // sized buffer data we send to the GPU
    struct junk_vector vertices;
    struct junk_vector vertex_order;
    junk_vector_init(&vertices);
    junk_vector_init(&vertex_order);

    // =============== Face Data ===================
    float front_face[] = {
        1.0f, 1.0f, 0.0f, // top-right
        0.0f, 0.0f, 1.0f, // Front normal
        0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, // top-left
        0.0f, 0.0f, 1.0f, // Front normal
        0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, // bottom-left
        0.0f, 0.0f, 1.0f, // Front normal
        0.0f, 0.0f,
        1.0f, 0.0f, 0.0f, // bottom-right
        0.0f, 0.0f, 1.0f, // Front normal
        1.0f, 0.0f,
    };
    float back_face[] = {
        0.0f, 1.0f, -1.0f, // top-left (back plane)
        0.0f, 0.0f, -1.0f, // Back normal
        0.0f, 0.0f,
        1.0f, 1.0f, -1.0f, // top-right (back plane)
        0.0f, 0.0f, -1.0f, // Back normal
        0.0f, 0.0f,
        1.0f, 0.0f, -1.0f, // bottom-right (back plane)
        0.0f, 0.0f, -1.0f, // Back normal
        0.0f, 0.0f,
        0.0f, 0.0f, -1.0f, // bottom-left (back plane)
        0.0f, 0.0f, -1.0f, // Back normal
        0.0f, 0.0f,
    };
    float right_face[] = {
        1.0f, 1.0f, -1.0f, // top-right (back plane)
        1.0f, 0.0f, 0.0f, // Right normal
        0.0f, 0.0f,
        1.0f, 1.0f, 0.0f, // top-right
        1.0f, 0.0f, 0.0f, // Right normal
        0.0f, 0.0f,
        1.0f, 0.0f, 0.0f, // bottom-right
        1.0f, 0.0f, 0.0f, // Right normal
        0.0f, 0.0f,
        1.0f, 0.0f, -1.0f, // bottom-right (back plane)
        1.0f, 0.0f, 0.0f, // Right normal
        0.0f, 0.0f,
    };
    float left_face[] = {
        0.0f, 1.0f, 0.0f, // top-left
        -1.0f, 0.0f, 0.0f, // Left normal
        0.0f, 0.0f,
        0.0f, 1.0f, -1.0f, // top-left (back plane)
        -1.0f, 0.0f, 0.0f, // Left normal
        0.0f, 0.0f,
        0.0f, 0.0f, -1.0f, // bottom-left (back plane)
        -1.0f, 0.0f, 0.0f, // Left normal
        0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, // bottom-left
        -1.0f, 0.0f, 0.0f, // Left normal
        0.0f, 0.0f,
    };
    float top_face[] = {
        1.0f, 1.0f, -1.0f, // top-right (back plane)
        0.0f, 1.0f, 0.0f, // Top normal
        0.0f, 0.0f,
        0.0f, 1.0f, -1.0f, // top-left (back plane)
        0.0f, 1.0f, 0.0f, // Top normal
        0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, // top-left
        0.0f, 1.0f, 0.0f, // Top normal
        0.0f, 0.0f,
        1.0f, 1.0f, 0.0f, // top-right
        0.0f, 1.0f, 0.0f, // Top normal
        0.0f, 0.0f,
    };
    float bottom_face[] = {
        0.0f, 0.0f, -1.0f, // bottom-left (back plane)
        0.0f, -1.0f, 0.0f, // Bottom normal
        0.0f, 0.0f,
        1.0f, 0.0f, -1.0f, // bottom-right (back plane)
        0.0f, -1.0f, 0.0f, // Bottom normal
        0.0f, 0.0f,
        1.0f, 0.0f, 0.0f, // bottom-right
        0.0f, -1.0f, 0.0f, // Bottom normal
        0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, // bottom-left
        0.0f, -1.0f, 0.0f, // Bottom normal
        0.0f, 0.0f,
    };
    int vertex_draw_order[] = {
        1, 2, 3,   3, 0, 1, // CCW 2-triangles (quad)
    };
    // ============= Face detection algorithm =============
    int vertex_index = 0;
    int v_count[6] = { 0 };
    int blk_c = 0;
    // First "pass" - opaque objects only
    for (int x = 0; x < CHUNK_WIDTH; x++) {
        for (int y = 0; y < CHUNK_LENGTH; y++) {
            for (int z = 0; z < CHUNK_HEIGHT; z++) {
                BLOCK_ID blk = chunk->data.blocks[x][y][z];
                // If not air block
                struct block_config_data bcd = block_config.data[blk];
                if (blk != block_config.BLOCK_NONE && bcd.opaque) {
                    blk_c += 1;
                    // Position of block in OpenGL coords
                    // NOTE: OpenGL FLIP
                    vec3 pos = { x, z, -y };
                    vec3 front = { x, y - 1, z };
                    vec3 back = { x, y + 1, z };
                    vec3 right = { x + 1, y, z };
                    vec3 left = { x - 1, y, z };
                    vec3 top = { x, y, z + 1 };
                    vec3 bottom = { x, y, z - 1 };

                    BLOCK_ID neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, front, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(front_face, BLOCK_FRONT, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(front_face,
                                    sizeof(front_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[0] += 1;
                    }

                    neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, back, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(back_face, BLOCK_BACK, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(back_face,
                                    sizeof(back_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[1] += 1;
                    }

                    neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, right, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(right_face, BLOCK_RIGHT, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(right_face,
                                    sizeof(right_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[2] += 1;
                    }

                    neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, left, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(left_face, BLOCK_LEFT, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(left_face,
                                    sizeof(left_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[3] += 1;
                    }

                    neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, top, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(top_face, BLOCK_TOP, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(top_face,
                                    sizeof(top_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[4] += 1;
                    }

                    neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, bottom, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(bottom_face, BLOCK_BOTTOM, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(bottom_face,
                                    sizeof(bottom_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[5] += 1;
                    }
                }
            }
        }
    }
    // Second pass - translucent objects must come AFTER opaque
    for (int x = 0; x < CHUNK_WIDTH; x++) {
        for (int y = 0; y < CHUNK_LENGTH; y++) {
            for (int z = 0; z < CHUNK_HEIGHT; z++) {
                BLOCK_ID blk = chunk->data.blocks[x][y][z];
                struct block_config_data bcd = block_config.data[blk];
                // If not air block
                if (blk != block_config.BLOCK_NONE && !bcd.opaque) {
                    blk_c += 1;
                    // Position of block in OpenGL coords
                    // NOTE: OpenGL FLIP
                    vec3 pos = { x, z, -y };
                    vec3 front = { x, y - 1, z };
                    vec3 back = { x, y + 1, z };
                    vec3 right = { x + 1, y, z };
                    vec3 left = { x - 1, y, z };
                    vec3 top = { x, y, z + 1 };
                    vec3 bottom = { x, y, z - 1 };

                    BLOCK_ID neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, front, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(front_face, BLOCK_FRONT, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(front_face,
                                    sizeof(front_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[0] += 1;
                    }

                    neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, back, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(back_face, BLOCK_BACK, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(back_face,
                                    sizeof(back_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[1] += 1;
                    }

                    neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, right, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(right_face, BLOCK_RIGHT, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(right_face,
                                    sizeof(right_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[2] += 1;
                    }

                    neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, left, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(left_face, BLOCK_LEFT, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(left_face,
                                    sizeof(left_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[3] += 1;
                    }

                    neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, top, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(top_face, BLOCK_TOP, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(top_face,
                                    sizeof(top_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[4] += 1;
                    }

                    neighbor = block_config.BLOCK_NONE;
                    if (_chunk_check_neighbor_block(world, chunk, bottom, &neighbor) == 0 ||
                            (bcd.opaque && neighbor != block_config.BLOCK_NONE && !block_config.data[neighbor].opaque)) {
                        chunk_block_face_vertex_set(bottom_face, BLOCK_BOTTOM, blk);
                        JUNK_VECTOR_INSERT(&vertices, _chunk_face_add(bottom_face,
                                    sizeof(bottom_face), pos));
                        JUNK_VECTOR_INSERT(&vertex_order,
                                chunk_face_order_add(vertex_draw_order,
                                    sizeof(vertex_draw_order), vertex_index));
                        vertex_index += 4;
                        v_count[5] += 1;
                    }
                }
            }
        }
    }
    float tmp_vertex[junk_vector_length(&vertices) * ARRAY_SIZE(front_face)];
    int tmp_order[junk_vector_length(&vertex_order) * ARRAY_SIZE(vertex_draw_order)];
    memset(tmp_vertex, 0, sizeof(tmp_vertex));
    memset(tmp_order, 0, sizeof(tmp_order));
    // fprintf(stderr, "Chunk blk_c: %d v_s: %d, v_o: %d\n", blk_c, junk_vector_length(vertices)*4, junk_vector_length(vertex_order));
    // fprintf(stderr, "%d|%d|%d|%d|%d|%d|", v_count[0], v_count[1], v_count[2], v_count[3], v_count[4], v_count[5]);
    for (int i = 0; i < junk_vector_length(&vertices); i++) {
        float* face = junk_vector_get(&vertices, i);
        // Copy from heap mem to tmp buffer, and then free
        memcpy(tmp_vertex + (i*ARRAY_SIZE(front_face)), face, sizeof(front_face));
        free(face);
    }
    for (int i = 0; i < junk_vector_length(&vertex_order); i++) {
        int* order = junk_vector_get(&vertex_order, i);
        // Copy from heap mem to tmp buffer, and then free
        memcpy(tmp_order + (i*ARRAY_SIZE(vertex_draw_order)), order, sizeof(vertex_draw_order));
        free(order);
    }
    junk_vector_free(&vertices);
    junk_vector_free(&vertex_order);
    
    glGenVertexArrays(1, &chunk->graphics._vao);
    glBindVertexArray(chunk->graphics._vao);

    // Create VBO and EBO buffer data
    // VBO EBO size is sizeof() because we want TOTAL BYTES (float * count)
    create_vbo(&chunk->graphics._vbo, (void*)tmp_vertex, sizeof(tmp_vertex));
    create_ebo(&chunk->graphics._ebo, (void*)tmp_order, sizeof(tmp_order));
    // Here we only want ARRAY_SIZE, not float * count
    chunk->graphics.vertex_count = junk_vector_length(&vertex_order) * ARRAY_SIZE(vertex_draw_order);

    // Enable 3 attribs - position normals texture
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
    // set vao_buffer to pos buffer obj
    glBindBuffer(GL_ARRAY_BUFFER, chunk->graphics._vbo);
    // Set EBO to the vertex_order
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, chunk->graphics._ebo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), 0);
    // set vao_buffer to normals buffer obj
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (GLvoid*)(3*sizeof(float)));
    // set vao_buffer to texture buffer obj
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (GLvoid*)(6*sizeof(float)));

    //NOTE: This is important, otherwise with multiple chunk_load calls, it
    //creates a segfault since the bindings get all messed up. Why it gets
    //messed up? Let's say we make 2 chunks. Chunk 1 creates VBOs, then VAO,
    //then binds everything. Now VAO is still bound. Chunk 2 init starts. First
    //call is create_vbo. Since VAO is already bound, it gets bound to the OLD
    //VAO!! Always clear before use. 
    glBindVertexArray(0);
    // Translation to WORLD units
    // NOTE: OpenGL FLIP
    vec3 translation = {CHUNK_WIDTH * coord[0], 0, - (CHUNK_LENGTH * coord[1])};
    // Set the matrix for world coordinate translation
    glm_mat4_identity(chunk->graphics.model);
    glm_translate(chunk->graphics.model, translation);
    chunk->graphics.loaded = 1;
}

void chunk_draw(struct chunk* chunk, struct shader* shader, struct texture* texture) {
    glBindVertexArray(chunk->graphics._vao);
    set_uniform_mat4("model", shader, chunk->graphics.model);
    glDrawElements(GL_TRIANGLES, chunk->graphics.vertex_count, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void chunk_unload(struct chunk* chunk) {
    // Clear VBO data
    glDeleteBuffers(1, &chunk->graphics._vbo);
    // Clear EBO data
    glDeleteBuffers(1, &chunk->graphics._ebo);
    // Clear VAO
    glDeleteVertexArrays(1, &chunk->graphics._vao);
    chunk->graphics.loaded = 0;
}

// Regenerate chunk data
void chunk_update(struct chunk *chunk) {
}
int chunk_block_get(struct chunk* chunk, vec3 pos, BLOCK_ID* block) {
    int x = pos[0];
    int y = pos[1];
    int z = pos[2];
    if (x < 0 || y < 0 || z < 0) {
        return 1;
    }
    if (x >= CHUNK_WIDTH || y >= CHUNK_LENGTH || z >= CHUNK_HEIGHT) {
        return 1;
    }
    if (chunk->data.blocks[x][y][z] != block_config.BLOCK_NONE) {
        if (block != NULL) {
            *block = chunk->data.blocks[x][y][z];
        }
        return 0;
    }
    return 1;
}

int chunk_block_place(struct chunk* chunk, vec3 pos, BLOCK_ID block_id) {
    int x = pos[0];
    int y = pos[1];
    int z = pos[2];
    if (x < 0 || y < 0 || z < 0) {
        return 1;
    }
    if (x >= CHUNK_WIDTH || y >= CHUNK_LENGTH || z >= CHUNK_HEIGHT) {
        return 1;
    }
    if (chunk->data.blocks[x][y][z] == block_config.BLOCK_NONE) {
        chunk->data.blocks[x][y][z] = block_id;
        // Set dirty flag, we will unload/reload in engine loop
        chunk->data.dirty = 1;
        return 0;
    }
    // Not a solid block
    struct block_config_data bcd = block_config.data[chunk->data.blocks[x][y][z]];
    if (chunk->data.blocks[x][y][z] != block_config.BLOCK_NONE && !bcd.solid) {
        chunk->data.blocks[x][y][z] = block_id;
        chunk->data.dirty = 1;
        return 0;
    }
    return 1;
}
//TODO: Trigger a neighbor chunk load if on axis, otherwise 
//neighbor block face is not rendered
int chunk_block_delete(struct chunk* chunk, vec3 pos) {
    int x = pos[0];
    int y = pos[1];
    int z = pos[2];
    if (x < 0 || y < 0 || z < 0) {
        return 1;
    }
    if (x >= CHUNK_WIDTH || y >= CHUNK_LENGTH || z >= CHUNK_HEIGHT) {
        return 1;
    }
    if (chunk->data.blocks[x][y][z] != block_config.BLOCK_NONE) {
        chunk->data.blocks[x][y][z] = block_config.BLOCK_NONE;
        // Set dirty flag, we will unload/reload in engine loop
        chunk->data.dirty = 1;
        return 0;
    }
    return 1;
}
