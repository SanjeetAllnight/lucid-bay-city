extends Node3D

# Static objects are batched by material, leaving the camera and survey
# instruments independent of the city geometry.
var land
var export_unreal := false
var road_group := Node3D.new()
var rng:=RandomNumberGenerator.new()
var obstacles := {}
var road_obstacles := []
var cabins := []
var material := ShaderMaterial.new()
var shine := StandardMaterial3D.new()
var uv:=PackedVector2Array()
var verts := PackedVector3Array()
var norms := PackedVector3Array()
var colors := PackedColorArray()
var lights := []
var signs := []

var iron=Color("445255")
var steel=Color("96a3a1")
var orange=Color("ff632c")
var lamp=Color("ffbb52")

func tri(a:Vector3,b:Vector3,c:Vector3,col:Color) -> void:
	var n := (b-a).cross(c-a).normalized()
	if n.length_squared()<.2: return
	for p in [a,c,b]:
		verts.append(p)
		norms.append(n)
		colors.append(col)

func quad(a:Vector3,b:Vector3,c:Vector3,d:Vector3,col:Color) -> void:
	tri(a,b,c,col)
	tri(a,c,d,col)

func box(p:Vector3,d:Vector3,c:Color,basis_in:=Basis.IDENTITY) -> void:
	var x:=basis_in.x*d.x*.5
	var y:=basis_in.y*d.y*.5
	var z:=basis_in.z*d.z*.5
	quad(p-x-y+z,p+x-y+z,p+x+y+z,p-x+y+z,c)
	quad(p+x-y-z,p-x-y-z,p-x+y-z,p+x+y-z,c)
	quad(p+x-y+z,p+x-y-z,p+x+y-z,p+x+y+z,c)
	quad(p-x-y-z,p-x-y+z,p-x+y+z,p-x+y-z,c)
	quad(p-x+y+z,p+x+y+z,p+x+y-z,p-x+y-z,c)
	quad(p-x-y-z,p+x-y-z,p+x-y+z,p-x-y+z,c)

func beam(a:Vector3,b:Vector3,r:float,c:Color) -> void:
	var f:=(b-a).normalized()
	if f.length_squared()<.1: return
	var side:=Vector3.UP if absf(f.y)<.98 else Vector3.FORWARD
	box((a+b)*.5,Vector3(r,r,a.distance_to(b)),c,Basis.looking_at(f,side))

func flush(mat:Material=material) -> ArrayMesh:
	var arrays:=[]
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX]=verts
	arrays[Mesh.ARRAY_NORMAL]=norms
	arrays[Mesh.ARRAY_COLOR]=colors
	if uv.size()>0:
		arrays[Mesh.ARRAY_TEX_UV]=uv
		uv=PackedVector2Array()
	var mesh:=ArrayMesh.new()
	mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,arrays)
	mesh.surface_set_material(0,mat)
	verts=PackedVector3Array()
	norms=PackedVector3Array()
	colors=PackedColorArray()
	return mesh

func attach(target:Node3D=self,mat:Material=material,shadow:=true) -> MeshInstance3D:
	var m:=MeshInstance3D.new()
	m.mesh=flush(mat)
	if not shadow: m.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	target.add_child(m)
	return m

func randf2(low:float,high:float) -> float:
	return rng.randf_range(low,high)

func point(x:float,z:float,raised:=false) -> Vector3:
	return Vector3(x,land.ground(Vector2(x,z),raised),z)

func block(p:Vector3,r:float) -> void:
	var key:=Vector2i(floori(p.x/8),floori(p.z/8))
	if not obstacles.has(key): obstacles[key]=[]
	obstacles[key].append(Vector3(p.x,p.z,r))

func open_position(p:Vector2) -> bool:
	var key:=Vector2i(floori(p.x/8),floori(p.y/8))
	for x in range(key.x-1,key.x+2):
		for z in range(key.y-1,key.y+2):
			for item in obstacles.get(Vector2i(x,z),[]):
				if p.distance_squared_to(Vector2(item.x,item.y))<item.z*item.z: return false
	var axes:=Vector2(absf(fposmod(p.x+40.,80.)-40.),absf(fposmod(p.y+7.5,80.)-40.))
	if minf(axes.x,axes.y)>12.57: return false
	for rect in cabins:
		if rect.has_point(p): return false
	if land.raised:
		for post in road_obstacles:
			if p.distance_squared_to(post)<.48: return false
	return true

