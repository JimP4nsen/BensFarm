extends Control
## Screen-space rain that stays outside and passes underneath menus.

var _step := 0


func advance(raining: bool) -> void:
	visible = raining
	if raining:
		_step = (_step + 1) % 600
		queue_redraw()


func _draw() -> void:
	for i in 84:
		var phase := (_step + i * 19) % 60
		var x := fposmod(float(i * 173 - phase * 3), size.x + 32.0) - 16.0
		var y := fposmod(float(i * 131 + phase * (9 + i % 4)), size.y + 24.0) - 12.0
		var at := Vector2(x, y)
		var alpha := 0.18 if i % 3 == 0 else 0.10
		draw_line(at, at + Vector2(-4, 10 + i % 7), Color(0.68, 0.81, 0.95, alpha), 1.0)
