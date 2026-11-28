#include "random.h"
#include "chunk.h"
#include "util.h"
#include "world.h"
#include <junk/vector.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
extern int seed;
vec4 perlin_vecs_4d[] = {
    { -1,-1,-1,-1 },{ -1,-1,-1,0 },{ -1,-1,-1,1 },{ -1,-1,0,-1 },
    { -1,-1,0,0 },{ -1,-1,0,1 },{ -1,-1,1,-1 },{ -1,-1,1,0 },
    { -1,-1,1,1 },{ -1,0,-1,-1 },{ -1,0,-1,0 },{ -1,0,-1,1 },
    { -1,0,0,-1 },{ -1,0,0,0 },{ -1,0,0,1 },{ -1,0,1,-1 },
    { -1,0,1,0 },{ -1,0,1,1 },{ -1,1,-1,-1 },{ -1,1,-1,0 },
    { -1,1,-1,1 },{ -1,1,0,-1 },{ -1,1,0,0 },{ -1,1,0,1 },
    { -1,1,1,-1 },{ -1,1,1,0 },{ -1,1,1,1 },{ 0,-1,-1,-1 },
    { 0,-1,-1,0 },{ 0,-1,-1,1 },{ 0,-1,0,-1 },{ 0,-1,0,0 },
    { 0,-1,0,1 },{ 0,-1,1,-1 },{ 0,-1,1,0 },{ 0,-1,1,1 },
    { 0,0,-1,-1 },{ 0,0,-1,0 },{ 0,0,-1,1 },{ 0,0,0,-1 },
    { 0,0,0,0 },{ 0,0,0,1 },{ 0,0,1,-1 },{ 0,0,1,0 },
    { 0,0,1,1 },{ 0,1,-1,-1 },{ 0,1,-1,0 },{ 0,1,-1,1 },
    { 0,1,0,-1 },{ 0,1,0,0 },{ 0,1,0,1 },{ 0,1,1,-1 },
    { 0,1,1,0 },{ 0,1,1,1 },{ 1,-1,-1,-1 },{ 1,-1,-1,0 },
    { 1,-1,-1,1 },{ 1,-1,0,-1 },{ 1,-1,0,0 },{ 1,-1,0,1 },
    { 1,-1,1,-1 },{ 1,-1,1,0 },{ 1,-1,1,1 },{ 1,0,-1,-1 },
    { 1,0,-1,0 },{ 1,0,-1,1 },{ 1,0,0,-1 },{ 1,0,0,0 },
    { 1,0,0,1 },{ 1,0,1,-1 },{ 1,0,1,0 },{ 1,0,1,1 },
    { 1,1,-1,-1 },{ 1,1,-1,0 },{ 1,1,-1,1 },{ 1,1,0,-1 },
    { 1,1,0,0 },{ 1,1,0,1 },{ 1,1,1,-1 },{ 1,1,1,0 }
};

vec3 perlin_vecs_3d[] = { 
    { -1,-1,-1 },{ -1,-1,0 },{ -1,-1,1 },{ -1,0,-1 },
    { -1,0,0 },{ -1,0,1 },{ -1,1,-1 },{ -1,1,0 },
    { -1,1,1 },{ 0,-1,-1 },{ 0,-1,0 },{ 0,-1,1 },
    { 0,0,-1 },{ 0,0,0 },{ 0,0,1 },{ 0,1,-1 },
    { 0,1,0 },{ 0,1,1 },{ 1,-1,-1 },{ 1,-1,0 },
    { 1,-1,1 },{ 1,0,-1 },{ 1,0,0 },{ 1,0,1 },
    { 1,1,-1 },{ 1,1,0 },{ 1,1,1 },
};