func station(p:Vector3,idx:int) -> void:
	block(p,.68)
	box(p+Vector3.UP*1.5,Vector3(.12,4.4,.12),steel)
	box(p+Vector3.UP*.11,Vector3(.7,.24,.64),iron)
	box(p+Vector3.UP*1.32,Vector3(.64,1.03,.44),orange)
	box(p+Vector3.UP*1.59,Vector3(.68,.43,.46),iron)
	for j in 9:
		box(p+Vector3(.335,.86+j*.15,.24),Vector3(.11,.055,.08),Color.WHITE)
	for j in 3:
		var a:=j*TAU/3
		beam(p+Vector3.UP*1.02,p+Vector3(sin(a)*.79,0.,cos(a)*.79),.065,steel)
	box(p+Vector3.UP*3.36,Vector3(.48,.16,.48),iron)
	box(p+Vector3.UP*3.97,Vector3(.47,.1,.47),iron)
	attach()
	box(p+Vector3.UP*3.68,Vector3(.36,.49,.36),lamp)
	box(p+Vector3.UP*1.62,Vector3(.69,.16,.47),lamp)
	lights.append(attach(self,shine,false))
	var light:=OmniLight3D.new()
	light.light_color=lamp
	light.omni_range=6
	light.light_energy=2.7
	light.position=p+Vector3.UP*3.66
	add_child(light)
	signs.append(light)

func mark(idx:int) -> void:
	var complete:=shine.duplicate()
	complete.emission=Color("38ffcb")
	lights[idx].material_override=complete
	signs[idx].light_color=Color("78ffcf")

func reset_gauges():
	for i in lights.size():
		lights[i].material_override=null
		signs[i].light_color=lamp

var facade:=ShaderMaterial.new()
var bloom:=ShaderMaterial.new()
var storefront_glass:=ShaderMaterial.new()
var logo_mat:=StandardMaterial3D.new()
var storefronts:=[]
var windows:=[]
var lamps:=[]


var building_rows:=[]



func face(p:Vector3,dir:Vector3,width:float,height:float,tint:Color):
	var side:=Vector3.UP.cross(dir)*width*.5
	var y:=Vector3.UP*height*.5
	quad(p-side-y,p+side-y,p+side+y,p-side+y,tint)

func signboard(p:Vector3,dir:Vector3,w:float,h:float,idx:int):
	face(p,dir,w,h,Color.WHITE)
	var top:=idx/16.+.001
	var bottom:=(idx+1)/16.-.001
	for v in [Vector2(0,bottom),Vector2(1,top),Vector2(1,bottom),Vector2(0,bottom),Vector2(0,top),Vector2(1,top)]:
		uv.append(v)

