shader_type canvas_item;
// Grass, path and water in one pass. The border between them comes from a small map of the terrain
// (one texel per tile, filtered) plus noise, so it is round and ragged and not a staircase of tiles.
uniform sampler2D terrain : filter_linear, repeat_disable; // r path, g water, b shade of trees, a depth of the water
uniform vec2 map_size = vec2(38.0, 32.0);
uniform vec3 grass_tint;
uniform vec3 path_tint;
uniform vec3 soil_tint;
uniform float wet = 0.0;
varying vec2 at;
varying flat float own;

void vertex() {
	at = VERTEX;
	own = COLOR.r;
}

float hash(vec2 c) {
	vec3 v = fract(vec3(c.xyx) * vec3(0.1031, 0.1030, 0.0973));
	v += dot(v, v.yzx + 33.33);
	return fract((v.x + v.y) * v.z);
}

float noise(vec2 p) {
	vec2 i = floor(p);
	vec2 f = p - i;
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

const float COLUMN = 32.0 / 224.0; // one terrain of tiles.png, in UV

void fragment() {
	vec2 p = (floor(at * 2.0) + 0.5) * 0.5;   // art pixels
	vec4 map = texture(terrain, p / 16.0 / map_size);
	vec2 cell = p / 16.0;
	float patchy = sin(cell.x * 0.63 + sin(cell.y * 0.55)) * cos(cell.y * 0.88);
	if (own > 0.5) {  // dug soil keeps its square edge
		COLOR = vec4(texture(TEXTURE, UV + vec2(COLUMN * 2.0, 0.0)).rgb * mix(soil_tint, vec3(1.0), 0.26 + patchy * 0.055), 1.0);
	} else {
		float rag = (noise(p * 0.32) - 0.5) * 0.34 + (hash(floor(p * 2.0)) - 0.5) * 0.06;
		float path = map.r + rag - 0.5;
		float water = map.g + rag * 0.6 - 0.5;
		vec3 grass = texture(TEXTURE, UV + vec2(COLUMN * 0.0, 0.0)).rgb * mix(grass_tint, vec3(1.0), 0.51 + patchy * 0.045) * (1.0 - map.b * 0.34);
		vec3 dirt = texture(TEXTURE, UV + vec2(COLUMN * 1.0, 0.0)).rgb * mix(path_tint, vec3(1.0), 0.22 + patchy * 0.058) * (1.0 - 0.15 * wet);
		vec3 c = grass;
		if (path > 0.0) {
			c = dirt * (path < 0.05 ? 0.80 : 1.0);         // the shadow of the turf's edge
		} else if (path > -0.06) {
			c = grass * 1.16;                              // tips of grass over the path
		}
		if (water > -0.13 && water <= 0.0) {
			c = dirt * (water < -0.10 ? 0.72 : 0.94);      // a muddy bank
		} else if (water > 0.0) {
			float depth = map.a;
			vec2 drift = vec2(TIME * 1.6, TIME * 0.7);
			float slow = noise(floor(p * vec2(1.0, 2.0) + drift) * vec2(0.045, 0.07));
			c = mix(vec3(0.15, 0.40, 0.45), vec3(0.075, 0.27, 0.38), smoothstep(0.05, 0.75, floor(depth * 9.0 + slow * 1.6) / 9.0));
			c += (texture(TEXTURE, UV + vec2(COLUMN * 3.0, 0.0)).rgb - vec3(0.13, 0.38, 0.45)) * 0.35;
			// Light on the ripples: two layers of flat cells that only shine where they cross.
			vec2 r = p * vec2(0.11, 0.30);
			float shine = noise(floor(r * 9.0) / 9.0 + drift * 0.10) + noise(floor(r * 9.0) / 9.0 * 1.3 - drift.yx * 0.13 + 7.0);
			c += vec3(0.035, 0.075, 0.08) * step(1.30, shine) + vec3(0.09, 0.13, 0.12) * step(1.56, shine);
			// Foam laps at the bank.
			float lap = 0.06 + 0.035 * sin(TIME * 1.1 + noise(p * 0.08) * 9.0);
			if (water < 0.035) {
				c *= 0.62;
			} else if (abs(water - lap - 0.05) < 0.022) {
				c = mix(c, vec3(0.62, 0.78, 0.76), 0.42);
			}
		}
		COLOR = vec4(c, 1.0);
	}
}
