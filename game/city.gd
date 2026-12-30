extends Node3D

const DATA = [Vector2(22.5,32.5),Vector2(-22.5,-47.5),Vector2(17.5,-127.5)]
const NAMES = ["East Market","West Station","Harbor Exchange"]
const SPAWN = Vector2(1.95,61.0)
const Land=preload("res://land.gd")
const Scenery=preload("res://scenery.gd")
const Weather=preload("res://weather.gd")
var land:=Land.new()
var scenery:=Scenery.new()
var weather:=Weather.new()
var cam:=Camera3D.new()
var hud
var pilot:=SPAWN
var eye:=4.65
var yaw:=0.0
var pitch:=-.10
var drone:=false
var clock_held:=false
var speed:=Vector2.ZERO
var vertical:=0.0
var lift:=0.0
var bob:=0.
var scanned:=[false,false,false]
var target:=0
var hint:=""
var hint_time:=0.
var menu:=""
var flash:=0.
var scanning:=0.
var complete:=false
var hidden_hud:=false
var test:=false
var tour=null
var scope:=false
var scope_point:=Vector3.INF
var last_step:=Vector2(10000.,10000.)
var step_age:=1.
var quitting:=false

func _ready():
	test="--verify" in OS.get_cmdline_user_args()
	get_tree().auto_accept_quit=false
	add_child(land)
	land.setup()
	add_child(scenery)
	scenery.setup(land,DATA)
	add_child(weather)
	add_child(cam)
	cam.current=true
	cam.fov=69
	cam.near=.055
	cam.far=1820
	if not test:
		Input.mouse_mode=Input.MOUSE_MODE_CAPTURED
	_update_camera(0.)
	var overlay:=CanvasLayer.new()
	add_child(overlay)
	hud=preload("res://hud.gd").new()
	hud.g=self
	overlay.add_child(hud)
	if test:
		run_checks()
	elif "--tour" in OS.get_cmdline_user_args():
		tour=preload("res://tour.gd").new()
		tour.g=self

func message(text:String):
	hint=text
	hint_time=2.4

func toggle_drone():
	drone=!drone
	if drone:
		eye=maxf(eye,land.ground(pilot,land.raised)+15.)
		pitch=minf(pitch,-.54)
	else:
		if not scenery.open_position(pilot):
			var found:=false
			for i in 60:
				var q:=pilot+Vector2.RIGHT.rotated(i*2.4)*(.28*i)
				if in_bounds(q) and scenery.open_position(q):
					pilot=q
					found=true
					break
			if not found:
				drone=true
				message("Find open ground to land")
				return
		pitch=-.12
	lift=0
	vertical=0
	speed=Vector2.ZERO
	weather.sound(false)
	flash=.3
	message("Drone deployed" if drone else "On foot")

func switch_world():
	if not land.raised and not drone:
		for p in scenery.road_obstacles:
			if pilot.distance_squared_to(p)<.5:
				pilot.x+=1.6
	land.raised=!land.raised
	scenery.road_group.visible=land.raised
	scenery.update_road()
	weather.sound(false)
	flash=.58
	message("Avenue raised" if land.raised else "Avenue lowered")
	land.update(0.)
	_update_camera(0.)

func set_menu(state:String):
	menu=state
	weather.paused=menu!=""
	scenery.rumble.stream_paused=weather.paused
	if not test:
		Input.mouse_mode=Input.MOUSE_MODE_CAPTURED if menu=="" else Input.MOUSE_MODE_VISIBLE

func restart():
	scanned=[false,false,false]
	scenery.reset_gauges()
	complete=false
	hidden_hud=false
	scanning=0.
	target=0
	pilot=SPAWN
	yaw=0
	pitch=-.10
	drone=false
	land.time=720.
	clock_held=false
	speed=Vector2.ZERO
	vertical=0
	lift=0
	hint_time=0
	if not land.raised: switch_world()
	set_menu("")

func change_time(amount:float):
	land.time=clampf(land.time+amount,0,900)
	clock_held=true