# The export keeps the same seeded shop selection as the original city.
# Store awning lengths and actual directions for the rain and light passes.
var canopies:=[]
func shopfront(p:Vector3,n:Vector3,wide:float,i:int):
	var right:=Vector3.UP.cross(n)
	var up:=Vector3.UP
	var along:Vector3=abs(right)
	var depth:Vector3=abs(n)
	var near:=p.length()<183.
	var glass:=Color("60828b").lerp(Color("f5c492"),rng.randf())
	var interior:int=[0,1,2,3,4,5,6,4,7,3,4,1][i]
	var black:=Color("212629")
	var frame:Color=[Color("343a3c"),Color("384241"),Color("352b28")][i%3]
	var brass:=Color("be9459") if i in [0,2,5,6,8] else Color("8697a0")
	var stone:=Color("826e5a") if i in [0,2,5,6,8] else Color("596167")
	var bay:=(wide-.36)/5.
	var lintel:=p+up*4.38+n*.32
	box(lintel,along*wide+up*.92+depth*.72,frame)
	storefronts.append([lintel+n*.371,n,wide-.34,.81,i])
	for k in 5:
		# Consume the original variation sequence without changing other blocks.
		randf2(.39,.73)
		var door:bool=k==2
		var center:=p+right*(k-2)*bay
		var pane:=center+n*(.045 if door else .382)
		var base:=.21 if door else .51
		var step:float=(3.72-base)/3.
		if not door:
			box(center+n*.18+up*.25,along*(bay-.02)+up*.5+depth*.44,frame)
			box(center+n*.231+up*.486,along*(bay-.014)+up*.071+depth*.43,stone)
			face(pane-n*.012+up*2.08,n,bay,3.21,black)
		for row in 3:
			windows.append([pane+up*(base+step*(row+.5)),n,bay-.074,step-.015,Color((interior+.5)/8.,glass.r,0.)])
		box(center-right*bay*.5+n*.214+up*1.95,up*3.8+along*.077+depth*.44,frame)
		if door:
			# A recessed double door, centre stile, kick plates and pull handles.
			box(center+up*.125+n*.285,along*bay+up*.19+depth*.61,stone)
			box(center+up*1.39+n*.083,along*.061+up*2.37+depth*.052,frame)
			for s in [-1.,1.]:
				var jamb:Vector3=center+right*s*(bay*.5-.065)
				box(jamb+up*1.43+n*.17,up*2.53+depth*.31+along*.071,brass)
				box(center+right*s*.4+n*.084+up*.325,along*.717+up*.21+depth*.044,frame)
				if near:
					var pull:Vector3=center+right*s*.132+n*.168+up*1.365
					box(pull,up*.59+depth*.041+along*.038,brass)
					for h in [-.22,.22]:
						box(pull+up*h-n*.056,up*.029+depth*.106+along*.031,brass)
			box(center+n*.21+up*2.63,along*bay+depth*.44+up*.156,frame)
			box(center+n*.444+up*2.579,along*bay+depth*.028+up*.032,brass)
		else:
			if rng.randf()>.55:
				for slat in 5:
					box(pane+up*(3.61-.079*slat)+n*.047,along*(bay-.09)+up*.032+depth*.06,black)
			for j in 4:
				randf2(.25,1.35)
				randf2(-.64,.64)
			box(pane+n*.038+up*2.637,along*bay+up*.063+depth*.067,frame)
	box(p+right*bay*2.5+up*1.95+n*.207,up*3.8+depth*.44+along*.078,frame)
	var canopy:float=2.38 if i in [0,6] else 1.92 if i in [2,4,5,8,11] else .94
	var lip:=p+up*3.77+n*canopy
	var cloth:Color=[Color("462829"),Color("25313a"),Color("20443b"),Color("7c3929")][i%4]
	var crown:=p+up*3.79+n*canopy*.5
	box(crown,along*(wide-.17)+depth*canopy+up*.148,frame)
	if canopy>1.7 and i not in [0,6]:
		# Sloping fabric over a rigid valance.
		var slope:=.47
		var angle:=atan(slope/(canopy-.49))
		var panels:=17 if near and i in [2,4,8] else 1
		var span:float=(wide-.28)/panels
		for j in panels:
			var tint:=Color("cdb691") if panels>1 and j%2==0 else cloth
			var off:Vector3=right*(j-(panels-1)*.5)*span
			box(lip+off,along*(span-.002)+depth*.088+up*.333,tint)
			box(lip+off+up*.345-n*(canopy-.49)*.5,along*(span-.002)+depth*((canopy-.49)/cos(angle))+up*.055,tint,Basis(right,angle))
		# The slope meets the lower border of the shop sign.
		storefronts[-1]=[lintel+n*.375+up*.161,n,wide-.34,.506,i]
	else:
		box(lip,along*(wide-.22)+depth*.122+up*.238,frame)
		box(lip+n*.065-up*.06,along*(wide-.26)+depth*.023+up*.036,brass)
	if near:
		for s in [-1.,1.]:
			var pier:Vector3=p+right*s*(wide*.5-.129)+n*.23
			box(pier+up*2.18,along*.24+depth*.51+up*4.36,stone)
			box(pier+up*.393,along*.33+depth*.63+up*.79,frame)
			box(pier+up*3.56,along*.34+depth*.62+up*.257,stone)
			box(pier+up*3.405,along*.339+depth*.585+up*.049,brass)
			if canopy>1.7:
				var end:Vector3=lip+right*s*(wide*.5-.31)
				beam(end-up*.102,end-n*(canopy-.43)-up*.84,.046,iron)
		for h in [4.91,5.086]:
			box(p+up*h+n*.218,along*(wide+.02)+up*.115+depth*.978,stone)
		var fixture:=Color("ffd393") if i not in [3,7,9] else Color("bbddfc")
		if i in [0,6]:
			for j in 19:
				lamps.append([lip+n*.078+right*(j-9)*.42,Vector3(.085,.085,.085),Color("ffce72")])
		for j in [-1,0,1]:
			var mount:Vector3=crown+right*j*2.6+n*.19-up*.103
			box(mount,along*.49+depth*.24+up*.063,black)
			lamps.append([mount-up*.041,along*.397+depth*.147+up*.025,fixture])
	canopies.append([p,n,canopy,wide-.17,i])

# Relief follows the nine actual bays on each street elevation.
func elevation(v:Vector3,side:Vector3,n:Vector3,mode:int,floors:int,stone:Color):
	var along:Vector3=abs(side)
	var depth:Vector3=abs(n)
	var up:=Vector3.UP
	var bay:=26.75/9.
	var height:=floors*3.45
	var bronze:=Color("645347")
	var dark:=Color("273137")
	var light:=stone.lerp(Color("cebc99"),.45)
	if mode<2:
		for k in range(-4,5):
			var mullion:=v+side*(k+.5)*bay
			box(mullion+n*.087+up*(5.+height*.5),along*.108+up*height+depth*.23,dark)
			if k%3==1:
				box(mullion+n*.248+up*(5.+height*.5),along*.137+up*height+depth*.27,steel)
		for k in range(1,floors):
			box(v+up*(5.+k*3.45)+n*.025,along*26.72+depth*.207+up*.155,dark)
	else:
		for k in [-3,0,3]:
			var pier:Vector3=v+side*(k-1.5)*bay
			box(pier+n*.107+up*(5.+height*.5),along*.39+up*height+depth*.258,stone)
		for row in mini(8,floors):
			var floorline:=v+up*(5.+3.45*row)
			for k in range(-4,5):
				var ledge:=floorline+side*k*bay
				box(ledge+n*.14+up*.419,along*1.934+depth*.36+up*.125,light)
				if row<5:
					box(ledge+n*.094+up*3.035,along*2.01+depth*.265+up*.188,stone)
					box(ledge+n*.165+up*3.146,along*2.11+depth*.337+up*.064,light)
			if mode==5 and row%2==1:
				for k in [-3,3]:
					var balcony:Vector3=floorline+side*k*bay+up*.41
					box(balcony+n*.623,along*5.36+depth*1.32+up*.19,stone)
					for h in [.217,1.13]:
						box(balcony+n*1.231+up*h,along*5.23+depth*.057+up*.054,dark)
					for post in range(-11,12):
						box(balcony+n*1.22+side*post*.234+up*.622,along*.032+up*1.011+depth*.046,dark)
					for end in [-1.,1.]:
						box(balcony+n*.6+side*end*2.58+up*1.14,along*.043+depth*1.24+up*.06,bronze)
	for k in 3:
		box(v+n*.116+up*(height+4.54+.18*k),along*27.+depth*(.67+.31*k)+up*.136,light if k==2 else stone)

