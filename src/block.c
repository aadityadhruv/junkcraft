#include "glad/glad.h"
#include "cglm/cglm.h"
#include <cjson/cJSON.h>
#include <junk/map.h>
#include <string.h>
#include "block.h"

struct block_config block_config;
void block_get_texture_coords(cJSON* block_texture, char* face, vec3 bl, vec3 tr);
void block_metadata_init() {
}
int block_load_config(char* path, struct block_config* bc) {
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

        //NOTE: we are pointing to malloc'd memory in this function,
        //which is never cleared so this should be fine but it feels like
        //a shitty hack
        if (cJSON_IsString(id)) blocks_config[i].id = id->valuestring;
        if (cJSON_IsString(name)) blocks_config[i].name = name->valuestring;
        if (cJSON_IsString(path)) blocks_config[i].path = path->valuestring;
        if (cJSON_IsBool(solid)) blocks_config[i].solid = solid->valueint;
        if (cJSON_IsBool(opaque)) blocks_config[i].opaque = opaque->valueint;

        cJSON* config = cJSON_GetObjectItem(block_config, "data");
        cJSON* texture_data = cJSON_GetObjectItem(config, "texture");

        block_get_texture_coords(texture_data, "front", blocks_config[i].texture_position.front[0], blocks_config[i].texture_position.front[1]);
        block_get_texture_coords(texture_data, "back", blocks_config[i].texture_position.back[0], blocks_config[i].texture_position.back[1]);
        block_get_texture_coords(texture_data, "left", blocks_config[i].texture_position.left[0], blocks_config[i].texture_position.left[1]);
        block_get_texture_coords(texture_data, "right", blocks_config[i].texture_position.right[0], blocks_config[i].texture_position.right[1]);
        block_get_texture_coords(texture_data, "top", blocks_config[i].texture_position.top[0], blocks_config[i].texture_position.top[1]);
        block_get_texture_coords(texture_data, "bottom", blocks_config[i].texture_position.bottom[0], blocks_config[i].texture_position.bottom[1]);

        fprintf(stderr, "Parsed config block: %s\n", blocks_config[i].id);
        fprintf(stderr, "Block Info: %s %s %d %d\n", blocks_config[i].name, blocks_config[i].path, blocks_config[i].solid, blocks_config[i].opaque);
        fprintf(stderr, "Coord Info\n");
        glm_vec3_print(blocks_config[i].texture_position.front[0], stderr);
        glm_vec3_print(blocks_config[i].texture_position.front[1], stderr);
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
    bc->BLOCK_TALL_GRASS = (BLOCK_ID)junk_map_get(&tmp, "block_tall_grass");
    bc->BLOCK_FLOWER = (BLOCK_ID)junk_map_get(&tmp, "block_flower");

    junk_map_destroy(&tmp);
    return 0;
}

void block_get_texture_coords(cJSON* block_texture, char* face, vec3 bl, vec3 tr) {
    cJSON* face_tex = cJSON_GetObjectItem(block_texture, face);
    cJSON* coord = cJSON_GetObjectItem(face_tex, "coord");
    if (cJSON_IsArray(coord)) {
        cJSON* bottom_left = cJSON_GetArrayItem(coord, 0);
        cJSON* top_right = cJSON_GetArrayItem(coord, 1);
        cJSON* c;
        int idx = 0;
        cJSON_ArrayForEach(c, bottom_left) {
            bl[idx] = c->valuedouble;
            idx += 1;
        }
        idx = 0;
        cJSON_ArrayForEach(c, top_right) {
            tr[idx] = c->valuedouble;
            idx += 1;
        }
    }
}
