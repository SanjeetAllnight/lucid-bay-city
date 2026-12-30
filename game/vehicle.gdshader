shader_type spatial;
uniform vec3 tint:source_color;
uniform float glazing=0.;
varying vec3 wp;
varying vec3 n;
void vertex(){
	wp=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
	n=MODEL_NORMAL_MATRIX*NORMAL;
}
float rng(vec2 p){return fract(sin(dot(p,vec2(17.34,39.15)))*18451.67);}
void fragment(){
	vec3 view=normalize(wp-CAMERA_POSITION_WORLD);
	vec3 normal=normalize(n);
	vec3 r=reflect(view,normal);
	float grazing=pow(1.-abs(dot(normal,view)),3.);
	vec2 bay=vec2(r.z+r.x,r.y)/max(.27,max(abs(r.z),abs(r.x)))*vec2(12.,9.)+wp.zy*.45;
	float blinds=rng(floor(bay));
	vec2 edge=abs(fract(bay)-.5);
	float panel=smoothstep(.5,.65,blinds)*(1.-smoothstep(.34,.46,max(edge.x,edge.y)));
	vec3 env=vec3(.046,.089,.154)*(.4+.7*blinds)+mix(vec3(.34,.29,.19),vec3(.15,.28,.49),step(.72,blinds))*panel;
	env=mix(env,vec3(.19,.27,.32),smoothstep(.72,.97,r.y));
	ALBEDO=tint*.81;
	METALLIC=.43;
	ROUGHNESS=mix(.2,.14,glazing);
	EMISSION=env*(.05+.32*grazing+.4*glazing)*smoothstep(-.1,.42,r.y);
}