func front(p:Vector3,n:Vector3,wide:float,i:int):
	if export_unreal:
		shopfront(p,n,wide,i)
		return
	var right:=Vector3.UP.cross(n)
	var up:=Vector3.UP
	var depth:Vector3=abs(n)
	var along:Vector3=abs(right)
	var lintel:=p+up*4.38+n*.18
	box(lintel,along*wide+up*.88+depth*.46,iron)
	storefronts.append([lintel+n*.27,n,wide-.34,.84,i])
	var dark:=Color("182532")
	box(p+up*.33,along*wide+depth*.34+up*.66,dark)
	var glass:=Color("60828b").lerp(Color("f5c492"),rng.randf())
	var pane_w:=(wide-.36)/5.
	var start:=p-right*(wide-.36)*.5
	for k in 5:
		var pane:=start+right*(k+.5)*pane_w
		var tone:=glass*randf2(.39,.73)
		face(pane+up*2.26+n*.025,n,pane_w,3.35,Color("17252e"))
		for row in 3:
			var col:=tone if row==2 else tone*.76
			windows.append([pane+up*(1.24+row*1.07)+n*.047,n,pane_w-.09,1.04,col])
		box(pane-right*pane_w*.5+up*2.16+n*.11,up*3.74+depth*.18+along*.073,iron)
		if k==2:
			box(pane+up*1.5+n*.205,up*.63+depth*.085+along*.05,steel)
		elif rng.randf()>.55:
			for slat in 6:
				box(pane+up*(3.81-.095*slat)+n*.12,along*(pane_w-.1)+up*.046+depth*.04,dark)
		if k!=2:
			for j in 4:
				var h:=randf2(.25,1.35)
				var stock:=pane+n*.079+up*(.67+h*.5)+right*randf2(-.64,.64)
				box(stock,along*randf2(.13,.44)+up*h+depth*.03,dark)
	box(p+up*2.83+n*.14,along*wide+depth*.145+up*.097,dark)
	if i%3!=1:
		var awning:=p+up*3.74+n*.85
		box(awning,along*(wide-.3)+depth*1.76+up*.12,Color("29313d"))
		box(awning+n*.86-up*.12,along*(wide-.3)+depth*.06+up*.25,Color("642f27") if i%3==0 else iron)
		windows.append([awning-up*.067,Vector3.DOWN,wide-.52,.09,Color("ffce8e")])