// Perlin hash function
int permutation[] = {
    151, 160, 137, 91,  90,  15,  131, 13,  201, 95,  96,  53,  194, 233, 7,
    225, 140, 36,  103, 30,  69,  142, 8,   99,  37,  240, 21,  10,  23,  190,
    6,   148, 247, 120, 234, 75,  0,   26,  197, 62,  94,  252, 219, 203, 117,
    35,  11,  32,  57,  177, 33,  88,  237, 149, 56,  87,  174, 20,  125, 136,
    171, 168, 68,  175, 74,  165, 71,  134, 139, 48,  27,  166, 77,  146, 158,
    231, 83,  111, 229, 122, 60,  211, 133, 230, 220, 105, 92,  41,  55,  46,
    245, 40,  244, 102, 143, 54,  65,  25,  63,  161, 1,   216, 80,  73,  209,
    76,  132, 187, 208, 89,  18,  169, 200, 196, 135, 130, 116, 188, 159, 86,
    164, 100, 109, 198, 173, 186, 3,   64,  52,  217, 226, 250, 124, 123, 5,
    202, 38,  147, 118, 126, 255, 82,  85,  212, 207, 206, 59,  227, 47,  16,
    58,  17,  182, 189, 28,  42,  223, 183, 170, 213, 119, 248, 152, 2,   44,
    154, 163, 70,  221, 153, 101, 155, 167, 43,  172, 9,   129, 22,  39,  253,
    19,  98,  108, 110, 79,  113, 224, 232, 178, 185, 112, 104, 218, 246, 97,
    228, 251, 34,  242, 193, 238, 210, 144, 12,  191, 179, 162, 241, 81,  51,
    145, 235, 249, 14,  239, 107, 49,  192, 214, 31,  181, 199, 106, 157, 184,
    84,  204, 176, 115, 121, 50,  45,  127, 4,   150, 254, 138, 236, 205, 93,
    222, 114, 67,  29,  24,  72,  243, 141, 128, 195, 78,  66,  215, 61,  156,
    180,
    151, 160, 137, 91,  90,  15,  131, 13,  201, 95,  96,  53,  194, 233, 7,
    225, 140, 36,  103, 30,  69,  142, 8,   99,  37,  240, 21,  10,  23,  190,
    6,   148, 247, 120, 234, 75,  0,   26,  197, 62,  94,  252, 219, 203, 117,
    35,  11,  32,  57,  177, 33,  88,  237, 149, 56,  87,  174, 20,  125, 136,
    171, 168, 68,  175, 74,  165, 71,  134, 139, 48,  27,  166, 77,  146, 158,
    231, 83,  111, 229, 122, 60,  211, 133, 230, 220, 105, 92,  41,  55,  46,
    245, 40,  244, 102, 143, 54,  65,  25,  63,  161, 1,   216, 80,  73,  209,
    76,  132, 187, 208, 89,  18,  169, 200, 196, 135, 130, 116, 188, 159, 86,
    164, 100, 109, 198, 173, 186, 3,   64,  52,  217, 226, 250, 124, 123, 5,
    202, 38,  147, 118, 126, 255, 82,  85,  212, 207, 206, 59,  227, 47,  16,
    58,  17,  182, 189, 28,  42,  223, 183, 170, 213, 119, 248, 152, 2,   44,
    154, 163, 70,  221, 153, 101, 155, 167, 43,  172, 9,   129, 22,  39,  253,
    19,  98,  108, 110, 79,  113, 224, 232, 178, 185, 112, 104, 218, 246, 97,
    228, 251, 34,  242, 193, 238, 210, 144, 12,  191, 179, 162, 241, 81,  51,
    145, 235, 249, 14,  239, 107, 49,  192, 214, 31,  181, 199, 106, 157, 184,
    84,  204, 176, 115, 121, 50,  45,  127, 4,   150, 254, 138, 236, 205, 93,
    222, 114, 67,  29,  24,  72,  243, 141, 128, 195, 78,  66,  215, 61,  156,
    180
};

#define MIN(x, y) (x < y) ? x : y
#define MAX(x, y) (x > y) ? x : y
float _noise_2d(float x, float y);
float _noise_3d(float x1, float y1, float z1);
float _noise_4d(float x1, float x2, float y1, float y2);

float biome_base_sigmoid(float x) {
    float val = (1 / (1 + exp(20 * (-x + 0.4)))) - 0.7;
    val = MAX(0, val);
    return val;
}


float noise_rigid(float n) {
        float neg = (n > 0.5) ? (1.0f - n) : n;
        neg *= 2;
        return neg;
}

