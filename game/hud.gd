extends Control

const SANS=preload("res://sans.ttf")
const BOLD=preload("res://bold.ttf")
const MONO=preload("res://mono.ttf")
const WHITE=Color("f6f8f3")
const GOLD=Color("ffcb69")
const DARK=Color("10232a")
const MINT=Color("8ff4d6")
const FAINT=Color("c6d8dc")
const INK=Color("101e26e8")
const SHADE=Color(0.02,0.06,0.08,.66)
const DIM=Color(1,1,1,.35)
var g
var w:float
var h:float
var zones:={}
var clock:=0.

var field:GradientTexture2D

func _ready():
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	field=GradientTexture2D.new()
	field.fill=GradientTexture2D.FILL_LINEAR
	field.fill_from=Vector2(0,0)
	field.fill_to=Vector2(0,1)
	var grad:=Gradient.new()
	grad.offsets=PackedFloat32Array([0.,.22,.62,.82,1.])
	grad.colors=PackedColorArray([Color("05111ecc"),Color("05111e00"),Color("05111e00"),Color("05111e33"),Color("05111ec4")])
	field.gradient=grad

func _process(dt):
	clock+=dt
	queue_redraw()

func label(x:float,y:float,s:String,sz:=18,color:=WHITE,font:Font=SANS,align:=0,shadow:=true):
	var pt:=Vector2(roundf(x),roundf(y))
	if align!=0:
		var wid:=font.get_string_size(s,HORIZONTAL_ALIGNMENT_LEFT,-1,sz).x
		pt.x-=roundf(wid*(.5 if align==1 else 1.))
	if shadow:
		draw_string(font,pt+Vector2(0,2),s,HORIZONTAL_ALIGNMENT_LEFT,-1,sz,Color(0,0,0,.55))
	draw_string(font,pt,s,HORIZONTAL_ALIGNMENT_LEFT,-1,sz,color)

func line(a:Vector2,b:Vector2,c:Color,width:=1.5):
	draw_line(a,b,c,width,true)

func chip(x:float,y:float,key:String,title:String):
	var wide:=maxf(25,MONO.get_string_size(key,HORIZONTAL_ALIGNMENT_LEFT,-1,14).x+15)
	var r:=Rect2(x,y-19,wide,26)
	draw_rect(r,SHADE)
	draw_rect(r,Color(1,1,1,.66),false,1.)
	label(x+wide*.5,y-1,key,14,WHITE,MONO,1)
	label(x+wide+10,y,title,16)

func logo(x:float,y:float):
	var c:=Vector2(x,y)
	for j in range(2,-1,-1):
		var p:=c+Vector2(0,j*7.)
		var v:=PackedVector2Array([p+Vector2(-17,0),p+Vector2(0,-8),p+Vector2(17,0),p+Vector2(0,8)])
		draw_colored_polygon(v,GOLD if j==0 else WHITE)
		draw_polyline(v,SHADE,1.)
	label(x+30,y+14,"L U C I D",21,WHITE,BOLD)
	label(x+135,y+13,"/   FLOODLINE",15,FAINT,MONO)

func compass():
	var heading:float=fposmod(-rad_to_deg(g.yaw),360.)
	var center:=w*.5
	for d in range(-45,46):
		var a:=roundi(heading)+d
		if a%5!=0: continue
		var x:=center+(float(a)-heading)*5.
		var cardinal:=a%45==0
		var col:=Color(WHITE,(1.-smoothstep(30.,46.,absf(d))))
		if cardinal and col.a>.28:
			var name_str:String=["N","NE","E","SE","S","SW","W","NW"][posmod(a,360)/45]
			label(x,46,name_str,18,GOLD if name_str=="N" else col,BOLD,1)
		else:
			line(Vector2(x,43),Vector2(x,33 if a%15==0 else 38),col,1.5)
	draw_colored_polygon(PackedVector2Array([Vector2(center-5,54),Vector2(center+5,54),Vector2(center,61)]),GOLD)

func meter():
	var x:=w-42
	var n:int=roundi(g.land.time)
	var line_y:=75.
	var running:bool=not g.clock_held
	var status:="STORM END" if n==900 else ("LIVE   4x" if running else "HELD")
	label(x-113,50,status,14,GOLD,MONO,2)
	label(x,54,"%02d:%02d"%[n/60,n%60],30,WHITE,MONO,2)
	line(Vector2(x-204,line_y),Vector2(x,line_y),DIM,3.)
	line(Vector2(x-204,line_y),Vector2(x-204+n*204./900.,line_y),GOLD,3.)
	for j in 6: line(Vector2(x-j*40.8,line_y+5),Vector2(x-j*40.8,line_y+8),DIM)
	label(x,108,"15 MIN   /   60 mm/h",14,WHITE,MONO,2)

