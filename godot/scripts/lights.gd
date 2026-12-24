class_name Lights
extends Node2D
## Light from fire and lamps over the dimmed ground, and which way it throws the shadows (see Shadows).
## Braziers, the stove and the forge flicker; the town's lamps and windows come on at dusk; daylight falls through
## the house's windows by day and moonlight at night. Roots on fire, heavy hits and a glow around Ben where it is
## dark (at night or in the cellar, and not near other lights) give light that moves. By day outside the sun throws
## the shadows instead.
## Only for the look: nothing here changes the game. The menu can switch it off.

const TEXTURE_SIZE := 256  # fine enough that its steps cannot be seen; the radius at texture_scale 1 is half of it
const FIRE := Color("ff8a38")
const LAMP := Color("ffc46a")
const DAYLIGHT := Color("fff0c8")
const MOON := Color("8ea4ff")
const GLOW := Color("ffdcaa")
## The ground without fire, as the colour of the CanvasModulate: in the cellar rooms, and in the house at midnight.
const CELLAR := Color(0.74, 0.7, 0.82)
const HOUSE_AT_NIGHT := Color(0.5, 0.47, 0.62)
const SUNRISE := 6 * 60
const SUNSET := 20 * 60
const FLICKER_STEPS := 3  # the flicker changes this often, so that it looks drawn, not smooth
const FLASHES := 4
const FIRES := 4  # roots on fire at the same time
const SHADOW_REACH := 1.3  # shadows reach a little further than the light can be seen
## Ben's glow fades out where the other lights add up to this much energy at his spot: he gives no light where it
## is bright already.
const GLOW_FADE_FROM := 0.1
const GLOW_FADE_TO := 0.35

## By the letter of a prop on the map: its lights. `at` is counted from the prop's feet; `day` and `night` say how
## much of the light is on by day and at night. The shadows fall away from the point on the ground below `at`.
static var SOURCES := {
	"!": [_source(Vector2(0, -31), 54.0, 0.62, LAMP, LAMP, 1.0, 1.0, true)],
	"b": [_source(Vector2(0, -21), 52.0, 0.75, FIRE, FIRE, 1.0, 1.0, true)],
	"*": [_source(Vector2(0, -21), 52.0, 0.75, FIRE, FIRE, 1.0, 1.0, true)],
	"K": [_source(Vector2(0, -15), 44.0, 0.6, FIRE, FIRE, 0.25, 1.0, true)],
	"Q": [_source(Vector2(17, -28), 40.0, 0.56, LAMP, LAMP, 0.25, 1.0, true)],
	"Z": [_source(Vector2(0, 12), 48.0, 0.3, DAYLIGHT, MOON, 0.6, 1.0, false)],
	"t": [_source(Vector2(0, -39), 56.0, 0.7, LAMP, LAMP, 0.0, 1.0, true)],
	"C": [_source(Vector2(-26, -53), 22.0, 0.55, LAMP, LAMP, 0.0, 1.0, false),
		_source(Vector2(-37, -28), 24.0, 0.55, LAMP, LAMP, 0.0, 1.0, false)],
	"I": [_source(Vector2(0, -58), 50.0, 0.45, LAMP, LAMP, 0.0, 1.0, false),
		_source(Vector2(-41, -28), 32.0, 0.7, LAMP, LAMP, 0.0, 1.0, true),
		_source(Vector2(27, -26), 32.0, 0.55, LAMP, LAMP, 0.0, 1.0, false)],
	"G": [_source(Vector2(-10, -62), 50.0, 0.45, LAMP, LAMP, 0.0, 1.0, false),
		_source(Vector2(38, -29), 32.0, 0.7, LAMP, LAMP, 0.0, 1.0, true)],
	"M": [_source(Vector2(13, -20), 44.0, 0.8, FIRE, FIRE, 0.3, 1.0, true),
		_source(Vector2(-7, -31), 22.0, 0.5, LAMP, LAMP, 0.0, 1.0, true)],
}

static var _texture: GradientTexture2D

## How dark the day's colour is: 0 by day, 1 deep in the night.
var dark := 0.0
var sun := Vector2.ZERO        ## where a shadow points by day, per pixel of height; zero when the sun is down
var sun_strength := 0.0        ## 0 to 1, as the sun rises and sets

var _sources: Array[Dictionary] = []  # {light, ground, reach, owner, spec, weight}
var _glow: Dictionary                  # around Ben
var _fires: Array[Dictionary] = []
var _flashes: Array[Dictionary] = []   # {light, age, life, energy}
var _steps := 0