func city_block(x:float,z:float,near:bool):
	var c:=point(x,z)
	var y:=c.y
	var h0:=rng.randi_range(6,16)
	var style:=rng.randi_range(0,5)
	var pad_color:=Color("4b5059")
	box(c+Vector3.UP*2.15,Vector3(53.91,5.7,53.91),pad_color)
	for a in [-1,1]:
		for b in [-1,1]:
			var corner:=c+Vector3(a*13.65,0,b*13.65)
			var floors:=h0+rng.randi_range(-3,9)
			if rng.randf()<.12: floors+=rng.randi_range(13,29)
			if abs(x)<60 and abs(z-60)<63: floors=clampi(floors,5,11)
			var high:=floors*3.45
			var top:=corner+Vector3.UP*(5+high)
			var key:=Vector2i(floori(x/80.),floori((z-32.5)/80.))
			roofs[key]=maxf(roofs.get(key,0.),top.y)
			var mode:=(style+rng.randi_range(0,2))%6
			if x>0 and x<65 and absf(z)<92: mode=2 if b==1 else 4
			var base_color:=Color("4b5054").lerp(Color("a28670"),randf2(0.,.68))
			building_rows.append([corner+Vector3.UP*(5.+high*.5),Vector3(26.75,high,26.75),Color((mode+.4)/6.,rng.randf(),rng.randf())])
			box(top,Vector3(27.22,.69,27.22),base_color)
			box(top+Vector3.UP*1.41,Vector3(12,3.,10),Color("64666b"))
			box(top+Vector3(4,3,-2),Vector3(3,2.,4),iron)
			if near:
				for m in 5:
					box(top+Vector3(-9+m*3,1.,8),Vector3(2.7,1.1,2.4),steel)
					box(top+Vector3(-9+m*3,1.62,8),Vector3(1.9,.22,1.6),iron)
			if floors>19:
				box(top+Vector3.UP*7,Vector3(.22,14.,.22),steel)
				lamps.append([top+Vector3.UP*14.,Vector3(.42,.52,.42),Color.RED])
			for n in [Vector3(a,0,0),Vector3(0,0,b)]:
				var side:=Vector3.UP.cross(n)
				var v:Vector3=corner+n*13.38
				for k in [-1,1]:
					box(v+side*k*13.18+Vector3.UP*(high*.5+5.),Vector3(.45,high,.45),base_color)
				if near and absf(x)<118. and absf(z)<160.:
					# Overflow pipes, masonry belt courses and roof edging.
					beam(v+n*.22+side*11.8,v+n*.22+side*11.8+Vector3.UP*(high+4.),.12,steel)
					for k in range(6,floori(high)+5,6):
						box(v+Vector3.UP*k+n*.21+side*11.8,Vector3(.21,.11,.21),iron)
					for k in [4.96,5.35]:
						box(v+Vector3.UP*k,abs(side)*27.+abs(n)*.85+Vector3.UP*.16,base_color)
					for k in range(0,mini(8,floors),2):
						var unit:Vector3=v+side*(5.+k*.72)+Vector3.UP*(5.+k*3.45)+n*.51
						box(unit,abs(n)*.8+Vector3.UP*.61+abs(side)*1.24,steel)
						for slot in 7:
							box(unit+n*.41+Vector3.UP*(slot-3)*.069,abs(n)*.05+Vector3.UP*.036+abs(side)*1.14,iron)
				if near:
					if export_unreal:
						if v.length()<165.: elevation(v,side,n,mode,floors,base_color)
						for k in range(3, floors, 3):
							box(v+Vector3.UP*(5.+3.45*k),abs(side)*26.75+abs(n)*.54+Vector3.UP*.09,base_color)
					elif mode<2 or mode==5:
						for k in range(-4,5):
							box(v+side*k*2.88+Vector3.UP*(high*.5+5),Vector3(.22,high,.22),iron)
					else:
						for k in range(1,floors,2):
							box(v+Vector3.UP*(5.+3.45*k),abs(side)*26.75+abs(n)*.58+Vector3.UP*.23,base_color)
					for k in range(-1,2):
						var variant:=rng.randi_range(0,11)
						var pos:Vector3=v+side*k*8.88
						if absf(pos.x)<62. and absf(pos.z)<80.:
							variant=posmod(roundi(pos.x/8.88)*7+roundi(pos.z/8.88)*5+style+(3 if pos.x<0 else 0),12)
						front(pos,n,8.73,variant)
						box(v+side*(k*8.88-4.39)+Vector3.UP*2.5,Vector3(.46,5.2,.46),base_color)
					if mode==3 or mode==4:
						fire_escape(v,side,n,mini(floors,10))
					if rng.randf()<.52:
						var blade:Vector3=v+side*10.+n*.82+Vector3.UP*10.4
						box(blade,abs(n)*1.45+abs(side)*.41+Vector3.UP*8.,iron)
						for s in [-1.,1.]:
							lamps.append([blade+n*.725,abs(side)*.42+abs(n)*.06+Vector3.UP*7.86,Color("ff6026")])
							var letter:String=["HOTEL","PIANO","GRAND","PLAZA","METRO","VINYL"][mode]
							if absf(x)<112 and absf(z)<156:
								blade_sign(blade+side*s*.22,side*s,letter,mode<3)

func blade_sign(p:Vector3,n:Vector3,word:String,warm:bool):
	var label:=Label3D.new()
	label.font=preload("res://bold.ttf")
	label.font_size=92
	label.pixel_size=.012
	label.line_spacing=14
	label.text="\n".join(word.split(""))
	label.modulate=Color(4.,.37,.08) if warm else Color(.23,2.6,3.8)
	label.outline_size=0
	label.position=p
	label.rotation.y=atan2(n.x,n.z)
	label.double_sided=false
	label.visibility_range_end=176
	add_child(label)

func fire_escape(p:Vector3,u:Vector3,n:Vector3,floors:int):
	for floor_num in floors:
		var edge:=p+Vector3.UP*(floor_num*3.45+5.4)
		var end:=edge+n*1.49
		box(edge+n*.71,abs(u)*5.8+abs(n)*1.59+Vector3.UP*.13,iron)
		beam(end-u*2.85+Vector3.UP,end+u*2.85+Vector3.UP,.066,iron)
		for k in 13:
			var post:=end+u*(k-6)*.475
			beam(post,post+Vector3.UP,.044,iron)
		if floor_num:
			for side in [.64,1.48]:
				beam(end-u*(2.52-side),end+u*(1.7+side*.43)-Vector3.UP*3.45,.096,iron)

