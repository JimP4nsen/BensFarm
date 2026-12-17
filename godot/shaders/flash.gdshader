shader_type canvas_item;
// Paints the sprite in one colour, as far as `amount` says.

uniform vec4 colour : source_color = vec4(1.0);
uniform float amount : hint_range(0.0, 1.0) = 0.0;

void fragment() {
	COLOR.rgb = mix(COLOR.rgb, colour.rgb, amount);
}
