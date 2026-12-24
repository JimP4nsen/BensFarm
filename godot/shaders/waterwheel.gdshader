shader_type canvas_item;

// Spin the spokes inside the iron hoop. The stand and the moss on the rim stay still.
uniform float angle;
varying vec4 tint;

void vertex() {
	tint = COLOR;
}

void fragment() {
	vec2 axle = vec2(36.0, 207.0);
	vec2 p = UV / TEXTURE_PIXEL_SIZE - axle;
	if (dot(p, p) < 24.0 * 24.0) {
		vec2 rotated = vec2(dot(p, vec2(cos(angle), sin(angle))), dot(p, vec2(-sin(angle), cos(angle))));
		COLOR = tint * texture(TEXTURE, (axle + rotated) * TEXTURE_PIXEL_SIZE);
	}
}
