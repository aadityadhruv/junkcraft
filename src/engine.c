#include "engine.h"
#include "cglm/vec3.h"
#include "player.h"
#include "protocol.h"
#include "junk/network.h"
#include "block.h"
#include "cglm/cglm.h"
#include "poll.h"
#include "clock.h"
#include "config.h"
#include "chunk.h"
#include "input.h"
#include "shader.h"
#include "text.h"
#include "texture.h"
#include "window.h"
#include "world.h"
#include <SDL2/SDL_render.h>
#include <junk/vector.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/poll.h>
#include <time.h>


int engine_init(struct engine *engine, char* ip, char* port) {
    // Setup the Window
    struct window* window = malloc(sizeof(struct window));
    memset(window, 0, sizeof(struct window));
    if (window_init(window) != 0) {
        free(window);
        return -1;
    }
    engine->window = window;

    // Setup Shader pipeline
    junk_vector_init(&(engine->shaders));
    struct shader* shader;
    struct shader* debug_shader;
    struct shader* ui_shader;
    struct shader* text_shader;
    struct shader* sky_shader;
    shader_init(&shader);
    shader_init(&debug_shader);
    shader_init(&ui_shader);
    shader_init(&text_shader);
    shader_init(&sky_shader);
    fprintf(stderr, "Loading shaders...\n");
    char* shaders[2] = { "shaders/vertex.glsl", "shaders/fragment.glsl" };
    char* debug_shaders[2] = { "shaders/vertex_debug.glsl", "shaders/fragment_debug.glsl" };
    char* ui_shaders[2] = { "shaders/vertex_ui.glsl", "shaders/fragment_ui.glsl" };
    char* text_shaders[2] = { "shaders/vertex_text.glsl", "shaders/fragment_text.glsl" };
    char* sky_shaders[2] = { "shaders/vertex_sky.glsl", "shaders/fragment_sky.glsl" };
    shader_add(shader, shaders[0], shaders[1]);
    shader_add(debug_shader, debug_shaders[0], debug_shaders[1]);
    shader_add(ui_shader, ui_shaders[0], ui_shaders[1]);
    shader_add(text_shader, text_shaders[0], text_shaders[1]);
    shader_add(sky_shader, sky_shaders[0], sky_shaders[1]);
    JUNK_VECTOR_INSERT(&engine->shaders, shader);
    JUNK_VECTOR_INSERT(&engine->shaders, debug_shader);
    JUNK_VECTOR_INSERT(&engine->shaders, ui_shader);
    JUNK_VECTOR_INSERT(&engine->shaders, text_shader);
    JUNK_VECTOR_INSERT(&engine->shaders, sky_shader);
    fprintf(stderr, "Shaders compiled and loaded\n");


    // Load Textures
    texture_init(&engine->texture);
    texture_load(engine->texture);
    texture_init(&engine->item_texture);
    texture_load_items(engine->item_texture);
    block_metadata_init();
    item_metadata_init();
    item_load();

    // Load text data
    if (text_init(&engine->text) != 0) {
        perror("Failed to load text subsystem!");
        return -1;
    }


    // Load clock
    if (clock_init(&engine->clk) != 0) {
        perror("Failed to load clock!");
        return -1;
    }


    // Setup player
    vec3 pos = { 1.0f, 200.0f, -1.0f };
    player_data_init(pos, &engine->player.data);
    memcpy(&engine->player.target, &engine->player.data, sizeof(engine->player.target));
    junk_vector_init(&engine->player.stream);
    pthread_mutex_init(&engine->player.stream_lock, 0);
    player_load(&engine->player);

    // Setup chunk_load_mask
    memset(engine->chunk_load_mask, 0, sizeof(engine->chunk_load_mask));

    // Setup root chunk
    struct world* world = malloc(sizeof(struct world));
    memset(world, 0, sizeof(struct world));
    // world_init(1, &world);
    engine->world = world;
    int sock = junk_tcp_ipv4_connect(ip, port);
    if (sock == -1) {
        fprintf(stderr, "Failed to connect\n");
        return -1;
    }
    engine->server_socket = sock;

    int input_sock = junk_udp_ipv4_socket();
    if (input_sock == -1) {
        fprintf(stderr, "Couldn't connect UDP\n");
        return -1;
    }
    engine->ip = ip;
    engine->port = port;
    engine->server_input_socket = input_sock;
    // Get the init_pkt and store the UUID. This will be re-used if disconnects
    // happen
    struct SSP init_pkt = { };
    ssp_recv(&init_pkt, sock);
    engine->uuid = init_pkt.client_uuid;
    fprintf(stderr, "Got init packet: %ld\n", init_pkt.client_uuid);
    fprintf(stderr, "got back: size: %d\n", init_pkt.data_size);


    pthread_create(&engine->engine_sync_thread, NULL, engine_sync, (void*)engine);
    // Final step - Start the game
    engine->game_loop = 1;
    const Uint8* numkeys = SDL_GetKeyboardState(NULL);
    engine->numkeys = numkeys;
    return 0;
}
void engine_client_update_player(struct engine* engine, int32_t timestamp) {

    // Skip all events that are older than what we're getting from the server


    struct player_data tmp = {};
    struct player_data* data = &engine->player.data;
    struct player_data* target = &engine->player.target;
    player_data_recv(&tmp, engine->server_socket);
    // To improve player experience, we lerp between
    // recv data and curr simulated data, this means
    // we slowly move "towards" server side truth
    // 0.01f is to prevent nan error is pos/vel/accel is zero
    data->curr = tmp.curr;
    memcpy(data->items, tmp.items, sizeof(data->items));
    // Re-apply all physics onto the server side player data
    pthread_mutex_lock(&engine->player.stream_lock);
    struct ESP* esp = ((struct ESP*)junk_vector_get(&engine->player.stream, 0));
    // fprintf(stderr, "Queued %d events\n", junk_vector_length(&engine->player.stream));
    while (1) {
        // Queue empty, we're up to date
        if (esp == NULL) {
            break;
        }
        if (timestamp >= esp->timestamp) {
            free(junk_vector_pop(&engine->player.stream, 0));
            esp = ((struct ESP*)junk_vector_get(&engine->player.stream, 0));
            continue;
        }
        break;
    };
    for (int i = 0; i < junk_vector_length(&engine->player.stream); i++) {
        struct ESP* esp = ((struct ESP*)junk_vector_get(&engine->player.stream, i));
        input_server_process(&tmp, engine->world, esp, 1 / 60.0f);
    }
    pthread_mutex_unlock(&engine->player.stream_lock);

    memcpy(target->position, tmp.position, sizeof(target->position));
    memcpy(target->velocity, tmp.velocity, sizeof(target->velocity));
    memcpy(target->accel, tmp.accel, sizeof(target->accel));
    memcpy(target->direction, tmp.direction, sizeof(target->direction));
}
void engine_client_update_world(struct engine* engine) {
    struct chunk_data chunk = {};
    chunk_data_recv(&chunk, engine->server_socket);
    struct chunk* c = engine->world->chunks[(int)chunk.coord[0]][(int)chunk.coord[1]];
    // Chunk not created, malloc memory for it
    if (c == NULL) {
        c = malloc(sizeof(struct chunk));
        memset(c, 0, sizeof(struct chunk));
    }
    memcpy(&c->data, &chunk, sizeof(struct chunk_data));
    c->data.dirty = 1;
    engine->world->chunks[(int)chunk.coord[0]][(int)chunk.coord[1]] = c;
}