func waypoint():
	if g.complete: return
	var id:int=g.target
	var pos:Vector2=g.DATA[id]
	var p:Vector3=g.scenery.point(pos.x,pos.y)+Vector3.UP*4.25
	var dist:float=g.distance_to_gauge(id)
	if dist<=4.5 and not g.drone:
		var y:=h*.69
		draw_rect(Rect2(w/2-175,y-30,350,61),INK)
		label(w*.5,y+7,"Hold E   /   Log "+g.NAMES[id],19,WHITE,SANS,1)
		draw_rect(Rect2(w/2-175,y+27,350*g.scanning/.7,4),MINT)
		return
	var xy:Vector2=g.cam.unproject_position(p)
	var delta:Vector3=g.cam.to_local(p)
	var on_screen:=delta.z<0 and Rect2(94,194,w-188,h-307).has_point(xy)
	if not on_screen:
		xy=Vector2(w-100 if delta.x>0 else 100,h*.54)
		if delta.z<0 and absf(delta.x)<-delta.z*.72:
			xy=Vector2(clampf(g.cam.unproject_position(p).x,190,w-190),h-172 if delta.y<0 else 200)
		var dir:=Vector2(delta.x,-delta.y).normalized()
		if delta.z>0: dir=Vector2.RIGHT if delta.x>0 else Vector2.LEFT
		for j in [-1,1]:
			line(xy+dir*40,xy+dir*31+dir.orthogonal()*j*8,GOLD,3)
	else:
		var end:=xy
		xy.y-=46.+sin(clock*2.1)*2.
		line(xy,end,Color("ffffffcc"),1.6)
		draw_circle(end,3.5,GOLD)
	var box:=PackedVector2Array([xy+Vector2(0,-23),xy+Vector2(23,0),xy+Vector2(0,23),xy+Vector2(-23,0),xy+Vector2(0,-23)])
	draw_colored_polygon(box,DARK)
	draw_polyline(box,GOLD,2.6,true)
	label(xy.x,xy.y+6,"%02d"%(id+1),16,GOLD,BOLD,1,false)
	var dist_text:="F   Land" if g.drone and dist<=4.5 else "%d m"%ceili(dist)
	draw_rect(Rect2(xy.x-40,xy.y-57,80,25),SHADE)
	label(xy.x,xy.y-39,dist_text,15,WHITE,MONO,1,false)

func readings():
	var d:float=g.land.sample(g.pilot,g.land.raised,g.land.time)
	var title:="BELOW DRONE" if g.drone else "AT YOUR FEET"
	label(44,h-117,title,15,FAINT,MONO)
	label(42,h-72,"%d mm"%roundi(d),40,WHITE,BOLD)
	chip(44,h-32,"Q","Lower avenue" if g.land.raised else "Raise avenue")
	var top:=h-32.
	chip(w-426,top,"F","Land" if g.drone else "Drone")
	chip(w-310,top,"T","Run storm" if g.clock_held else "Hold storm")
	chip(w-136,top,"ESC","Guide")
	if g.drone:
		label(w-43,h-82,"SPACE   Ascend     C   Descend",16,WHITE,MONO,2)
	if g.weather.muted: label(w-42,135,"SOUND OFF",15,FAINT,MONO,2)
	if g.scope: return
	if g.hint_time>0:
		var wide:=SANS.get_string_size(g.hint,HORIZONTAL_ALIGNMENT_LEFT,-1,18).x+44
		draw_rect(Rect2((w-wide)/2,h-130,wide,42),INK)
		label(w/2,h-103,g.hint,18,WHITE,SANS,1,false)
	elif clock<12. and not g.drone:
		label(w*.5,h-101,"WASD   Move      SHIFT   Sprint      MOUSE   Look",16,WHITE,MONO,1)
	if g.complete:
		label(44,100,"SURVEY COMPLETE   /   TAB   Report",17,MINT,MONO)
	else:
		label(43,102,"Log the flood gauges",24,WHITE,BOLD)
		label(44,132,"%d / 3    %s"%[g.scanned.count(true),g.NAMES[g.target]],17,GOLD,MONO)

func button(name_str:String,title:String,x:float,y:float,width:float,active:=false):
	var rect:=Rect2(x,y,width,54)
	zones[name_str]=rect
	var hover:=rect.has_point(get_local_mouse_position())
	draw_rect(rect,WHITE if hover else (GOLD if active else Color("30444c")))
	label(x+width/2,y+34,title,17,DARK if hover or active else WHITE,BOLD,1,false)

