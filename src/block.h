#pragma once
#include "cglm/cglm.h"
#include "cjson/cJSON.h"
#include "junk/map.h"

typedef uint16_t BLOCK_ID;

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

struct block_model_face {
    vec3 top_right;
    vec3 top_left;
    vec3 bottom_left;
    vec3 bottom_right;
    vec3 normal;
};
struct block_model {
    struct block_model_face face_model[BLOCK_FACE_COUNT];
};

struct block_config_data {
    char* id;
    char* name;
    char* path;
    int solid;
    int interactable;
    int opaque;
    struct block_face_texture texture_coord[BLOCK_FACE_COUNT];
    struct block_model* model;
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


int block_load_config(char* path, char* models_path, struct block_config* config);