void* engine_sync(void* buf) {
    //TODO: Poll server side for updates
    // If we get chunk syncs, clear current chunk memory, update, reload
    // If we get player data, update. Should be much simpler than this since
    // all of this will run server-side
    // you will ALWAYS get a SSP "header" + data packet. This way, you don't 
    // have to keep spinning here. Poll for any data, process, move on
    // This could be run in a separate thread
    //
    struct engine* engine = (struct engine*) buf;
    
    struct pollfd pfd = {
        .events = POLLIN,
        .fd = engine->server_socket
    };
    while (1) {
        if (poll(&pfd, 1, 0) > 0) {
            struct SSP recv = { };
            ssp_recv(&recv, engine->server_socket);
            switch (recv.id) {
                case SSP_CHUNK_SYNC:
                    engine_client_update_world(engine);
                    break;
                case SSP_PLAYER_DATA:
                    engine_client_update_player(engine, recv.timestamp);
                    break;
                default:
                    fprintf(stderr, "BAD SSP\n");
                    break;
            }
        }
    }
    return NULL;
}

void engine_update(struct engine* engine) {
    int curr_chunk[2] = { (int)floorf(engine->player.data.position[0] / (float)CHUNK_WIDTH), (int)floorf(-engine->player.data.position[2] / (float)CHUNK_LENGTH) };
    memcpy(engine->player.data.chunk_coords, curr_chunk, sizeof(curr_chunk));
    // unload chunks that must be unloaded, based on the chunk_load_mask
    for (int i = 0; i < WORLD_WIDTH; i++) {
        for (int j = 0; j  < WORLD_LENGTH; j++) {
            struct chunk* chunk = {0};
            int chunk_coord[2] = { i, j };
            world_get_chunk_no_gen(engine->world, chunk_coord, &chunk);
            // We have a chunk
            if (chunk != NULL) {
                // if (engine->chunk_load_mask[i][j] == 1) {
                //     chunk_load(engine->world, chunk, chunk_coord);
                // }
                if (engine->chunk_load_mask[i][j] == 0) {
                    if (chunk->graphics.loaded == 1) {
                        // fprintf(stderr, "unloaded %d %d\n", chunk_coord[0], chunk_coord[1]);
                        chunk_unload(chunk);
                    }
                    // Client no longer needs to render this, let's remove it
                    // TODO: bad free apparently, need to fix this
                    // free(chunk);
                }
            }
        }
    }
    // Clear chunk_load_mask after unloading relevant chunks. This will
    // be repopulated on the next frame
    memset(engine->chunk_load_mask, 0, sizeof(engine->chunk_load_mask));
    // Reload a chunk if it is dirty
    for (int i = -CHUNK_DISTANCE; i <= CHUNK_DISTANCE; i++) {
        for (int j = -CHUNK_DISTANCE; j  <= CHUNK_DISTANCE; j++) {
            struct chunk* chunk = {0};
            int chunk_coord[2] = { curr_chunk[0] + i, curr_chunk[1] + j  };
            world_get_chunk_no_gen(engine->world, chunk_coord, &chunk);
            if (chunk != NULL && chunk->data.generated_structures == 1 && chunk->data.dirty) {
                // TODO: At high chunk distances, this is called hundreds of times
                // because each tree gen is a block place which marks chunk as dirty. 
                // So the same chunk gets unloaded/loaded even before the chunk is "ready"
                // This is fine in the current state because we do not render until we are
                // fully generated (chunk->generated_structures == 1). But it is something to keep in mind
                // fprintf(stderr, "unloaded %d %d\n", chunk_coord[0], chunk_coord[1]);
                chunk_unload(chunk);
                // chunk_load(engine->world, chunk, chunk_coord);
                chunk->data.dirty = 0;
            }
        }
    }

}

