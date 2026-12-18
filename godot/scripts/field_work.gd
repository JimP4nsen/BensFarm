class_name FieldWork
extends RefCounted
## The attack button on the field: work the aimed-at plot, or use Ben's facing and feet.
## Holding the button continues the same job.

const REACH := 11.0
const PAUSE := 6  # steps between two plots
const NOTHING := -1  # pressed on the field where there is nothing to do

signal worked(tile: Vector2i, work: int)
signal refused

var target := FieldView.NOWHERE  ## the plot marked on the ground
var available := false           ## whether the marked plot can be worked now
var dry := false                 ## a plant here wants water, but the can is empty
var busy := false                ## the button belongs to the field: no swinging

var _job := 0
var _pause := 0
var _last := FieldView.NOWHERE


## Once per physics step on the farm.
func advance(farm: FarmSim, sim: WorldSim, item: int, pressed: bool, aim := Vector2.ZERO,
		pointer := Vector2.INF) -> void:
	_pause = maxi(0, _pause - 1)
	if not pressed:
		_job = 0
		busy = false
		_last = FieldView.NOWHERE

	var feet := sim.get_player_position() - Vector2(0, 3)
	var standing := _tile(feet)
	var ahead := _tile(feet + sim.get_player_direction() * REACH)
	var tiles: Array[Vector2i] = [ahead, standing]
	target = FieldView.NOWHERE
	available = false
	if not aim.is_zero_approx() or pointer.is_finite():
		tiles.clear()
		var aimed := _tile(pointer) if pointer.is_finite() else standing + Vector2i(aim.normalized().round())
		var offset := (aimed - standing).abs()
		if offset.x <= 1 and offset.y <= 1 and _is_soil(sim, aimed):
			tiles.append(aimed)
			target = aimed

	for tile in tiles:
		var work := farm.work_at(tile.x, tile.y, item)
		if work != FarmSim.WORK_NONE and (_job == 0 or (work == _job and tile != _last)):
			target = tile
			available = true
			break
	dry = not available and farm.get_water() == 0 \
			and tiles.any(func(tile: Vector2i) -> bool: return farm.is_thirsty(tile.x, tile.y))
	if not pressed:
		return
	if _job == 0 and not busy:  # a fresh press
		if target == FieldView.NOWHERE and not _is_soil(sim, ahead) and not _is_soil(sim, standing):
			return
		busy = true
		if not available:
			_job = NOTHING
			refused.emit()
			return
		_work(farm, item)
	elif _job > 0 and _pause == 0 and available:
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
