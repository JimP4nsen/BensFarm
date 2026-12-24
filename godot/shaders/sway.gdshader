shader_type canvas_item;
// Trees, hedges and plants lean with the wind: the top of the picture moves, its feet stay where they are. Sprites
// of the map have their feet at their origin (MapView._add_prop), so the higher a corner, the further it goes. Each
// one sways a little out of step with its neighbours, and a slow gust runs across the map. NatureView.sway().

uniform float lean = 0.015; // texture pixels across for each pixel of height, at full sway
uniform float wind = 1.0;   // set by NatureView: stronger in the rain
uniform int foliage_season = -1;
varying vec2 sprite_pixel;

void vertex() {
	sprite_pixel = VERTEX;
	vec2 at = (MODEL_MATRIX * vec4(0.0, 0.0, 0.0, 1.0)).xy;
	float phase = at.x * 0.05 + at.y * 0.021;
	float gust = 0.55 + 0.45 * sin(TIME * 0.31 - at.x * 0.006);
	float sway = sin(TIME * 1.4 + phase) * 0.75 + sin(TIME * 3.1 + phase * 1.9) * 0.25;
	VERTEX.x += (0.35 + sway) * gust * wind * lean * max(0.0, -VERTEX.y);
}

void fragment() {
	float leaves = smoothstep(0.01, 0.09, COLOR.g - COLOR.r * 0.94)
		* smoothstep(0.04, 0.15, COLOR.g - COLOR.b);
	if (foliage_season == 2) {
		COLOR.rgb = mix(COLOR.rgb, vec3(COLOR.g * 1.23, COLOR.g * 0.72, COLOR.g * 0.34), leaves * 0.92);
	} else if (foliage_season == 0) {
		vec2 clump = floor(sprite_pixel / 4.0);
		float pattern = fract(sin(dot(clump, vec2(127.1, 311.7))) * 43758.5453);
		if (pattern > 0.95 && COLOR.g > 0.40) {
			COLOR.rgb = mix(COLOR.rgb, vec3(0.99, 0.76, 0.73), leaves * 0.68);
		} else {
			COLOR.rgb = mix(COLOR.rgb, COLOR.rgb * vec3(1.05, 1.09, 0.93), leaves);
		}
	}
}