func dialog():
	draw_rect(Rect2(0,0,w,h),Color(.01,.035,.05,.65))
	var x:=w*.5-350.
	var y:=h*.5-332.
	draw_rect(Rect2(x,y,700,664),Color("11232bf9"))
	draw_rect(Rect2(x,y,700,4),GOLD)
	x+=44.
	logo(x+16,y+45)
	if g.menu=="report":
		label(x,y+129,"Survey complete",42,WHITE,BOLD)
		label(x,y+168,"Depth after 15 minutes of rain at each logged location",19,FAINT)
		var cols:=[0,280,470]
		for i in 3:
			label(x+cols[i],y+234,["GAUGE","RAISED ROAD","LEVEL ROAD"][i],16,GOLD,MONO)
		for i in 3:
			var line_y:=y+282+i*55.
			line(Vector2(x,line_y-31),Vector2(x+610,line_y-31),DIM,1.)
			label(x,line_y,"%02d    %s"%[i+1,g.NAMES[i]],19)
			for j in 2:
				var d:float=g.land.sample(g.DATA[i],j==0,900.)
				label(x+cols[j+1],line_y,"%d mm"%roundi(d),21,WHITE,MONO)
		label(x,y+469,"The raised road holds water on the east side.",21,WHITE,SANS)
		label(x,y+503,"Lowering it sends more water west. The total stays at 6,144 m³.",17,FAINT)
		label(x,y+546,"SYNTHETIC CITY    /    CLOSED BOUNDARIES",14,GOLD,MONO)
	else:
		label(x,y+122,"Field guide",39,WHITE,BOLD)
		label(x,y+158,"Reach each amber beacon on foot. Hold E within 4.5 m to log it.",17,FAINT)
		label(x,y+186,"Hold the right mouse button to compare depths at the crosshair.",17,FAINT)
		var keys:=["WASD   /   Mouse","Shift   /   Space","F   /   Space   /   C","Q","T   /   R","Wheel   /   [  ]","Home   /   H","M   /   F11"]
		var values:=["Move   /   Look","Sprint   /   Jump","Drone   /   Rise   /   Descend","Raise or lower the avenue","Hold or play   /   Restart storm","Seek through the storm","Return to start   /   Hide HUD","Toggle sound   /   Fullscreen"]
		for i in keys.size():
			label(x,y+235+i*36,keys[i],16,GOLD,MONO)
			label(x+276,y+235+i*36,values[i],17)
		label(x,y+541,"Recorded simulation. Relief and visible water are exaggerated.",16,FAINT)
		label(x,y+564,"Depth readings use the original data. No real flood predictions.",16,FAINT)
	button("resume","Keep exploring" if g.menu=="report" else "Resume",x,y+588,226,true)
	button("reset","Restart survey",x+239,y+588,218)
	button("quit","Quit",x+470,y+588,142)

func _input(event):
	if g.menu=="" or g.test: return
	if event is InputEventMouseButton and event.pressed and event.button_index==MOUSE_BUTTON_LEFT:
		for b in zones:
			if zones[b].has_point(get_local_mouse_position()):
				if b=="quit": g.quit_game()
				elif b=="reset": g.restart()
				else: g.set_menu("")
				get_viewport().set_input_as_handled()
				return

func _draw():
	w=size.x
	h=size.y
	draw_texture_rect(field,Rect2(Vector2.ZERO,size),false)
	if g.flash>0: draw_rect(Rect2(Vector2.ZERO,size),Color(.7,.95,1.,g.flash*.5))
	if g.menu!="":
		dialog()
		return
	if g.hidden_hud: return
	logo(60,43)
	meter()
	compass()
	readings()
	if g.scope:
		scope_panel()
	else:
		waypoint()
	draw_circle(size*.5,4.2,SHADE)
	draw_circle(size*.5,2.35,WHITE)

func scope_panel():
	var c:=size*.5
	for i in 4:
		var d:=Vector2.RIGHT.rotated(i*PI/2.)
		line(c+d*11,c+d*33,GOLD,2.)
		draw_arc(c,54,i*PI/2.+.12,(i+1)*PI/2.-.12,32,Color(1,1,1,.65),1.6,true)
	draw_rect(Rect2(c.x-188,c.y+80,376,106),INK)
	var pos:Vector3=g.scope_point
	if not pos.is_finite():
		label(c.x,c.y+142,"Aim at the street",19,WHITE,SANS,1)
		return
	var xy:=Vector2(pos.x,pos.z)
	label(c.x,c.y+105,"DEPTH SCAN   /   %d m"%roundi(pos.distance_to(g.cam.position)),15,GOLD,MONO,1)
	for i in 2:
		var x:=c.x-90+180*i
		var d:float=g.land.sample(xy,i==0,g.land.time)
		label(x,c.y+134,"RAISED ROAD" if i==0 else "LEVEL ROAD",14,FAINT,MONO,1)
		label(x,c.y+168,"%d mm"%roundi(d),26,MINT if g.land.raised==(i==0) else WHITE,BOLD,1)