static func _source(at: Vector2, radius: float, energy: float, day_colour: Color, night_colour: Color, day: float,
		night: float, flickers: bool) -> Dictionary:
	return {at = at, radius = radius, energy = energy, day_colour = day_colour, night_colour = night_colour,
		day = day, night = night, flickers = flickers}


## Light that fades smoothly from the middle: (1 - d²)², so there is no edge where it ends.
## Rings in steps looked like banding on the Retroid's screen.
static func texture() -> GradientTexture2D:
	if _texture:
		return _texture
	var gradient := Gradient.new()
	var offsets := PackedFloat32Array()
	var colours := PackedColorArray()
	const POINTS := 16
	for i in POINTS + 1:
		var d := i / float(POINTS)
		offsets.append(d)
		colours.append(Color(1, 1, 1, pow(1.0 - d * d, 2.0)))
	gradient.offsets = offsets
	gradient.colors = colours
	_texture = GradientTexture2D.new()
	_texture.gradient = gradient
	_texture.width = TEXTURE_SIZE
	_texture.height = TEXTURE_SIZE
	_texture.fill = GradientTexture2D.FILL_RADIAL
	_texture.fill_from = Vector2(0.5, 0.5)
	_texture.fill_to = Vector2(1.0, 0.5)
	return _texture


## For what must stay readable in the dark: neither the lights nor the dimmed ground change it.
static func unshaded() -> CanvasItemMaterial:
	var material := CanvasItemMaterial.new()
	material.light_mode = CanvasItemMaterial.LIGHT_MODE_UNSHADED
	return material


## 0 for the colour of the day, 1 for the night's.
static func darkness(day: Color) -> float:
	return clampf((1.0 - day.get_luminance()) / 0.45, 0.0, 1.0)


## The lights of the props on this map. `props`: MapView.props, cell -> Sprite2D.
func build(sim: WorldSim, props: Dictionary) -> void:
	var size := sim.get_map_size()
	for y in size.y:
		for x in size.x:
			var tile := sim.get_tile(x, y)
			if not SOURCES.has(tile):
				continue
			if tile == "!" and sim.find_tile("H").x < 0:
				continue  # a plant in the house
			var feet := Vector2(x * MapView.TILE + MapView.TILE / 2.0, (y + 1) * MapView.TILE)
			for spec: Dictionary in SOURCES[tile]:
				var source := _add(spec.radius, spec.day_colour)
				source.spec = spec
				source.owner = props.get(Vector2i(x, y))
				source.light.position = (feet + spec.at).round()
				source.ground = feet + Vector2(spec.at.x, maxf(spec.at.y, 0.0))
				_sources.append(source)
	_glow = _add(70.0, GLOW)
	for i in FIRES:
		_fires.append(_add(48.0, FIRE))
	for i in FLASHES:
		var flash := _add(56.0, Color.WHITE)
		flash.age = 0
		flash.life = 0
		_flashes.append(flash)


func _add(radius: float, colour: Color) -> Dictionary:
	var light := PointLight2D.new()
	light.texture = texture()
	light.texture_scale = radius / (TEXTURE_SIZE / 2.0)
	light.color = colour
	light.energy = 0.0
	light.enabled = false
	add_child(light)
	return {light = light, ground = Vector2.ZERO, radius = radius, reach = radius * SHADOW_REACH, owner = null,
		weight = 0.0}


## A short flash, of a heavy hit or of fire.
func flash(at: Vector2, colour: Color, energy := 0.8, life := 10) -> void:
	var oldest: Dictionary = _flashes[0]
	for one in _flashes:
		if one.life - one.age < oldest.life - oldest.age:
			oldest = one
	oldest.light.position = at.round()
	oldest.light.color = colour
	oldest.energy = energy
	oldest.age = 0
	oldest.life = life


