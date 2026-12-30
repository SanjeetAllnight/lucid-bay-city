extends SceneTree

# Local Linux build. Bundle imported resources as well as their remap files.
func _initialize():
	var out:=OS.get_cmdline_user_args()[0]
	var pack:=PCKPacker.new()
	if pack.pck_start(out)!=OK:
		quit(1)
		return
	for dir in ["res://","res://props","res://.godot/imported"]:
		for file in DirAccess.get_files_at(dir):
			if file=="storm.bin" or file.ends_with(".md5") or file.ends_with(".uid"): continue
			if file.get_extension() in ["wav","ttf","png","glb"]: continue
			var path:String=dir.path_join(file)
			if pack.add_file(path,path)!=OK:
				push_error(path)
				quit(1)
				return
	pack.add_file("res://.godot/uid_cache.bin","res://.godot/uid_cache.bin")
	quit(pack.flush())
