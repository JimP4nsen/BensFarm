class_name FarmCat
extends Sprite2D
## The town cat, once it has followed Ben home: it paws at a crop that was left ripe overnight, and
## waits by the house when there is none. Positions are those of the map (MapView.TILE).

const ART := preload("res://art/cat.png")
const FRAME := Vector2(48, 36)  ## sitting, tail up, two steps; all looking right
const SPEED := 0.45  # per step
const PAW := 40  # steps from one tap at the crop to the next

var _spot := Vector3.ZERO  ## x, y; z: 1 if there is a crop to paw at, on its left
var _steps := 0


func _init() -> void:
	texture = ART
	region_enabled = true
	region_rect = Rect2(Vector2.ZERO, FRAME)
	centered = false
	offset = Vector2(-FRAME.x / 2.0, -FRAME.y)
	scale = Vector2.ONE * MapView.DETAIL_SCALE * MapView.CAT_SCALE


func go(spot: Vector3, at_once := false) -> void:
	_spot = spot
	if at_once:
		position = Vector2(spot.x, spot.y)


func advance(ben: Vector2) -> void:
	_steps += 1
	var to := Vector2(_spot.x, _spot.y) - position
	var frame := 0
	if to.length() > SPEED:
		position += to.normalized() * SPEED
		if absf(to.x) > 1.0:
			flip_h = to.x < 0.0
		frame = 2 + _steps / MapView.STRIDE % 2
	elif _spot.z > 0.0:
		position = Vector2(_spot.x, _spot.y)
		flip_h = true
		# Two quick taps with its whole front, then it looks up.
		var beat := _steps % PAW
		var tapping := beat < 6 or (beat >= 10 and beat < 16)
		position.x -= 2.0 if tapping else 0.0
		frame = 1 if tapping else 0
	else:
		if absf(ben.x - position.x) > 4.0 and position.distance_to(ben) < 60.0:
			flip_h = ben.x < position.x
		frame = _steps / MapView.BREATH % 2
	region_rect.position.x = frame * FRAME.x