## Called once per physics step. `dark`: 0 by day, 1 at night or in the cellar. `ben`: his view, which casts no
## shadow from his own glow. `outdoors`: whether the sun shines here.
func advance(sim: WorldSim, minute: int, dark_now: float, outdoors: bool, ben: Node2D, cellar: bool) -> void:
	_steps += 1
	dark = dark_now
	_show_sun(minute if outdoors else -1)
	var tick := _steps / FLICKER_STEPS
	for i in _sources.size():
		var source := _sources[i]
		var spec: Dictionary = source.spec
		source.weight = lerpf(spec.day, spec.night, dark)
		var flicker := _flicker(tick, i) if spec.flickers else 1.0
		_light(source, spec.energy * source.weight * flicker)
		source.light.color = spec.day_colour.lerp(spec.night_colour, dark)
	_show_fires(sim, tick)
	# Ben's glow: in the cellar always, elsewhere only once it gets dark; and never where other lights make it bright.
	_glow.owner = ben
	_glow.ground = sim.get_player_position()
	_glow.light.position = (_glow.ground + Vector2(0, -8)).round()
	var dim := 1.0 - smoothstep(GLOW_FADE_FROM, GLOW_FADE_TO, _lit_at(_glow.light.position))
	_glow.weight = (0.5 if cellar else 0.5 * dark) * dim
	_light(_glow, (0.38 if cellar else (0.3 if outdoors else 0.22) * dark) * dim)
	for one in _flashes:
		one.age += 1
		_light(one, one.energy * (1.0 - one.age / float(maxi(1, one.life))) if one.age < one.life else 0.0)


## How brightly the props' lights and burning roots light the spot `at`, as the sum of their energies there.
## Without the flicker, so that Ben's glow does not flicker with them.
func _lit_at(at: Vector2) -> float:
	var lit := 0.0
	for source in _sources:
		var spec: Dictionary = source.spec
		lit += spec.energy * source.weight * _falloff(source, at)
	for fire in _fires:
		lit += 0.7 * fire.weight * _falloff(fire, at)
	return lit


## The light texture's fade, (1 - d²)², at `at`.
static func _falloff(source: Dictionary, at: Vector2) -> float:
	var light: PointLight2D = source.light
	var d := light.position.distance_to(at) / float(source.radius)
	return pow(1.0 - d * d, 2.0) if d < 1.0 else 0.0


func _light(source: Dictionary, energy: float) -> void:
	source.light.energy = energy
	source.light.enabled = energy > 0.01


static func _flicker(tick: int, seed_id: int) -> float:
	return 1.0 - 0.1 * (0.5 + 0.5 * sin(tick * 0.9 + seed_id * 1.7)) - 0.08 * (0.5 + 0.5 * sin(tick * 2.3 + seed_id))


## The sun goes from east to west through the south: in the morning shadows point to the left and are long,
## at noon they are short and point up, in the evening they point to the right.
func _show_sun(minute: int) -> void:
	var day := inverse_lerp(SUNRISE, SUNSET, minute) if minute >= 0 else -1.0
	if day <= 0.0 or day >= 1.0:
		sun = Vector2.ZERO
		sun_strength = 0.0
		return
	var high := sin(day * PI)
	var length := lerpf(1.15, 0.35, high)
	sun = Vector2(-cos(day * PI), -(0.35 + 0.65 * high)).normalized() * length
	sun_strength = smoothstep(0.0, 0.06, day) * (1.0 - smoothstep(0.82, 1.0, day))


## Roots that burn light up the floor around them.
func _show_fires(sim: WorldSim, tick: int) -> void:
	var used := 0
	var enemies := sim.get_enemies()
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		if used == FIRES:
			break
		if int(enemies[i + 1]) != WorldSim.ENEMY_ROOT or enemies[i + 10] <= 0.0:
			continue
		var fire := _fires[used]
		fire.ground = Vector2(enemies[i + 2], enemies[i + 3])
		fire.light.position = (fire.ground + Vector2(0, -6)).round()
		fire.weight = 1.0
		_light(fire, 0.7 * _flicker(tick, 20 + used))
		used += 1
	for i in range(used, FIRES):
		_fires[i].weight = 0.0
		_light(_fires[i], 0.0)


## Where the shadow of something standing at `ground` points, per pixel of its height, from the lights near it.
## Scenery uses fixed sources. Combatants also react to moving lights, except their own.
func shadow(ground: Vector2, owner: Node) -> Vector2:
	var away := Vector2.ZERO
	for source in _sources:
		away += _away(source, ground, owner)
	if owner is PlayerView or owner is EnemyView:
		away += _away(_glow, ground, owner)
		for fire in _fires:
			away += _away(fire, ground, owner)
	return away


static func _away(source: Dictionary, ground: Vector2, owner: Node) -> Vector2:
	if source.weight <= 0.0 or source.owner == owner:
		return Vector2.ZERO
	var offset: Vector2 = ground - source.ground
	var distance := offset.length()
	if distance < 2.0 or distance > source.reach:
		return Vector2.ZERO
	# Longer further from the light, and fading out where its light ends.
	var length := clampf(distance / 40.0, 0.25, 1.1) * (1.0 - smoothstep(0.55, 1.0, distance / source.reach))
	return offset / distance * length * source.weight
