#pragma once
#include "player.h"
#include "window.h"
#include "text.h"
#include "clock.h"
#include <SDL2/SDL_stdinc.h>
#include "shader.h"
// CHUNK_DISTANCE is essentially render distance, it shows you how many chunks
// around the user you can see
// The number of loaded chunks can be determined as follows:
// We want a square around player->curr_chunk, and a side of the square will be 1
// (center chunk) + 2 * CHUNK_DISTANCE (either side of center)
// loaded chunks = (1 + CHUNK_DISTANCE * 2)^2
#define CHUNK_DISTANCE 12

struct engine {
    struct window* window;
    struct junk_vector shaders;
    struct player player;
    struct texture* texture;
    struct texture* item_texture;
    struct text* text;
    struct clock* clk;
    int chunk_load_mask[WORLD_WIDTH][WORLD_LENGTH];
    int game_loop;
    struct world* world;
    int server_socket;
    char* ip;
    char* port;
    int server_input_socket;
    pthread_t engine_sync_thread;
    int64_t uuid;
    const Uint8* numkeys;
};

/**
 * Initalize the Engine, a struct that oversees the rest of the components in the game
 * @param @out engine The engine struct to store data in
 * @param ip connect to target IP
 * @param port target port
 * @return 0 on success
 */
int engine_init(struct engine *engine, char* ip, char* port);


/**
 * Take all objects in the engine, apply the shader pipeline and draw on the window
 * Apply chunk and player/camera updates as well. This is the main game loop
 *
 * @param engine The target engine
 */
void engine_start(struct engine* engine);

void engine_client_update_world(struct engine* engine);
void* engine_sync(void* buf);
