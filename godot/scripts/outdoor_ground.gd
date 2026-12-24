extends RefCounted

const GRASS := [Color("94a95d"), Color("a6ad63"), Color("c2a15c")]
const TUFT := [Color("9fb867"), Color("b3bb67"), Color("cfa25b")]
const BLOOM := [Color("fff0cb"), Color("ffce70"), Color("c7804b")]
const PATH := Color("f6dfb9")
const SOIL := Color("ecc1a5")


static func dress(canvas: Node2D, area: Rect2, cell: Vector2i, terrain: int,
		banks: int, season: int, meadow: bool, shade: float, wet: bool) -> void:
	var key := posmod(hash(cell), 65521)
	var at := area.position + Vector2(3 + key % 10, 3 + (key >> 5) % 10)
	if terrain == 0:
		var patch := sin(cell.x * 0.9 + cos(cell.y * 0.6)) + cos(cell.y * 0.8)
		if (patch > 0.0 and key % 3 != 0) or (meadow and key % 3 != 0) or shade > 0.0:
			for i in (3 if meadow else 2):
				var foot := (at + Vector2(i * 3 - 3, (key >> i) % 4 - 1)).floor()
				var ink: Color = TUFT[season].darkened(shade + 0.22)
				canvas.draw_rect(Rect2(foot, Vector2(3, 1)), Color("526142"))
				canvas.draw_rect(Rect2(foot + Vector2(1, -2 - (key >> i) % 2), Vector2(1, 3)), ink)
				canvas.draw_rect(Rect2(foot + Vector2(2, -1), Vector2.ONE), ink)
				if key % 5 == i:
					canvas.draw_rect(Rect2(foot + Vector2(1, -4), Vector2(2, 1)), BLOOM[season])
		if season == 2 and shade > 0 and key % 7 == 0:
			canvas.draw_rect(Rect2(at, Vector2(3, 1)), Color("c9864a"))
			canvas.draw_rect(Rect2(at + Vector2(1, 1), Vector2(3, 1)), Color("9b6036"))
	elif terrain == 1:
		if key % 3 == 0:
			canvas.draw_rect(Rect2(at, Vector2(3, 1)), Color("827258"))
			canvas.draw_rect(Rect2(at + Vector2(0, -1), Vector2(2, 1)), Color("c5b88b"))
		if banks == 0:
			var track := area.position + Vector2(0, 5 + roundf(sin(cell.x * 0.4) * 2))
			canvas.draw_rect(Rect2(track, Vector2(16, 1)), Color("665039", 0.12))
			if wet and key % 6 == 0:
				canvas.draw_rect(Rect2(at + Vector2(-2, 0), Vector2(6, 2)), Color("89a6a4", 0.52))
	elif terrain == 2 and key % 4 < 2:
		canvas.draw_rect(Rect2(at, Vector2(3, 1)), Color("593524", 0.62))
		canvas.draw_rect(Rect2(at + Vector2(1, -1), Vector2(2, 1)), Color("b18459", 0.56))


static func shore_stone(canvas: Node2D, area: Rect2, side: Vector2i, cell: Vector2i) -> void:
	if posmod(hash(cell + side * 111), 5) != 0:
		return
	var at := (area.get_center() + Vector2(side) * 5.5).floor()
	var stone := PackedVector2Array([at + Vector2(-4, 1), at + Vector2(-3, -2),
		at + Vector2(1, -3), at + Vector2(4, -1), at + Vector2(4, 2), at + Vector2(-2, 3)])
	canvas.draw_colored_polygon(stone, Color("5e7069"))
	canvas.draw_colored_polygon(PackedVector2Array([stone[0], stone[1], stone[2], stone[3], at]), Color("a5a58b"))
