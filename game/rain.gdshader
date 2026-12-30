shader_type spatial;
render_mode unshaded, cull_disabled, shadows_disabled, depth_draw_never;
uniform float phase;
uniform float strength;
void vertex(){
	vec3 home=INSTANCE_CUSTOM.xyz;
	vec3 p=mod(home+phase*vec3(2.6,-24.,1.3)-CAMERA_POSITION_WORLD+vec3(13.,8.,13.),vec3(26.,16.,26.))-vec3(13.,8.,13.);
	vec3 dir=normalize(vec3(-2.6,24.,-1.3));
	vec3 right=normalize(cross(dir,p));
	VERTEX=CAMERA_POSITION_WORLD+p+right*VERTEX.x*.011+dir*VERTEX.y*(.22+.21*INSTANCE_CUSTOM.w);
}
void fragment(){
	ALBEDO=vec3(.61,.81,.95);
	ALPHA=.24*strength*(1.-abs(2.*UV.y-1.));
}
