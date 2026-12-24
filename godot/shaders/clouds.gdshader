shader_type canvas_item;
render_mode blend_mul, unshaded;
// Shadows of clouds drifting over the land and everything on it.
uniform float strength = 0.0;
varying vec2 at;

void vertex() {
	at = VERTEX;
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

void fragment() {
	vec2 p = floor(at * 2.0) * 0.5 * vec2(1.0, 1.5) + vec2(-TIME * 6.0, TIME * 1.5);
	float n = noise(p / 190.0) * 0.68 + noise(p / 71.0 + 11.0) * 0.23 + noise(p / 27.0) * 0.09;
	COLOR = vec4(mix(vec3(1.0), vec3(0.72, 0.77, 0.89), smoothstep(0.50, 0.66, n) * strength), 1.0);
}
