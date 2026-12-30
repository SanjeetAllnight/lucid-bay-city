extends SceneTree
# Read the actual seeded layout, not a second random approximation of Bay City.
const City = preload("res://scenery.gd")
const Land = preload("res://land.gd")
const Game = preload("res://city.gd")
var city = City.new()
var sections = []
var models = {}
var manifest = {"lights":[], "instances":[], "blades":[], "sections":sections}
var raw: FileAccess

func vec(p):
	return [p.x,p.y,p.z]

func rgb(c):
	return [c.r,c.g,c.b]

func export_section(mesh, i, kind, model=""):
	var a = mesh.surface_get_arrays(i)
	var rec = {"kind":kind,"model":model,"offset":raw.get_position(),"count":len(a[0])}
	var m = mesh.surface_get_material(i)
	if model!="":
		rec["base"]=rgb(m.albedo_color.srgb_to_linear())
		rec["metal"]=m.metallic
		rec["rough"]=m.roughness
		rec["glow"]=m.emission_energy_multiplier if m.emission_enabled else 0.
	raw.store_buffer(a[Mesh.ARRAY_VERTEX].to_byte_array())
	raw.store_buffer(a[Mesh.ARRAY_NORMAL].to_byte_array())
	for k in [Mesh.ARRAY_COLOR,Mesh.ARRAY_TEX_UV,Mesh.ARRAY_INDEX]:
		rec[str(k)] = len(a[k]) if a[k]!=null else 0
		if rec[str(k)]: raw.store_buffer(a[k].to_byte_array())
	sections.append(rec)

func _initialize():
	call_deferred("extract")

func extract():
	var dir = OS.get_cmdline_user_args()[0]
	raw = FileAccess.open(dir+"/geometry.bin",FileAccess.WRITE)
	root.add_child(city)
	city.export_unreal=true
	city.setup(Land.new(),Game.DATA)
	for c in city.get_children():
		if c is MeshInstance3D:
			var m=c.mesh.surface_get_material(0)
			var kind="trim"
			if m==city.facade: kind="facade"
			elif m==city.bloom or m==city.shine: kind="lamps"
			elif m==city.storefront_glass: kind="shop"
			elif m==city.logo_mat: kind="signs"
			export_section(c.mesh,0,kind)
		elif c is OmniLight3D:
			manifest.lights.append([vec(c.position),rgb(c.light_color),c.omni_range,c.light_energy])
		elif c is Label3D:
			manifest.blades.append([vec(c.position),vec(c.basis.z),c.text.replace("\n","")])
	for c in city.find_children("*","MeshInstance3D",true,false):
		if c.get_parent()==city: continue
		var model=c.get_parent().scene_file_path.get_file().get_basename()
		assert(not model.is_empty())
		if not models.has(model):
			models[model]=true
			for i in c.mesh.get_surface_count(): export_section(c.mesh,i,"prop",model)
		var t=c.global_transform
		manifest.instances.append([model,vec(t.origin),vec(t.basis.x),vec(t.basis.y),vec(t.basis.z)])
	manifest["canopies"]=[]
	for rec in city.canopies:
		manifest.canopies.append([vec(rec[0]),vec(rec[1]),rec[2],rec[3],rec[4]])
	raw.close()
	manifest["spawn"]=vec(Vector3(Game.SPAWN.x,city.land.ground(Game.SPAWN,true)+1.78,Game.SPAWN.y))
	FileAccess.open(dir+"/layout.json",FileAccess.WRITE).store_string(JSON.stringify(manifest))
	print("Extracted ",len(sections)," sections and ",len(manifest.instances)," props ",models.keys())
	city.land.free()
	quit()