float fade(float t) {
    return t * t * t * (t * (t * 6 - 15) + 10); 
}
float noise_erosion(float x, float y, float z, float freq) {
    x = x / (WORLD_WIDTH * CHUNK_WIDTH);
    y = y / (WORLD_LENGTH * CHUNK_LENGTH);
    z = z / (CHUNK_HEIGHT);
    float z_freq = CHUNK_HEIGHT / 10.0f;
    float e = _noise_3d(freq * x, freq* y, z_freq * z);
    return e*e*e*e*e;
}
float noise_variety(float x, float y, float freq) {
    float unit_diameter = 2 * M_PI;
    x = x / (WORLD_WIDTH * CHUNK_WIDTH);
    y = y / (WORLD_LENGTH * CHUNK_LENGTH);
    float angle_x =  unit_diameter * x;
    float angle_y =  unit_diameter * y;
    float e = _noise_4d(freq * cosf(angle_x)/unit_diameter, freq* sinf(angle_x)/unit_diameter, freq* cosf(angle_y)/unit_diameter, freq* sinf(angle_y)/unit_diameter);
    return e;
}
float noise_heat(float x, float y) {
    float unit_diameter = 2 * M_PI;
    x = x / (WORLD_WIDTH * CHUNK_WIDTH);
    y = y / (WORLD_LENGTH * CHUNK_LENGTH);
    float angle_x =  unit_diameter * x;
    float angle_y =  unit_diameter * y;
    float freq = 2.0f;
    // Get heatmap
    float e = _noise_4d(freq * cosf(angle_x)/unit_diameter, freq* sinf(angle_x)/unit_diameter, freq* cosf(angle_y)/unit_diameter, freq* sinf(angle_y)/unit_diameter);
    return e*e;
}

float noise_terrain(float x, float y) {
    float unit_diameter = 2 * M_PI;
    x = x / (WORLD_WIDTH * CHUNK_WIDTH);
    y = y / (WORLD_LENGTH * CHUNK_LENGTH);
    float angle_x =  unit_diameter * x;
    float angle_y =  unit_diameter * y;
    // This one generates a big chunk of elevated terrain, so we have like a decently sized mountain range, but not everywhere
    // Number of noise iterations
    int num = 3;
    // Controls how much variation you get - we are spreading
    // points over a larger lattice when this goes up so we are influcenced by more vectors
    // It also really means how much of a freq*freq chunk falls under "one perlin block". 
    // For example, if freq = 1, then the whole world is 1 perlin block. 1,1 is top-right of world.
    // If freq became 4, then we have 4x4 perlin blocks.
    // Yet another way to think of it is how "big" a "continent" or "landblob" is - lower means spread
    // over larger area so bigger landblob
    float freq = 8.0f;
    // init amplitude
    float amp = 1.0f;
    // Denominator to normalize with
    float div = 0.0f;
    // Total h
    float h = 0.0f;
    
    // Layer 0: Continents - sharp rises and falls
    for (int i = 0; i < num; i++) {
        float continent = _noise_4d(freq * cosf(angle_x)/unit_diameter, freq* sinf(angle_x)/unit_diameter, freq* cosf(angle_y)/unit_diameter, freq* sinf(angle_y)/unit_diameter);
        div += amp;
        h += (amp * biome_base_sigmoid(continent));
        freq *= 2;
        amp /= 2;
    }
    h /= div;


    float con_weight = MIN(1.0f, (h / 0.3));
    //Layer 1: Add hills and bumps
    amp = 1.0f;
    div = 0.0f;
    freq = 2.0f;
    float hills_h = 0;
    for (int i = 0; i < num; i++) {
        float noise = _noise_4d(freq * cosf(angle_x)/unit_diameter, freq* sinf(angle_x)/unit_diameter, freq* cosf(angle_y)/unit_diameter, freq* sinf(angle_y)/unit_diameter);
        div += amp;
        // hills_h += (amp * (noise));
        float neg = noise_rigid(noise);
        if (hills_h == 0) {
            hills_h = amp * neg;
        } else {
            hills_h = lerp(hills_h, amp * neg, noise_variety(x, y, 64));
        }
        freq *= 2;
        amp /= 2;
    }
    // hills_h /= div;
    hills_h = MAX(0.0f, con_weight * hills_h * hills_h * hills_h * hills_h);
    hills_h *= 0.3;

    //Layer 2: Mountains
    amp = 1.0f;
    div = 0.0f;
    freq = 0.25;
    float mnt_h = 0;
    for (int i = 0; i < num; i++) {
        float noise = _noise_4d(freq * cosf(angle_x)/unit_diameter, freq* sinf(angle_x)/unit_diameter, freq* cosf(angle_y)/unit_diameter, freq* sinf(angle_y)/unit_diameter);
        div += amp;
        float base = (mnt_h == 0) ? 1.0f : mnt_h;
        float neg = noise_rigid(noise);
        mnt_h += (amp * (neg) * base);
        freq *= 2;
        amp /= 2;
    }
    mnt_h /= div;
    mnt_h = (mnt_h*mnt_h*mnt_h*mnt_h*mnt_h) * con_weight * 0.4;

    float ret = h + hills_h + mnt_h;
    if (ret >= 1.0f) fprintf(stderr, "BUG: Perlin terrain exceeded 1.0f, this should not happen%f\n", ret);
    return MIN(ret, 1.0f);

}