func sidewalk(x:float,z:float):
	var p:=point(x,z)
	# Slope the whole slab to the same grade as the road.
	var grade:=Basis(Vector3(1,.002,0),Vector3.UP,Vector3(0,-.00055,1))
	box(p+Vector3.UP*.04,Vector3(62,.22,62),Color("84817c"),grade)
	for n in [Vector3.RIGHT,Vector3.LEFT,Vector3.FORWARD,Vector3.BACK]:
		var u:=Vector3.UP.cross(n)
		for i in range(-15,16):
			var d:Vector3=n*30.8+u*i*2.
			var pos:Vector3=p+grade*d
			box(pos+Vector3.UP*.091,abs(u)*1.974+abs(n)*.36+Vector3.UP*.16,Color("aaaba4"),grade)
			box(pos-n*2+Vector3.UP*.151,abs(n)*4+abs(u)*.027+Vector3.UP*.009,Color("363735"),grade)

func streetlights(pos:Vector3,dir:Vector3,live:bool):
	var dark:=Color("444b51")
	box(pos+Vector3.UP*.4,Vector3(.4,.9,.4),dark)
	box(pos+Vector3.UP*4,Vector3(.155,8,.155),steel)
	var end:=pos+Vector3.UP*8.+dir*2.45
	beam(pos+Vector3.UP*7.96,end,.132,steel)
	beam(pos+Vector3.UP*6.57,end-dir*.7,.095,steel)
	box(end,abs(dir)*.98+Vector3(.47,.19,.47),dark)
	lamps.append([end-Vector3.UP*.115,abs(dir)*.8+Vector3(.38,.06,.38),Color("ffdb91")])
	if live: lamp_at(end-Vector3.UP*.46,Color("ffba6c"),13.,19.)
	block(pos,.46)

func lamp_at(pos:Vector3,col:Color,radius:float,power:float):
	var l:=OmniLight3D.new()
	l.position=pos
	l.light_color=col
	l.omni_range=radius
	l.light_energy=power
	l.omni_attenuation=1.22
	l.distance_fade_enabled=true
	l.distance_fade_begin=51.
	l.distance_fade_length=36.
	add_child(l)

func traffic_light(origin:Vector3,dir:Vector3,index:int):
	var across:=Vector3.UP.cross(dir)
	var pole:=origin+across*10.25+dir*10.25
	pole.y=land.ground(Vector2(pole.x,pole.z),false)
	block(pole,.48)
	box(pole+Vector3.UP*3.78,Vector3(.23,7.56,.23),iron)
	box(pole+Vector3.UP*.55,Vector3(.47,1.12,.47),iron)
	var arm:=pole+Vector3.UP*6.75
	beam(arm,arm-across*14,.159,steel)
	beam(arm+Vector3.UP*.71,arm-across*9,.055,steel)
	var green:=absf(dir.x)>.5
	for k in [5.9,11.8]:
		var p:Vector3=arm-across*k-Vector3.UP*.82
		box(p,abs(across)*.55+abs(dir)*.35+Vector3.UP*1.62,Color("cc8427"))
		box(p+dir*.2,abs(across)*.47+abs(dir)*.15+Vector3.UP*1.48,Color("202328"))
		for j in 3:
			var led:=p+dir*.28+Vector3.UP*(j-1)*.48
			box(led+Vector3.UP*.188+dir*.1,abs(dir)*.29+abs(across)*.37+Vector3.UP*.045,iron)
			if (green and j==0) or (not green and j==2):
				lamps.append([led,abs(across)*.296+abs(dir)*.1+Vector3.UP*.31,Color("49ffbe") if green else Color("ff2b17")])
			else:
				box(led,abs(across)*.28+abs(dir)*.04+Vector3.UP*.27,Color("080a0d"))
	# Reflective green enamel street signs.
	var plaque:=arm-across*2.74+dir*.22-Vector3.UP*.38
	box(plaque,abs(across)*4.4+abs(dir)*.1+Vector3.UP*.62,iron)
	storefronts.append([plaque+dir*.096,dir,4.34,.57,index if not green else 15])
	# Push-button box and zebra crossing tactile strip.
	box(pole+Vector3.UP*1.14-dir*.14,Vector3(.2,.36,.2),orange)
	for step in range(7):
		var pad:Vector3=pole+across*(step*.45-.74)+dir*(-.93)
		box(pad+Vector3.UP*.163,abs(across)*.43+abs(dir)*.55+Vector3.UP*.04,Color("f4ac31"))
	var guide:=pole+Vector3.UP*2.65+dir*.2
	box(guide,Vector3(.55,.72,.55),iron)
	lamps.append([guide+dir*.29,abs(across)*.27+abs(dir)*.05+Vector3.UP*.28,Color("ff6332")])
	if origin.length()<140.:
		lamp_at(arm-across*5.9-Vector3.UP*.48,Color("1eb897") if green else Color("ff3313"),8.,4.8)

