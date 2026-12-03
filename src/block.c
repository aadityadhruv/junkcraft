#include "cglm/io.h"
#include "glad/glad.h"
#include "cglm/cglm.h"
#include <assert.h>
#include <cjson/cJSON.h>
#include <junk/map.h>
#include <string.h>
#include "block.h"

struct block_config block_config;
struct junk_map model_map;
void block_model_get_face(cJSON* face_coords, char* face, struct block_model_face* ret_face);
int block_load_models(char* path) {
    // Load Models 
    fprintf(stderr, "Loading model %s\n", path);
    FILE* file = fopen(path, "r");
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    rewind(file);
    char* buf = malloc(file_size + 1);
    memset(buf, 0, file_size + 1);
    fread(buf, file_size, 1, file);

    fprintf(stderr, "Parsing config %s\n", path);
    cJSON *json = cJSON_Parse(buf);
    if (json == NULL) {
        fprintf(stderr, "Could not parse models file!\n");
        return -1;
    }

    cJSON* models = cJSON_GetObjectItem(json, "models");
    cJSON* model;

    junk_map_init(&model_map);
    cJSON_ArrayForEach(model, models) {
        cJSON* key = cJSON_GetObjectItem(model, "name");
        if (!cJSON_IsString(key)) {
            fprintf(stderr, "Bad key in models file!\n");
            return -1;
        }
        struct block_model* m = calloc(1, sizeof(struct block_model));
        char* faces[BLOCK_FACE_COUNT] = {
            "front",
            "back",
            "right",
            "left",
            "top",
            "bottom"
        };
        for (size_t i = 0; i < BLOCK_FACE_COUNT; i++) {
            block_model_get_face(model, faces[i], &m->face_model[i]);
        }
        junk_map_insert(&model_map, key->valuestring, m);
    }
    return 0;
}


int block_load_config(char* path, char* models_path, struct block_config* bc) {
    // Load config
    fprintf(stderr, "Loading config %s\n", path);
    FILE* file = fopen(path, "r");
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    rewind(file);
    char* buf = malloc(file_size + 1);
    memset(buf, 0, file_size + 1);
    fread(buf, file_size, 1, file);

    fprintf(stderr, "Parsing config %s\n", path);
    cJSON *json = cJSON_Parse(buf);
    if (json == NULL) {
        fprintf(stderr, "Could not parse block config file!\n");
        return -1;
    }

    // Load models file
    block_load_models(models_path);

    cJSON* blocks = cJSON_GetObjectItem(json, "blocks");
    // First get number of blocks defined
    size_t block_count = cJSON_GetArraySize(blocks);
    // We reserve 1 extra slot for BLOCK_NONE
    struct block_config_data* blocks_config = calloc(block_count + 1, sizeof(struct block_config_data));

    cJSON* block_config;
    // Note we start at 1 here, because slot zero is reserved for BLOCK_NONE
    int i = 1;
    cJSON_ArrayForEach(block_config, blocks) {
        cJSON* id = cJSON_GetObjectItem(block_config, "id");
        cJSON* name = cJSON_GetObjectItem(block_config, "name");
        cJSON* path = cJSON_GetObjectItem(block_config, "path");
        cJSON* solid = cJSON_GetObjectItem(block_config, "solid");
        cJSON* opaque = cJSON_GetObjectItem(block_config, "opaque");
        cJSON* interactable = cJSON_GetObjectItem(block_config, "interactable");

        //NOTE: we are pointing to malloc'd memory in this function,
        //which is never cleared so this should be fine but it feels like
        //a shitty hack
        if (cJSON_IsString(id)) blocks_config[i].id = id->valuestring;
        if (cJSON_IsString(name)) blocks_config[i].name = name->valuestring;
        if (cJSON_IsString(path)) blocks_config[i].path = path->valuestring;
        if (cJSON_IsBool(solid)) blocks_config[i].solid = solid->valueint;
        if (cJSON_IsBool(opaque)) blocks_config[i].opaque = opaque->valueint;
        if (cJSON_IsBool(interactable)) blocks_config[i].interactable = interactable->valueint;

        cJSON* config = cJSON_GetObjectItem(block_config, "data");
        cJSON* model = cJSON_GetObjectItem(config, "model");
        if (cJSON_IsString(model)) {
            struct block_model* m = junk_map_get(&model_map, model->valuestring);
            if (m == NULL) {
            fprintf(stderr, "Failed to load models - no model for name %s!\n", model->valuestring);
            return -1;
            }
            blocks_config[i].model = m;
        } else {
            fprintf(stderr, "Failed to load models - bad model name!\n");
            return -1;
        }

        fprintf(stderr, "Parsed config block: %s\n", blocks_config[i].id);
        fprintf(stderr, "Block Info: %s %s %d %d\n", blocks_config[i].name, blocks_config[i].path, blocks_config[i].solid, blocks_config[i].opaque);
        fprintf(stderr, "Coord Info\n");
        i+= 1;
    }
    // After fetching all the config in memory, we can calculate the texture atlas coordinates
    float x_unit = 1.0f / BLOCK_FACE_COUNT;
    float y_unit = 1.0f / block_count;
    for (size_t i = 0; i < block_count; i++) {
        for (int j = BLOCK_FRONT; j < BLOCK_FACE_COUNT; j++) {
            float x_base = ((float)j / BLOCK_FACE_COUNT);
            float y_base = ((float)i / block_count); 
            vec2 top_right = { x_base + x_unit, y_base };
            vec2 top_left = { x_base, y_base };
            vec2 bottom_left = { x_base, y_base + y_unit };
            vec2 bottom_right = { x_base + x_unit, y_base + y_unit};
            memcpy(blocks_config[i + 1].texture_coord[j].top_left, top_left, sizeof(vec2));
            memcpy(blocks_config[i + 1].texture_coord[j].top_right, top_right, sizeof(vec2));
            memcpy(blocks_config[i + 1].texture_coord[j].bottom_left, bottom_left, sizeof(vec2));
            memcpy(blocks_config[i + 1].texture_coord[j].bottom_right, bottom_right, sizeof(vec2));
        }
    }


    // Prepare the block config to export
    struct junk_map tmp;
    junk_map_init(&tmp);
    for (size_t i = 1; i < block_count + 1; i++) {
        junk_map_insert(&tmp, blocks_config[i].id, (void*)i);
    }
    bc->data = blocks_config;
    bc->block_count = block_count + 1;

    bc->BLOCK_NONE = 0;
    bc->BLOCK_GRASS = (BLOCK_ID)junk_map_get(&tmp, "block_grass");
    bc->BLOCK_STONE = (BLOCK_ID)junk_map_get(&tmp, "block_stone");
    bc->BLOCK_ROCK = (BLOCK_ID)junk_map_get(&tmp, "block_rock");
    bc->BLOCK_SAND = (BLOCK_ID)junk_map_get(&tmp, "block_sand");
    bc->BLOCK_SNOW = (BLOCK_ID)junk_map_get(&tmp, "block_snow");
    bc->BLOCK_WOOD = (BLOCK_ID)junk_map_get(&tmp, "block_wood");
    bc->BLOCK_LEAF = (BLOCK_ID)junk_map_get(&tmp, "block_leaf");
    bc->BLOCK_ALUMINIUM_ORE = (BLOCK_ID)junk_map_get(&tmp, "block_aluminium_ore");
    bc->BLOCK_COAL_ORE = (BLOCK_ID)junk_map_get(&tmp, "block_coal_ore");
    bc->BLOCK_IRON_ORE = (BLOCK_ID)junk_map_get(&tmp, "block_iron_ore");
    bc->BLOCK_COPPER_ORE = (BLOCK_ID)junk_map_get(&tmp, "block_copper_ore");
    bc->BLOCK_GOLD_ORE = (BLOCK_ID)junk_map_get(&tmp, "block_gold_ore");
    bc->BLOCK_DIAMOND_ORE = (BLOCK_ID)junk_map_get(&tmp, "block_diamond_ore");
    bc->BLOCK_GRAPHITE = (BLOCK_ID)junk_map_get(&tmp, "block_graphite");
    bc->BLOCK_WATER = (BLOCK_ID)junk_map_get(&tmp, "block_water");
    bc->BLOCK_TALL_GRASS = (BLOCK_ID)junk_map_get(&tmp, "tall_grass");
    bc->BLOCK_FLOWER = (BLOCK_ID)junk_map_get(&tmp, "block_flower");

    junk_map_destroy(&tmp);
    return 0;
}