float noise_caves(float x, float y, float z) {
    x = x / (WORLD_WIDTH * CHUNK_WIDTH);
    y = y / (WORLD_LENGTH * CHUNK_LENGTH);
    z = z / (CAVE_GEN_LAYER);
    // Number of noise iterations
    int num = 3;
    // x and y init frequency
    float freq = WORLD_WIDTH*2;
    // z init frequency
    float z_freq = CAVE_GEN_LAYER / 10.0f;
    // init amplitude
    float amp = 1.0f;
    // Denominator to normalize with
    float div = 0.0f;
    // Total h
    float h = 0.0f;
    for (int i = 0; i < num; i++) {
        float noise = amp * _noise_3d(freq*x, freq*y, z_freq*z);
        div += amp;
        h += noise;
        freq /= 2;
        z_freq /= 2;
        amp *= 2;
    }
    h /= div;
    return sqrtf(sqrtf(sqrtf(h)));
}

float _noise_4d(float x1, float x2, float y1, float y2) {
    // Frequency
    vec4 gradients[16] = {  };
    vec4 distances[16] = {  };
    int counter = 0;
    
    vec4 point = { x1, x2, y1, y2 };
    // glm_vec4_print(point, stderr);
    for (int i = 0; i <= 1; i++) {
        for (int j = 0; j <= 1; j++) {
            for (int k = 0; k <= 1; k++) {
                for (int l = 0; l <= 1; l++) {
                    vec4 base = { (int)floorf(x1) + i, (int)floorf(x2) + j, (int)floorf(y1) + k, (int)floorf(y2) + l };
                    // srand(seed + ((base[0] * base[1]) + (base[2] * base[3])));
                    int px = base[0];
                    int py = base[1]; 
                    int pz = base[2];
                    int pw = base[3];
                    px &= 255;
                    py &= 255;
                    pz &= 255;
                    pw &= 255;
                    int idx = permutation[permutation[permutation[permutation[px] + py] + pz] + pw] % (sizeof(perlin_vecs_4d) / sizeof(vec4));
                    memcpy(gradients[counter], perlin_vecs_4d[idx], sizeof(vec4));
                    vec4 dist;
                    glm_vec4_sub(point, base, dist);
                    memcpy(distances[counter], dist, sizeof(vec4));
                    counter += 1;
                }
            }
        }
    }
    float dots[16];
    for (int i = 0; i < 16; i++) {
            glm_vec4_normalize(gradients[i]);
             glm_vec4_normalize(distances[i]);
            dots[i] = glm_vec4_dot(gradients[i], distances[i]);
            // fprintf(stderr, "dot: %f\n", dots[i]);
    }
    vec4 base = { floorf(x1), floorf(x2), floorf(y1), floorf(y2) };
    vec4 unit = { 0 };
    glm_vec4_sub(point, base, unit);
    // glm_vec4_normalize(point);
    float u1 = unit[0];
    float v1 = unit[1];
    float u2 = unit[2];
    float v2 = unit[3];
    u1 = fade(u1);
    v1 = fade(v1);
    u2 = fade(u2);
    v2 = fade(v2);
    float l_lerps[8];
    int lerp_counter = 0;
    for (int i = 0; i < 8; i++) {
        l_lerps[i] = lerp(dots[lerp_counter], dots[lerp_counter + 1], v2);
        lerp_counter += 2;
    }
    float k_lerps[4];
    lerp_counter = 0;
    for (int i = 0; i < 4; i++) {
        k_lerps[i] = lerp(l_lerps[lerp_counter], l_lerps[lerp_counter + 1], u2);
        lerp_counter += 2;
    }
    float j_lerps[2];
    lerp_counter = 0;
    for (int i = 0; i < 2; i++) {
        j_lerps[i] = lerp(k_lerps[lerp_counter], k_lerps[lerp_counter + 1], v1);
        lerp_counter += 2;
    }
    float i_lerp = lerp(j_lerps[0], j_lerps[1], u1);
    return ((i_lerp + 1) / 2.0f);
}