func city():
	for i in range(-6,6):
		for j in range(-6,6):
			var x:=i*80.+40.
			var z:=j*80.+72.5
			var close:=absf(x)<290 and absf(z)<328
			city_block(x,z,close)
			if absf(x)<335 and absf(z)<368:
				sidewalk(x,z)
			attach()
	for tower in building_rows:
		box(tower[0],tower[1],tower[2])
	attach(self,facade)
	for i in range(-3,4):
		for j in range(-4,4):
			var p:=point(i*80,j*80+32.5)
			if abs(i)<2 and abs(j)<4:
				for n in [Vector3.FORWARD,Vector3.RIGHT,Vector3.BACK,Vector3.LEFT]:
					traffic_light(p,n,12+posmod(-j,3))
			for s in [-1,1]:
				for b in [18.,53.]:
					var foot:=point(p.x+s*9.58,p.z+b)
					streetlights(foot,Vector3(-s,0,0),foot.length()<159)
					if i==0:
						var c:=Color("fa7536") if posmod(j+s,3) else Color("32c3ee")
						if foot.length()<160: lamp_at(foot+Vector3(s*1.6,2.6,-.5),c,8.,9.)
	attach()
	for rec in storefronts:
		signboard(rec[0],rec[1],rec[2],rec[3],rec[4])
	attach(self,logo_mat,false)
	for rec in windows:
		if rec[1]==Vector3.DOWN:
			box(rec[0],Vector3(1.25,.03,1.1),rec[4])
		else: face(rec[0],rec[1],rec[2],rec[3],rec[4])
	attach(self,storefront_glass,false)
	for rec in lamps:
		box(rec[0],rec[1],rec[2])
	attach(self,bloom,false)

func setup(terrain,stations:Array) -> void:
	land=terrain
	rng.seed=214
	storefront_glass.shader=preload("res://shop.gdshader")
	storefront_glass.set_shader_parameter("grain",preload("res://grain.png"))
	material.shader=preload("res://surface.gdshader")
	material.set_shader_parameter("noise_tex",preload("res://grain.png"))
	facade.shader=preload("res://facade.gdshader")
	facade.set_shader_parameter("grain",preload("res://grain.png"))
	bloom.shader=preload("res://lights.gdshader")
	logo_mat.texture_filter=BaseMaterial3D.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS_ANISOTROPIC
	logo_mat.albedo_texture=preload("res://signs.png")
	logo_mat.emission_enabled=true
	logo_mat.emission_texture=preload("res://signs.png")
	logo_mat.emission_energy_multiplier=1.75
	logo_mat.cull_mode=BaseMaterial3D.CULL_DISABLED
	shine.vertex_color_use_as_albedo=true
	shine.vertex_color_is_srgb=true
	shine.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	shine.emission_enabled=true
	shine.emission=Color("ff8f2b")
	shine.emission_energy_multiplier=2.
	shine.cull_mode=BaseMaterial3D.CULL_DISABLED
	# Continue the visual ground behind the boundary of the survey area.
	box(Vector3(0,-2.1,0),Vector3(1100,1,1100),Color("313e48"))
	attach(self,material,false).layers=2
	add_child(road_group)
	city()
	furnishings()
	metro()
	for i in stations.size():
		station(point(stations[i].x,stations[i].y),i)

var roofs:={}
var props:={}
var coats:={}
var cars:=[]
func prop(name_str:String,p:Vector3,angle:float) -> Node3D:
	if not props.has(name_str):
		props[name_str]=load("res://props/"+name_str+".glb")
	var node:Node3D=props[name_str].instantiate()
	add_child(node)
	node.position=p
	node.rotation.y=angle
	for child in node.find_children("*","MeshInstance3D"):
		child.visibility_range_end=160.
		for j in child.mesh.get_surface_count():
			var src:Material=child.mesh.surface_get_material(j)
			if not src: continue
			var glazing:=src.resource_name.begins_with("Blue tinted")
			if not glazing and not src.resource_name.begins_with("Lacquer"): continue
			if not coats.has(src):
				var coat:=ShaderMaterial.new()
				coat.shader=preload("res://vehicle.gdshader")
				coat.set_shader_parameter("tint",src.albedo_color)
				coat.set_shader_parameter("glazing",float(glazing))
				coats[src]=coat
			child.set_surface_override_material(j,coats[src])
	return node

func park(x:float,z:float,heading:float,which:String):
	var main:=absf(x)<8.7
	var p:=point(x,z,main)
	var node:=prop(which,p,heading)
	if main:
		node.rotation.z=-signf(x)*.073
		cars.append(node)
	var extent:=Vector2(1.37,2.68)
	if absf(sin(heading))>.5: extent=Vector2(2.68,1.37)
	cabins.append(Rect2(Vector2(x,z)-extent,extent*2.))
	if p.length()<114.:
		var front:Vector3=-node.basis.z
		lamp_at(p+front*2.69+Vector3.UP*.72,Color("ffeeca"),5.,2.7)
		lamp_at(p-front*2.65+Vector3.UP*.78,Color("ff2307"),3.3,1.62)

