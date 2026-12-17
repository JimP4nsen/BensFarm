class_name FieldWork
extends RefCounted
## The attack button on the field: plants, waters or harvests the plot in front of Ben. Held down
## while walking, it goes on with the same job on the next plots.

const REACH := 11.0
const PAUSE := 6  # steps between two plots
const NOTHING := -1  # pressed on the field where there is nothing to do

signal worked(tile: Vector2i, work: int)
signal refused

var target := FieldView.NOWHERE  ## the plot the button would work on now
var dry := false                 ## a plant here wants water, but the can is empty
var busy := false                ## the button belongs to the field: no swinging

var _job := 0
var _pause := 0
var _last := FieldView.NOWHERE


## Once per physics step on the farm.
func advance(farm: FarmSim, sim: WorldSim, item: int, pressed: bool) -> void:
	_pause = maxi(0, _pause - 1)
	var feet := sim.get_player_position() - Vector2(0, 3)
	var tiles: Array[Vector2i] = [_tile(feet + sim.get_player_direction() * REACH), _tile(feet)]
	target = FieldView.NOWHERE
	for tile in tiles:
		var work := farm.work_at(tile.x, tile.y, item)
		if work != FarmSim.WORK_NONE and (_job == 0 or (work == _job and tile != _last)):
			target = tile
			break
	dry = target == FieldView.NOWHERE and farm.get_water() == 0 \
			and tiles.any(func(tile: Vector2i) -> bool: return farm.is_thirsty(tile.x, tile.y))
	if not pressed:
		_job = 0
		busy = false
		_last = FieldView.NOWHERE
		return
	if _job == 0 and not busy:  # a fresh press
		var on_field := tiles.any(func(tile: Vector2i) -> bool: return _is_soil(sim, tile))
		if not on_field:
			return
		busy = true
		if target == FieldView.NOWHERE:
			_job = NOTHING
			refused.emit()
			return
		_work(farm, item)
	elif _job > 0 and _pause == 0 and target != FieldView.NOWHERE:
		_work(farm, item)


func _work(farm: FarmSim, item: int) -> void:
	_job = farm.work(target.x, target.y, item, maxi(_job, 0))
	_last = target
	_pause = PAUSE
	worked.emit(target, _job)


static func _tile(at: Vector2) -> Vector2i:
	return Vector2i((at / MapView.TILE).floor())


static func _is_soil(sim: WorldSim, tile: Vector2i) -> bool:
	return sim.get_tile(tile.x, tile.y) in ["s", "c", "l", "p", "m"]
