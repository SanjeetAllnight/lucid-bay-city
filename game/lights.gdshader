shader_type spatial;
render_mode unshaded,cull_disabled;
void fragment(){
	ALBEDO=pow(COLOR.rgb,vec3(2.2))*COLOR.a*5.5;
}
