extends Node3D

# Godot +Z points south. The test avenue runs along x=0.
var data: PackedFloat32Array
var time := 720.0
var raised := true
var wetness := 1.0
var mat: ShaderMaterial
var cloud: ShaderMaterial
var env: Environment
var daylight := Vector3(-0.38, 0.31, -0.87).normalized()
var elapsed := 0.0

func ground(p: Vector2, with_road: bool) -> float:
	var h := .002*p.x-.00055*p.y
	if with_road:
		h+=.32*(1.-smoothstep(3.,9.,absf(p.x)))
	return h

func sidewalk(p:Vector2) -> float:
	var a:=absf(fposmod(p.x+40.,80.)-40.)
	var b:=absf(fposmod(p.y+7.5,80.)-40.)
	return .15*smoothstep(8.65,9.12,minf(a,b))

func sample(p: Vector2, with_road: bool, seconds: float) -> float:
	var gx := clampf(p.x/5.+63.5,0.,126.99999)
	var gz := clampf(p.y/5.+63.5,0.,126.99999)
	var tick := clampf(seconds/30.,0.,30.)
	var start := (0 if with_road else 31)*16384 + floori(tick)*16384 + floori(gz)*128 + floori(gx)
	var a := _cell(start,gx-floorf(gx),gz-floorf(gz))
	if tick>=30.: return a
	return lerpf(a,_cell(start+16384,gx-floorf(gx),gz-floorf(gz)),tick-floorf(tick))

func _cell(i:int,x:float,z:float) -> float:
	return 1000.*lerpf(lerpf(data[i],data[i+1],x),lerpf(data[i+128],data[i+129],x),z)

func setup() -> void:
	data = FileAccess.get_file_as_bytes("res://city.bin").to_float32_array()
	assert(data.size()==31*16384*2)
	var packed := PackedFloat32Array()
	var count := data.size()>>1
	packed.resize(count*2)
	for i in count:
		packed[2*i]=data[i]
		packed[2*i+1]=data[i+count]
	var tex := ImageTexture.create_from_image(Image.create_from_data(128,128*31,false,Image.FORMAT_RGF,packed.to_byte_array()))
	var plane := PlaneMesh.new()
	plane.size=Vector2(640,640)
	plane.subdivide_width=511
	plane.subdivide_depth=511
	mat=ShaderMaterial.new()
	mat.shader=preload("res://street.gdshader")
	mat.set_shader_parameter("history",tex)
	mat.set_shader_parameter("grain",preload("res://grain.png"))
	mat.set_shader_parameter("sun",daylight)
	plane.material=mat
	var mesh := MeshInstance3D.new()
	mesh.mesh=plane
	mesh.layers=2
	mesh.extra_cull_margin=24
	mesh.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(mesh)
	cloud=ShaderMaterial.new()
	cloud.shader=preload("res://atmosphere.gdshader")
	cloud.set_shader_parameter("cloud",preload("res://grain.png"))
	cloud.set_shader_parameter("sun",daylight)
	env=Environment.new()
	env.background_mode=Environment.BG_SKY
	env.sky=Sky.new()
	env.sky.sky_material=cloud
	env.sky.process_mode=Sky.PROCESS_MODE_INCREMENTAL
	env.sky.radiance_size=Sky.RADIANCE_SIZE_256
	env.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color=Color("#a0c7f5")
	env.ambient_light_energy=.31
	env.reflected_light_source=Environment.REFLECTION_SOURCE_SKY
	env.tonemap_mode=Environment.TONE_MAPPER_FILMIC
	env.tonemap_exposure=1.0
	env.glow_enabled=true
	env.glow_intensity=1.02
	env.glow_bloom=.022
	env.glow_hdr_threshold=.77
	env.fog_enabled=true
	env.fog_sky_affect=.18
	env.fog_light_color=Color("#415a75")
	env.fog_sun_scatter=.07
	env.fog_height_density=.022
	env.fog_height=-7.
	var world:=WorldEnvironment.new()
	world.environment=env
	add_child(world)
	var sun:=DirectionalLight3D.new()
	sun.light_color=Color("#ffe7c2")
	sun.light_energy=.36
	sun.shadow_enabled=true
	sun.directional_shadow_max_distance=149
	sun.shadow_bias=.04
	sun.shadow_normal_bias=1.35
	add_child(sun)
	sun.look_at(-daylight)
	update(0.)

func update(dt:float) -> void:
	elapsed+=dt
	wetness=smoothstep(0.,95.,time)*(1.-smoothstep(835.,900.,time))
	env.fog_density=.0021+.00165*wetness
	mat.set_shader_parameter("tick",time/30.)
	mat.set_shader_parameter("road",float(raised))
	mat.set_shader_parameter("rain",wetness)
	mat.set_shader_parameter("clock_time",elapsed)
	cloud.set_shader_parameter("drift",Vector2(elapsed*.00085,0.))
	cloud.set_shader_parameter("storm",wetness)

# The survey scope intersects the displayed water surface, then reads original
# depths at that horizontal location, regardless of which road is visible.
func surface_gap(point:Vector3) -> float:
	var p:=Vector2(point.x,point.z)
	var depth:=sample(p,raised,time)
	return point.y-ground(p,raised)-maxf(0.,depth-12.)*.0024

func probe(origin:Vector3,direction:Vector3) -> Vector3:
	var distance:=0.0
	var last:=0.0
	while distance<520.:
		var pos:=origin+direction*distance
		if absf(pos.x)>=320. or absf(pos.z)>=320.: break
		if surface_gap(pos)<=0.0:
			for k in 10:
				var mid:=(last+distance)/2.
				if surface_gap(origin+direction*mid)>0.: last=mid
				else: distance=mid
			return origin+direction*distance
		last=distance
		distance+=clampf(distance*.023,.25,2.)
	return Vector3.INF


var reflection:SubViewport
var mirrored:Camera3D

func reflect_world(camera:Camera3D):
	if not reflection:
		reflection=SubViewport.new()
		reflection.size=Vector2i(832,468)
		reflection.render_target_update_mode=SubViewport.UPDATE_ALWAYS
		reflection.world_3d=get_viewport().world_3d
		reflection.render_target_clear_mode=SubViewport.CLEAR_MODE_ALWAYS
		add_child(reflection)
		mirrored=Camera3D.new()
		mirrored.cull_mask=1
		mirrored.near=.1
		mirrored.far=1500.
		reflection.add_child(mirrored)
		mirrored.current=true
		mat.set_shader_parameter("mirror_tex",reflection.get_texture())
	var view:=get_viewport().get_visible_rect().size
	var res:=Vector2i(clampi(roundi(468*view.aspect()),320,1220),468)
	if reflection.size!=res: reflection.size=res
	var p:=camera.global_position
	var center:=ground(Vector2(p.x,p.z),raised)
	mirrored.global_position=Vector3(p.x,center*2.-p.y,p.z)
	mirrored.rotation=Vector3(-camera.rotation.x,camera.rotation.y,0)
	mirrored.fov=camera.fov
	var strength:=1.-smoothstep(10.,64.,p.y-center)
	mat.set_shader_parameter("mirror_strength",strength)
	reflection.render_target_update_mode=SubViewport.UPDATE_ALWAYS if strength>0 else SubViewport.UPDATE_DISABLED
