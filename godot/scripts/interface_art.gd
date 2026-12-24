extends RefCounted


static func wood(canvas: CanvasItem, area: Rect2, selected := false) -> void:
	canvas.draw_rect(Rect2(area.position + Vector2(1, 2), area.size), Color("171111", 0.62))
	canvas.draw_rect(area, Color("432b22", 0.96))
	canvas.draw_rect(area.grow(-1), Color("291e1a", 0.96))
	canvas.draw_rect(area.grow(-2), Color("9b734b" if selected else "725237"), false, 1)
	var brass := Color("f5d894" if selected else "be925f")
	for corner in [area.position, Vector2(area.end.x - 3, area.position.y),
		Vector2(area.position.x, area.end.y - 3), area.end - Vector2(3, 3)]:
		canvas.draw_rect(Rect2(corner, Vector2(3, 3)), Color("755133"))
		canvas.draw_rect(Rect2(corner + Vector2.ONE, Vector2.ONE), brass)
	if selected:
		var knot := area.position + Vector2(5, 2)
		canvas.draw_polyline(PackedVector2Array([knot + Vector2(-2, 0), knot + Vector2(3, 1),
			knot + Vector2(1, -1), knot + Vector2(6, 0)]), Color("c1573d"), 1.0)


static func clock(canvas: CanvasItem, at: Vector2, minute: int) -> void:
	var day := minute >= 360 and minute < 1200
	var angle := (minute - 360) / 840.0 * PI + PI
	canvas.draw_circle(at, 6, Color("bf945f"))
	canvas.draw_circle(at, 5, Color("4a5353" if day else "2c3546"))
	var orb := (at + Vector2.from_angle(angle) * 3.0).round()
	canvas.draw_circle(orb, 2, Color("ffdb88" if day else "dfe9fe"))
	if not day:
		canvas.draw_rect(Rect2(orb + Vector2(1, -2), Vector2(2, 2)), Color("2c3546"))
