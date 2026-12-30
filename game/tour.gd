extends RefCounted
# Deterministic in-engine camera pass. All walking uses the playable city colliders.
var g
var t:=0.

func play(dt:float):
	var old:=t
	t+=dt
	if t>=23.:
		g.quit_game()
		return
	g.land.time=720.+t*4.
	g.hud.clock=t+20.
	g.land.update(dt)
	g.weather.update(dt,g.land.wetness)
	g.flash=maxf(0.,g.flash-dt*1.9)
	g.hint_time=maxf(0.,g.hint_time-dt)
	var pos:Vector2=g.pilot
	if t<10.:
		var a:=smoothstep(1.,5.8,t)
		var b:=smoothstep(4.6,8.78,t)
		var turn:=smoothstep(3.24,6.1,t)
		var goal:=Vector2(1.95,32.5).lerp(Vector2(19.4,32.5),b)
		g.yaw=-turn*PI*.5
		g.pitch=-.071+.04*b
		g.walk(g.SPAWN.lerp(goal,a)-pos)
		var movement:float=g.pilot.distance_to(pos)
		g.speed=(g.pilot-pos)/dt
		var before:=floori(g.bob/PI)
		g.bob+=movement*1.48
		if floori(g.bob/PI)!=before:
			g.weather.footsteps(g.land.sample(g.pilot,true,g.land.time)>16.)
		g.sample_gauge(dt,t>8.8)
	else:
		if not g.drone: g.toggle_drone()
		var above:=smoothstep(10.,12.7,t)
		var skyline:=smoothstep(17.1,22.9,t)
		g.yaw=-PI*.5+.21*(1.-above)+2.0*skyline
		g.pitch=-.54-.42*above+.61*skyline
		g.eye=15.+7.*above+116.*skyline
		g.pilot=Vector2(19.4-19.*above,32.5+54.*skyline)
		if old<13. and t>=13.: g.switch_world()
		if old<15. and t>=15.: g.switch_world()
		g.scope=t>=14. and t<17.
		g.hidden_hud=t>17.1
	g._update_camera(dt)
	if g.scope: g.scope_point=g.land.probe(g.cam.position,-g.cam.global_basis.z)