void block_model_get_face(cJSON* face_coords, char* face, struct block_model_face* ret_face) {
    cJSON* face_tex = cJSON_GetObjectItem(face_coords, face);
    cJSON* coord = cJSON_GetObjectItem(face_tex, "coord");
    if (cJSON_IsArray(coord)) {
        // Worth noting these locations only make sense 
        // for the front face, because the orientation thus ordering changes
        // for other faces
        cJSON* top_right = cJSON_GetArrayItem(coord, 0);
        cJSON* top_left = cJSON_GetArrayItem(coord, 1);
        cJSON* bottom_left = cJSON_GetArrayItem(coord, 2);
        cJSON* bottom_right = cJSON_GetArrayItem(coord, 3);
        cJSON* normal = cJSON_GetObjectItem(face_tex, "normal");
        cJSON* c;
        int idx = 0;
        assert(cJSON_GetArraySize(top_right) == 3);
        cJSON_ArrayForEach(c, top_right) {
            ret_face->top_right[idx] = c->valuedouble;
            idx += 1;
        }
        idx = 0;

        assert(cJSON_GetArraySize(top_left) == 3);
        cJSON_ArrayForEach(c, top_left) {
            ret_face->top_left[idx] = c->valuedouble;
            idx += 1;
        }
        idx = 0;

        assert(cJSON_GetArraySize(bottom_left) == 3);
        cJSON_ArrayForEach(c, bottom_left) {
            ret_face->bottom_left[idx] = c->valuedouble;
            idx += 1;
        }
        idx = 0;

        assert(cJSON_GetArraySize(bottom_right) == 3);
        cJSON_ArrayForEach(c, bottom_right) {
            ret_face->bottom_right[idx] = c->valuedouble;
            idx += 1;
        }
        idx = 0;

        assert(cJSON_GetArraySize(normal) == 3);
        cJSON_ArrayForEach(c, normal) {
            ret_face->normal[idx] = c->valuedouble;
            idx += 1;
        }
        idx = 0;
    }
}
