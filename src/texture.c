#include "texture.h"
#include "block.h"
#include "cglm/io.h"
#include "cglm/vec2.h"
#include "util.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"
#include <stdlib.h>
#include <string.h>



extern struct block_config block_config;

char* items[] = {
    "items/001_grass_item.png",
    "items/002_stone_item.png",
    "items/003_rock_item.png",
    "items/004_sand_item.png",
    "items/005_snow_item.png",
    "items/006_wood_item.png",
    "items/007_leaf_item.png",
    "items/015_water_item.png",
};

void texture_init(struct texture** texture) {
    *texture = malloc(sizeof(struct texture));
    memset(*texture, 0, sizeof(struct texture));
}

void texture_load_items(struct texture* texture) {
    unsigned char* texture_data = NULL;
    int atlas_width = 32;
    int total_buffer_size = 0;
    vec2 atlas_size = { atlas_width,  0 };
    int textures_len = sizeof(items)/sizeof(char*);
    for (int i = 0; i < textures_len; i++) {
        int width, height, nr_channels;
        unsigned char *data = stbi_load(items[i], &width, &height, &nr_channels, 0);
        int data_size = width * height * nr_channels;
        texture_data = realloc(texture_data, total_buffer_size + data_size);
        memcpy(texture_data + total_buffer_size, data, data_size);
        atlas_size[1] += height;
        total_buffer_size += data_size;
        stbi_image_free(data);
    fprintf(stderr, "Item load %s\n", items[i]);
    }
    create_texture(&texture->_tbo, texture_data, atlas_size);
    fprintf(stderr, "Loaded all items\n");
    glm_vec2_print(atlas_size, stderr);
}
void texture_load(struct texture* texture) {
    unsigned char* texture_data = NULL;
    int atlas_width = 192;
    int total_buffer_size = 0;
    vec2 atlas_size = { atlas_width,  0 };
    for (int i = 0; i < block_config.block_count; i++) {
        int width, height, nr_channels;
        unsigned char *data = stbi_load(block_config.data[i].path, &width, &height, &nr_channels, 0);
        int data_size = width * height * nr_channels;
        texture_data = realloc(texture_data, total_buffer_size + data_size);
        memcpy(texture_data + total_buffer_size, data, data_size);
        atlas_size[1] += height;
        total_buffer_size += data_size;
        stbi_image_free(data);
    fprintf(stderr, "Texture load %s\n", block_config.data[i].path);
    }
    create_texture(&texture->_tbo, texture_data, atlas_size);
    fprintf(stderr, "Loaded all textures\n");
}

void texture_use(struct texture* texture) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture->_tbo);
}