func _input(event):
	if test: return
	if event is InputEventKey and event.pressed and not event.echo:
		if tour and event.physical_keycode==KEY_ESCAPE:
			quit_game()
			return
		if event.physical_keycode==KEY_ESCAPE:
			set_menu("paused" if menu=="" else "")
			return
		if event.physical_keycode==KEY_F11:
			var full:=DisplayServer.window_get_mode()==DisplayServer.WINDOW_MODE_FULLSCREEN
			DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED if full else DisplayServer.WINDOW_MODE_FULLSCREEN)
			return
		if menu!="":
			if event.physical_keycode in [KEY_ENTER,KEY_TAB]: set_menu("")
			return
		match event.physical_keycode:
			KEY_Q: switch_world()
			KEY_F: toggle_drone()
			KEY_SPACE:
				if not drone and lift==0.: vertical=5.2
			KEY_T:
				if land.time>=900.:
					land.time=0.
					clock_held=false
				else: clock_held=!clock_held
			KEY_R:
				land.time=0.
				clock_held=false
				message("Storm restarted")
			KEY_M: weather.toggle_audio()
			KEY_H: hidden_hud=!hidden_hud
			KEY_TAB: set_menu("report" if complete else "paused")
			KEY_HOME:
				pilot=SPAWN
				speed=Vector2.ZERO
				yaw=0
				pitch=-.1
				drone=false
				message("Back at the crossing")
	if menu!="": return
	if event is InputEventMouseMotion and Input.mouse_mode==Input.MOUSE_MODE_CAPTURED:
		yaw=wrapf(yaw-event.relative.x*.0024,-PI,PI)
		pitch=clampf(pitch-event.relative.y*.0024,-1.53,1.49)
	if event is InputEventMouseButton and event.pressed:
		if event.button_index==MOUSE_BUTTON_WHEEL_DOWN: change_time(-30.)
		if event.button_index==MOUSE_BUTTON_WHEEL_UP: change_time(30.)

func quit_game():
	if quitting: return
	quitting=true
	weather.stop_tracks()
	scenery.rumble.stop()
	scenery.rumble.stream=null
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	await get_tree().create_timer(.14).timeout
	get_tree().quit()

func _notification(what):
	if what==NOTIFICATION_WM_CLOSE_REQUEST and is_node_ready():
		quit_game()
	if what==NOTIFICATION_APPLICATION_FOCUS_OUT and is_node_ready() and not test and menu=="":
		set_menu("paused")

func in_bounds(p:Vector2) -> bool:
	return absf(p.x)<317. and absf(p.y)<317.

func walk(delta:Vector2):
	var desired:=pilot+Vector2(delta.x,0)
	if in_bounds(desired) and (scenery.flight_open(desired,eye) if drone else scenery.open_position(desired)): pilot=desired
	desired=pilot+Vector2(0,delta.y)
	if in_bounds(desired) and (scenery.flight_open(desired,eye) if drone else scenery.open_position(desired)): pilot=desired
	if absf(pilot.x)>315 or absf(pilot.y)>315: message("Survey boundary")

func key(code:Key) -> float:
	return float(Input.is_physical_key_pressed(code))

func move(dt:float):
	var stick:=Vector2(key(KEY_D)-key(KEY_A),key(KEY_S)-key(KEY_W)).normalized().rotated(-yaw)
	var fast:=Input.is_key_pressed(KEY_SHIFT)
	var amount:=land.sample(pilot,land.raised,land.time)
	var rate:float=(54. if fast else 23.) if drone else (8.1 if fast else 4.45)
	if not drone: rate/=1.+minf(1.,amount*.007)
	speed=speed.lerp(stick*rate,1.-exp(-dt*(6. if drone else 14.)))
	var prev:=pilot
	walk(speed*dt)
	if drone:
		eye+=(key(KEY_SPACE)-key(KEY_C))*rate*dt
	else:
		vertical-=14.*dt
		lift=maxf(0.,lift+vertical*dt)
		if lift==0:
			if vertical< -2.: weather.footsteps(amount>16.)
			vertical=0
			var before:=floori(bob/PI)
			bob+=prev.distance_to(pilot)*(1.55 if fast else 1.96)
			if floori(bob/PI)!=before:
				weather.footsteps(amount>16.)
				if amount>16.:
					last_step=pilot
					step_age=0.
	cam.fov=lerpf(cam.fov,44. if scope else (74. if stick.length()>.5 and fast else 69.),1.-exp(-dt*9.))
	if key(KEY_BRACKETLEFT)>0: change_time(-dt*120.)
	if key(KEY_BRACKETRIGHT)>0: change_time(dt*120.)

