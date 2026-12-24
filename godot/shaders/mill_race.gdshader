shader_type canvas_item;
// The upper and lower banks are rows 1 and 2 of race.png, both together are row 3.
// Sample in map pixels so the same wave runs across tiles and under the rope beams.
uniform float travel;
varying vec2 pixel;
varying float flow;

void vertex() {
	pixel = VERTEX * 2.0;
	flow = COLOR.r * 2.0 - 1.0;
}

float noise_at(vec2 cell) {
	vec3 v = fract(vec3(cell.xyx) * vec3(0.1031, 0.1030, 0.0973));
	v += dot(v, v.yzx + 33.33);
	return fract((v.x + v.y) * v.z);
}

void fragment() {
	vec2 p = floor(pixel);
	float row = floor(UV.y * 4.0);
	float top = mod(row, 2.0) * (32.0 - mod(p.y, 32.0));
	float bottom = floor(row / 2.0) * (mod(p.y, 32.0) + 1.0);
	float edge = 32.0 - max(top, bottom);
	float along = p.x * flow;
	float x = along - travel;
	// Larger, slower pools beneath the small flecks travelling with the current.
	float band = floor(p.y / 4.0);
	float offset = noise_at(vec2(band, 1.0)) * 52.0;
	float deep = noise_at(floor(vec2((along - floor(travel * 0.5) + offset) / 58.0, band)));
	vec2 water_uv = vec2((mod(x + floor(offset), 32.0) + 0.5) / 256.0, UV.y);
	vec3 water = texture(TEXTURE, water_uv).rgb;
	water = mix(water, vec3(0.09, 0.32, 0.38), 0.44) + vec3(0.045, 0.12, 0.14) * deep;

	// Stagger the short white crests, leaving a broken tail upstream.
	vec2 run = vec2(x + floor(offset), p.y);
	float crest = noise_at(floor(run / vec2(48.0, 4.0)));
	float tail = mod(run.x, 48.0) - floor(crest * 30.0);
	float height = mod(p.y, 4.0) + step(7.0, tail);
	if (crest > 0.47 && tail >= 0.0 && tail < 12.0 && height == 2.0) {
		water += vec3(0.14, 0.25, 0.25) * crest;
	}
	if (edge < 13.0) {
		float froth = noise_at(vec2(floor(x / 8.0), band));
		water *= 0.52 + edge * 0.037;
		if (edge == 3.0 + floor(froth * 3.0) || (edge < 8.0 && crest > 0.82 && height == 2.0)) {
			water += vec3(0.24, 0.42, 0.42) * froth;
		}
	}
	COLOR = vec4(water, 1.0);
}
