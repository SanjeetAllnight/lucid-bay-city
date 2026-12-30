extends Node3D

var rain_mat := ShaderMaterial.new()
var wind:AudioStreamPlayer
var rain:AudioStreamPlayer
var step:AudioStreamPlayer
var effect:AudioStreamPlayer
var clock:=0.0
var muted:=false
var paused:=false


func audio(clip:AudioStream, volume:float) -> AudioStreamPlayer:
	var track:=AudioStreamPlayer.new()
	track.stream=clip
	track.volume_db=volume
	add_child(track)
	return track

func _ready():
	var rng:=RandomNumberGenerator.new()
	rng.seed=19
	var drop:=QuadMesh.new()
	rain_mat.shader=preload("res://rain.gdshader")
	drop.material=rain_mat
	var batch:=MultiMesh.new()
	batch.transform_format=MultiMesh.TRANSFORM_3D
	batch.use_custom_data=true
	batch.mesh=drop
	batch.instance_count=3350
	for i in batch.instance_count:
		batch.set_instance_transform(i,Transform3D.IDENTITY)
		batch.set_instance_custom_data(i,Color(rng.randf()*26.,rng.randf()*16.,rng.randf()*26.,rng.randf()))
	var node:=MultiMeshInstance3D.new()
	node.multimesh=batch
	node.layers=4
	node.custom_aabb=AABB(Vector3.ONE*-600,Vector3.ONE*1200)
	node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(node)
	rain=audio(preload("res://rain.wav"),-8.)
	wind=audio(preload("res://wind.wav"),-7.)
	effect=audio(preload("res://scan.wav"),-7.)
	step=audio(preload("res://step0.wav"),-6.)
	if DisplayServer.get_name()!="headless":
		wind.play()
		rain.play()

func sound(scan:bool):
	effect.stream=preload("res://scan.wav") if scan else preload("res://shift.wav")
	effect.play()

func footsteps(water:bool):
	step.stream=preload("res://step1.wav") if water else preload("res://step0.wav")
	step.pitch_scale=randf_range(.82,1.06)
	step.play()

func update(dt:float,strength:float):
	clock+=dt
	rain_mat.set_shader_parameter("phase",clock)
	rain_mat.set_shader_parameter("strength",strength)
	rain.volume_db=linear_to_db(maxf(strength,.0001)) - (19. if paused else 7.)
	wind.volume_db=-20 if paused else -8

func toggle_audio():
	muted=!muted
	AudioServer.set_bus_mute(0,muted)

func stop_tracks():
	for player in [rain,wind,step,effect]:
		if is_instance_valid(player):
			player.stop()
			player.stream=null