func _update_camera(_dt:float):
	var ground:=land.ground(pilot,land.raised)
	if drone:
		eye=clampf(eye,maxf(ground+2.,scenery.flight_floor(pilot)),230.)
	else:
		eye=ground+land.sidewalk(pilot)+1.78+lift+sin(2*bob)*.032*minf(1.,speed.length()/5.)
	cam.position=Vector3(pilot.x,eye,pilot.y)
	cam.rotation=Vector3(pitch,yaw,0)
	cam.near=.18 if drone else .055
	land.reflect_world(cam)
	scenery.rail_motion(land.elapsed)

func distance_to_gauge(i:int) -> float:
	return pilot.distance_to(DATA[i])

func sample_gauge(dt:float,pressed:bool):
	if complete: return
	var closest:=INF
	for i in DATA.size():
		if scanned[i]: continue
		var d:=distance_to_gauge(i)
		if d<closest:
			closest=d
			target=i
	if not drone and closest<=4.5 and pressed and not scope:
		scanning+=dt
		if scanning>=.7:
			scanned[target]=true
			scenery.mark(target)
			weather.sound(true)
			scanning=0.
			flash=.22
			complete=not scanned.has(false)
			if complete: set_menu("report")
			else:
				message("%s logged   /   %d of 3" % [NAMES[target],scanned.count(true)])
				target=scanned.find(false)
	else: scanning=0.

func _process(delta):
	if test: return
	if quitting: return
	var dt:=minf(.08,delta)
	if tour and menu=="":
		tour.play(dt)
		return
	if menu=="":
		scope=Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT)
		step_age+=dt
		if not clock_held:
			land.time=minf(900.,land.time+dt*4.)
			if land.time>=900: clock_held=true
		move(dt)
		land.update(dt)
		_update_camera(dt)
		if scope:
			scope_point=land.probe(cam.position,-cam.global_basis.z)
			if scope_point.is_finite() and land.sidewalk(Vector2(scope_point.x,scope_point.z))>0.:
				scope_point=Vector3.INF
		land.mat.set_shader_parameter("footprint",last_step)
		land.mat.set_shader_parameter("age",step_age)
		sample_gauge(dt,Input.is_physical_key_pressed(KEY_E))
		flash=maxf(0.,flash-dt*1.9)
		hint_time=maxf(0.,hint_time-dt)
	weather.update(dt if menu=="" else 0.,land.wetness)

func capture(id:String):
	land.update(0.)
	_update_camera(0.)
	weather.update(.25,land.wetness)
	for j in 6: await RenderingServer.frame_post_draw
	get_viewport().get_texture().get_image().save_png("/tmp/lucid-"+id+".png")

func run_checks():
	# Exercise the real terrain, movement boundaries and objective conditions.
	await capture("game")
	var start:=Time.get_ticks_msec()
	for frame in 90:
		land.update(1./60.)
		weather.update(1./60.,land.wetness)
		await RenderingServer.frame_post_draw
	print("Rendered 90 frames in ",Time.get_ticks_msec()-start," ms")
	var t:=land.time
	switch_world()
	assert(t==land.time and not scenery.road_group.visible)
	await capture("off")
	switch_world()
	toggle_drone()
	eye=62.
	pitch=-.99
	pilot=Vector2(2,85)
	await capture("drone")
	scope=true
	scope_point=land.probe(cam.position,-cam.global_basis.z)
	assert(scope_point.is_finite())
	await capture("scope")
	scope=false
	toggle_drone()
	restart()
	land.time=900.
	assert(roundi(land.sample(DATA[2],true,land.time))==117)
	assert(roundi(land.sample(DATA[2],false,land.time))==37)
	assert(land.sample(SPAWN,true,0.)==0.)
	for i in 3:
		for waypoint in [Vector2(1.9,pilot.y),Vector2(1.9,DATA[i].y),DATA[i]]:
			for step in 1200:
				var v:Vector2=waypoint-pilot
				if v.length()<.2: break
				walk(v.normalized()*.15)
		if distance_to_gauge(i)>4.5:
			push_error("Station unreachable: "+str(i)+" at "+str(pilot))
			get_tree().quit(1)
			return
		for frame in 44: sample_gauge(1./60.,true)
		assert(scanned[i])
	assert(complete and menu=="report")
	await capture("report")
	restart()
	set_menu("paused")
	await capture("guide")
	print("All gauges logged. Verification complete.")
	quit_game()
