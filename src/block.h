#pragma once
#include "cglm/cglm.h"
#include "cjson/cJSON.h"
#include "junk/map.h"

typedef uint16_t BLOCK_ID;

// enum BLOCK_ID {
//     BLOCK_GRASS,
//     BLOCK_STONE,
//     BLOCK_ROCK,
//     BLOCK_SAND,
//     BLOCK_SNOW,
//     BLOCK_WOOD,
//     BLOCK_LEAF,
//     BLOCK_ALUMINIUM_ORE,
//     BLOCK_COAL_ORE,
//     BLOCK_IRON_ORE,
//     BLOCK_COPPER_ORE,
//     BLOCK_GOLD_ORE,
//     BLOCK_DIAMOND_ORE,
//     BLOCK_GRAPHITE,
//     BLOCK_WATER,
//     BLOCK_TALL_GRASS,
//     BLOCK_FLOWER,
//     BLOCK_ID_COUNT,
// };

enum block_face {
    BLOCK_FRONT,
    BLOCK_BACK,
    BLOCK_RIGHT,
    BLOCK_LEFT,
    BLOCK_TOP,
    BLOCK_BOTTOM,
    BLOCK_FACE_COUNT,
};


struct block_face_texture {
    vec2 top_right;
    vec2 top_left;
    vec2 bottom_left;
    vec2 bottom_right;
};

struct block_metadata {
    struct block_face_texture texture_data[BLOCK_FACE_COUNT];
    int solid;
    int opaque;
};

struct block_face_coord {
    vec3 front[2];
    vec3 back[2];
    vec3 left[2];
    vec3 right[2];
    vec3 top[2];
    vec3 bottom[2];
};

struct block_config_data {
    char* id;
    char* name;
    char* path;
    int solid;
    int opaque;
    struct block_face_coord texture_position;
    struct block_face_texture texture_coord[6];
};

struct block_config {
   struct block_config_data* data;
   size_t block_count;
   BLOCK_ID BLOCK_NONE;
   BLOCK_ID BLOCK_GRASS;
   BLOCK_ID BLOCK_STONE;
   BLOCK_ID BLOCK_ROCK;
   BLOCK_ID BLOCK_SAND;
   BLOCK_ID BLOCK_SNOW;
   BLOCK_ID BLOCK_WOOD;
   BLOCK_ID BLOCK_LEAF;
   BLOCK_ID BLOCK_ALUMINIUM_ORE;
   BLOCK_ID BLOCK_COAL_ORE;
   BLOCK_ID BLOCK_IRON_ORE;
   BLOCK_ID BLOCK_COPPER_ORE;
   BLOCK_ID BLOCK_GOLD_ORE;
   BLOCK_ID BLOCK_DIAMOND_ORE;
   BLOCK_ID BLOCK_GRAPHITE;
   BLOCK_ID BLOCK_WATER;
   BLOCK_ID BLOCK_TALL_GRASS;
   BLOCK_ID BLOCK_FLOWER;
};


void block_metadata_init();
int block_load_config(char* path, struct block_config* config);
