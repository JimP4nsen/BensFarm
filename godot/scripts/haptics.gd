class_name Haptics
extends RefCounted
## Vibration of the handheld and of connected gamepads.

var enabled := true


func pulse(msec: int, strength: float) -> void:
	if not enabled:
		return
	if OS.get_name() == "Android":
		Input.vibrate_handheld(msec, strength)
	for device in Input.get_connected_joypads():
		# The weak motor carries the light buzzes, the strong one the heavy ones.
		Input.start_joy_vibration(device, strength, strength * strength, msec / 1000.0)