float _noise_3d(float x1, float y1, float z1) {
    // Frequency
    vec3 gradients[8] = {  };
    vec3 distances[8] = {  };
    int counter = 0;
    
    vec4 point = { x1, y1, z1 };
    for (int i = 0; i <= 1; i++) {
        for (int j = 0; j <= 1; j++) {
            for (int k = 0; k <= 1; k++) {
                vec3 base = { (int)floorf(x1) + i, (int)floorf(y1) + j, (int)floorf(y1) + k };
                int px = base[0];
                int py = base[1]; 
                int pz = base[2];
                px &= 255;
                py &= 255;
                pz &= 255;
                int idx = permutation[permutation[permutation[px] + py] + pz] % (sizeof(perlin_vecs_3d) / sizeof(vec3));
                memcpy(gradients[counter], perlin_vecs_3d[idx], sizeof(vec3));
                vec3 dist;
                glm_vec3_sub(point, base, dist);
                memcpy(distances[counter], dist, sizeof(vec3));
                counter += 1;
            }
        }
    }
    float dots[8];
    for (int i = 0; i < 8; i++) {
            glm_vec3_normalize(gradients[i]);
             glm_vec3_normalize(distances[i]);
            dots[i] = glm_vec3_dot(gradients[i], distances[i]);
    }
    vec3 base = { floorf(x1), floorf(y1), floorf(z1) };
    vec3 unit = { 0 };
    glm_vec3_sub(point, base, unit);
    // glm_vec3_normalize(point);
    float u1 = unit[0];
    float v1 = unit[1];
    float w1 = unit[2];
    u1 = fade(u1);
    v1 = fade(v1);
    w1 = fade(w1);
    float k_lerps[4];
    int lerp_counter = 0;
    for (int i = 0; i < 4; i++) {
        k_lerps[i] = lerp(dots[lerp_counter], dots[lerp_counter + 1], w1);
        lerp_counter += 2;
    }
    float j_lerps[2];
    lerp_counter = 0;
    for (int i = 0; i < 2; i++) {
        j_lerps[i] = lerp(k_lerps[lerp_counter], k_lerps[lerp_counter + 1], v1);
        lerp_counter += 2;
    }
    float i_lerp = lerp(j_lerps[0], j_lerps[1], u1);
    return ((i_lerp + 1) / 2.0f);
}

float _noise_2d(float x, float y) {
    int cx = x / CHUNK_WIDTH;
    int cy = y / CHUNK_LENGTH;
    vec2 chunk_coords = { cx, cy };
    vec2 local_coords = { x - cx*CHUNK_WIDTH, y - cy*CHUNK_LENGTH };
    // Frequency
    vec2 gradients[4] = {  };
    int counter = 0;

    // Order - bottom left, top left, bottom right, top right
    for (int i = 0; i <= 1; i++) {
        for (int j = 0; j <= 1; j++) {
            int wx = (int)(chunk_coords[0] + i) % (WORLD_WIDTH - 1);
            int wy = (int)(chunk_coords[1] + j) % (WORLD_LENGTH - 1);
            srand(seed +  wx * wy);
            vec2  g = { rand(), rand() };
            memcpy(gradients[counter], g, sizeof(vec2));
            counter += 1;
        }
    }
    vec2 distances[4] = { 
        { local_coords[0], local_coords[1] }, //bottom left
        { local_coords[0], local_coords[1] - CHUNK_LENGTH }, // top left
        { local_coords[0] - CHUNK_WIDTH, local_coords[1] }, // bottom right
        { local_coords[0] - CHUNK_WIDTH, local_coords[1] - CHUNK_LENGTH }, //top right
    };
    float dots[4];
    for (int i = 0; i < 4; i++) {
            glm_vec2_normalize(gradients[i]);
             glm_vec2_normalize(distances[i]);
            dots[i] = glm_vec2_dot(gradients[i], distances[i]);
    }
    float u = local_coords[0] / CHUNK_WIDTH;
    float v = local_coords[1] / CHUNK_LENGTH;
    u = fade(u);
    v = fade(v);
    float y1 = lerp(dots[0], dots[1], v);
    float y2 = lerp(dots[2], dots[3], v);
    float average = lerp(y1, y2, u);
    return ((average + 1) / 2.0f);
}