func update_road():
	for car in cars:
		var p:Vector3=car.position
		car.position.y=land.ground(Vector2(p.x,p.z),land.raised)
		car.rotation.z=-signf(p.x)*.073 if land.raised else 0.

func furnishings():
	var models:=["taxi","pearl","garnet","saloon"]
	for j in range(-3,3):
		var street:=32.5+j*80.
		for side in [-1.,1.]:
			var angle:=PI/2. if side<0. else -PI/2.
			for t in [23.,64.]:
				var p:=point(9.63*side,street+t)+Vector3.UP*.151
				prop("hydrant",p,angle)
				block(p,.53)
				prop("bin",p+Vector3.BACK*2.,angle)
				block(p+Vector3.BACK*2.,.72)
			# Bus bays and illuminated passenger information.
			var stop:=point(10.92*side,street+36.)+Vector3.UP*.15
			prop("shelter",stop,-angle)
			lamp_at(stop+Vector3.UP*2.24,Color("b6f1ff"),4.4,1.45)
			cabins.append(Rect2(Vector2(stop.x-1.,stop.z-2.65),Vector2(2.,5.3)))
			var offset:=0 if side<0 else 1
			for k in range(3):
				var dz:float=[20.5,45.,54.][k]+offset
				var variant:String=models[rng.randi_range(0,3)]
				if j==0 and k==0:
					variant="taxi" if side>0 else "pearl"
				if k!=1 or j%2==0:
					park(6.64*side,street+dz,0 if side>0 else PI,variant)
			for k in 3:
				park(side*(28.+k*9.),street+side*6.7,-side*PI*.5,models[(k+j+4)%4])
			if absi(j)<2:
				park(80.*side+6.5,street+45.,0,models[rng.randi_range(0,3)])

func flight_open(p:Vector2,altitude:float) -> bool:
	if absf(p.y-TRACK_Z)<3.45 and altitude<13.7: return false
	var a:=absf(fposmod(p.x+40.,80.)-40.)
	var b:=absf(fposmod(p.y+7.5,80.)-40.)
	if minf(a,b)<11.25: return true
	var k:=Vector2i(floori(p.x/80.),floori((p.y-32.5)/80.))
	return altitude>roofs.get(k,185.)+4.5

func flight_floor(p:Vector2) -> float:
	if absf(p.y-TRACK_Z)<3.45: return 13.8
	var k:=Vector2i(floori(p.x/80.),floori((p.y-32.5)/80.))
	return 2. if flight_open(p,0.) else roofs.get(k,185.)+4.6

var train:=Node3D.new()
var rumble:=AudioStreamPlayer3D.new()
const TRACK_Z=-51.
func metro():
	var steel_blue:=Color("29474c")
	for k in range(-10,11):
		var p:=Vector3(k*40.,8.,TRACK_Z)
		box(p,Vector3(40.,.45,5.2),iron)
		for side in [-1.,1.]:
			var girder:Vector3=p+Vector3(0,0,side*2.39)
			box(girder,Vector3(40.,1.25,.32),steel_blue)
			for h in [.65,-.65]:
				box(girder+Vector3.UP*h,Vector3(40.,.13,.57),steel)
			for x in range(-20,20,2):
				var foot:=girder+Vector3(x,0,0)
				box(foot,Vector3(.128,1.41,.51),steel)
				beam(foot+Vector3.UP*.64,foot+Vector3(0,1.86,0),.066,steel)
			for h in [1.2,1.85]:
				box(girder+Vector3.UP*h,Vector3(40.,.055,.055),steel)
			box(p+Vector3(0,.32,side*.96),Vector3(40,.19,.12),steel)
		for offset in [-14.,14.]:
			var pier:=p+Vector3(offset,-4.75,0)
			box(pier,Vector3(1.36,8.6,2.15),Color("797a74"))
			box(pier+Vector3.UP*3.9,Vector3(1.7,.85,5.7),steel)
			block(pier,1.52)
			box(pier-Vector3.UP*2.25,Vector3(1.38,.52,2.18),Color("d38a24"))
	attach()
	add_child(train)
	for i in 5:
		var coach:=prop("metro",Vector3((i-2)*17.,0.,0.),PI*.5)
		coach.reparent(train,false)
		for child in coach.find_children("*","MeshInstance3D"):
			child.visibility_range_end=350.
	rumble.stream=preload("res://train.wav")
	rumble.unit_size=29.
	rumble.max_distance=240.
	rumble.volume_db=-4
	train.add_child(rumble)
	if DisplayServer.get_name()!="headless": rumble.play()
	rail_motion(0.)

func rail_motion(t:float):
	train.position=Vector3(fposmod(422.+t*16.,880.)-440.,8.41,TRACK_Z)