void engine_debug(struct engine* engine, struct shader* text_shader, float fps) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        shader_use(text_shader);
        char frames[40];
        memset(frames, 0, 20);
        int l  = snprintf(frames, 40, "FPS: %d", (int)fps);
        text_draw(engine->text, text_shader, frames, 0.0f, SCREEN_HEIGHT * 9.0f/10.0f, 1.0f, l);
        l  = snprintf(frames, 40, "Chunk:[%d, %d]",engine->player.data.chunk_coords[0], engine->player.data.chunk_coords[1]);
        text_draw(engine->text, text_shader, frames, 0.0f, SCREEN_HEIGHT * 8.0f/10.0f, 1.0f, l);
        l  = snprintf(frames, 40, "Position :[%.2f, %.2f, %.2f]",
                (double)engine->player.data.position[0],
                (double)engine->player.data.position[1],
                (double)engine->player.data.position[2]);
        text_draw(engine->text, text_shader, frames, 0.0f, SCREEN_HEIGHT * 7.0f/10.0f, 1.0f, l);
        glDisable(GL_BLEND);
}

void engine_start(struct engine* engine) {
    float frames = 0;
    time_t frame_last_time = time(NULL);
    float fps = 0.0;
    struct timespec last_update;
    float ticks_per_second = 60;
    struct timespec last_tick_update;
    clock_gettime(CLOCK_MONOTONIC, &last_update);
    clock_gettime(CLOCK_MONOTONIC, &last_tick_update);
    while (engine->game_loop) {
        time_t now = time(NULL);
        time_t diff = now - frame_last_time;
        struct timespec curr;
        clock_gettime(CLOCK_MONOTONIC, &curr);
        double dt = (double)(curr.tv_sec - last_update.tv_sec) + ((double)(curr.tv_nsec - last_update.tv_nsec) / ((double) 1000000000));
        clock_gettime(CLOCK_MONOTONIC, &last_update);
        if (diff >= 1.0l) {
            fps = frames / (float)diff;
            frames = 0;
            frame_last_time = now;
        }

        clock_tick(engine->clk, dt);
        vec3 sky_color;
        clock_get_sky_color(engine->clk, sky_color);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        glClearColor(sky_color[0], sky_color[1], sky_color[2], 1.0f);
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glEnable(GL_STENCIL_TEST);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);
        //glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);
        struct shader* default_shader = junk_vector_get(&engine->shaders, 0);
        struct shader* debug_shader = junk_vector_get(&engine->shaders, 1);
        struct shader* ui_shader = junk_vector_get(&engine->shaders, 2);
        struct shader* text_shader = junk_vector_get(&engine->shaders, 3);
        struct shader* sky_shader = junk_vector_get(&engine->shaders, 4);
        // =============== INPUT AND PHYSICS ===============
        // Update engine managed objects
        input_process(engine);
        double tick_dt = (double)(curr.tv_sec - last_tick_update.tv_sec) + ((double)(curr.tv_nsec - last_tick_update.tv_nsec) / ((double) 1000000000));
        if (tick_dt >= (1.0f / ticks_per_second)) {
            input_server_process(&engine->player.target, engine->world, &engine->player.action, tick_dt);
            input_send_mask(engine);
            player_physics(&engine->player.target, engine->world, tick_dt);
            engine_update(engine);
            clock_gettime(CLOCK_MONOTONIC, &last_tick_update);
        }

        player_interpolate(&engine->player.data, &engine->player.target);

        // =============== DRAW ======================
        // Draw sky objects
        glDisable(GL_DEPTH_TEST);
        shader_use(sky_shader);
        player_update(&engine->player, sky_shader);
        clock_draw(engine->clk, &engine->player, sky_shader);
        glEnable(GL_DEPTH_TEST);
        // Draw player related data using debug_shader
        shader_use(debug_shader);
        // Set perspective and view matrix
        player_update(&engine->player, debug_shader);
        player_draw(&engine->player, engine->world, debug_shader);
        // Switch to regular shader
        shader_use(default_shader);
        // Use the regular block texture map
        texture_use(engine->texture);
        float light_intensity = clock_get_light_intensity(engine->clk);
        vec3 light_color = { light_intensity, light_intensity, light_intensity };
        set_uniform_vec3("light_color", default_shader, light_color);
        player_update(&engine->player, default_shader);
        // Set the position of the player in the default shader so the fog
        // can be calculated in the shader itself
        set_uniform_vec3("player_position", default_shader, engine->player.data.position);
        // Allow Blending for stuff like water
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        const int num_chunks = (CHUNK_DISTANCE*2 + 1)*(CHUNK_DISTANCE*2 + 1);
        vec3 sorted_chunks[num_chunks];
        int index = 0;
        for (int i = -CHUNK_DISTANCE; i <= CHUNK_DISTANCE; i++) {
            for (int j = -CHUNK_DISTANCE; j <= CHUNK_DISTANCE; j++) {
                int chunk_coord[2] = { engine->player.data.chunk_coords[0] + i, engine->player.data.chunk_coords[1] + j };
                vec2 chunk_center = { chunk_coord[0] * CHUNK_WIDTH + CHUNK_WIDTH/2.0f, chunk_coord[1] * CHUNK_LENGTH + CHUNK_LENGTH/2.0f };
                vec2 player_2d_pos = { engine->player.data.position[0], -engine->player.data.position[2] };
                float distance = glm_vec2_distance(player_2d_pos, chunk_center);
                sorted_chunks[index][0] = chunk_coord[0];
                sorted_chunks[index][1] = chunk_coord[1];
                sorted_chunks[index][2] = distance;
                index += 1;
            }
        }
        sorted_chunks[num_chunks - 1][0] = engine->player.data.chunk_coords[0];
        sorted_chunks[num_chunks - 1][1] = engine->player.data.chunk_coords[1];
        sorted_chunks[num_chunks - 1][2] = 0.0f;
        for (int i = 1; i < num_chunks; i++) {
            for (int j = i; j > 0; j--) {
                if (sorted_chunks[j - 1][2] < sorted_chunks[j][2]) {
                    vec3 tmp;
                    memcpy(tmp, sorted_chunks[j], sizeof(vec3));
                    memcpy(sorted_chunks[j], sorted_chunks[j - 1], sizeof(vec3));
                    memcpy(sorted_chunks[j - 1], tmp, sizeof(vec3));
                }
            }
        }
        for (int i = 0; i < num_chunks; i++) {
            // fprintf(stderr, "length: %f\n", sorted_chunks[i][2]);
            struct chunk* chunk = {0};
            int chunk_coord[2] = { sorted_chunks[i][0], sorted_chunks[i][1] };
            world_get_chunk_no_gen(engine->world, chunk_coord, &chunk);
            // If chunk is not genarated yet, skip for now. It will be loaded in the world chunk loading
            // queues
            if (chunk == NULL) continue;
            vec2 frustum_check_chunk_coord = { (float)chunk_coord[0], (float)chunk_coord[1] };
            //TODO: Frustum check is bugged (?) it's causing weird artifacts when structures
            // are also generated.... no idea whether bug is structure gen side or frustum check side
            // but disabling this fixes it
            int real_coord[2];
            world_get_chunk_real_coord(engine->world, chunk_coord, real_coord);
            if (1 || player_is_point_in_frustum(&engine->player, frustum_check_chunk_coord)) {
                if (chunk->graphics.loaded == 0) {
                    chunk_load(engine->world, chunk, chunk_coord);
                }
                engine->chunk_load_mask[real_coord[0]][real_coord[1]] = 1;
                chunk_draw(chunk, default_shader, engine->texture);
            } else {
                engine->chunk_load_mask[real_coord[0]][real_coord[1]] = 0;
            }
        }
        glDisable(GL_BLEND);
        // Second pass of "no depth" draws
        // UI and text need to be in front
        glDisable(GL_DEPTH_TEST);
        engine_debug(engine, text_shader, fps);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        shader_use(ui_shader);
        texture_use(engine->item_texture);
        player_draw_ui(&engine->player, ui_shader);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);

        SDL_GL_SwapWindow(engine->window->window);
        frames += 1;
    }
}
