#pragma once
/**
 * All thanks to:
 * https://www.redblobgames.com/maps/terrain-from-noise/
 * https://adrianb.io/2014/08/09/perlinnoise.html
 *
 */
float noise_terrain(float x, float y);
float noise_biome(float x, float y);
float noise_heat(float x, float y);
float noise_caves(float x, float y, float z);
float noise_variety(float x, float y, float freq);
float noise_erosion(float x, float y, float z, float freq);
