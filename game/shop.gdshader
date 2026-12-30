shader_type spatial;
render_mode cull_disabled;
uniform sampler2D grain: repeat_enable,filter_linear_mipmap;
varying vec3 world;
varying vec3 outward;
float seed(vec2 p) {return fract(sin(dot(p,vec2(71.19,9.22)))*7351.55);}
void vertex(){
	world=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
	outward=MODEL_NORMAL_MATRIX*NORMAL;
}
void fragment(){
	vec3 ray=normalize(world-CAMERA_POSITION_WORLD);
	vec3 n=normalize(outward);
	vec3 tangent=vec3(n.z,0.,-n.x);
	float u=dot(world,tangent);
	float y=world.y;
	float angle=max(.03,abs(dot(ray,n)));
	float store=floor(u/9.);
	vec2 uv=vec2(u,y)+vec2(dot(ray,tangent),ray.y)*min(10.,1.8/angle);
	float slat=fract(uv.y*2.65);
	float aisle=fract(uv.x*.44);
	float bottle=fract(uv.x*7.4);
	float stock=seed(floor(uv*vec2(7.4,2.65)));
	float bands=smoothstep(.06,.1,slat)*smoothstep(.028,.035,aisle);
	float object=step(.08,bottle)*step(.2+.79*stock,slat);
	float flicker=texture(grain,uv*.117).g;
	vec3 bulb=pow(COLOR.rgb,vec3(2.2))*4.5;
	vec3 interior=bulb*(.6+.7*flicker)*bands*(1.-object*.86);
	interior*=mix(.1,.96,step(.17,seed(vec2(store,1.5))));
	interior*=mix(.3,1.,smoothstep(1.,3.1,y));
	interior+=bulb*1.6*step(2.75,y)*step(.95,slat);
	vec3 r=reflect(ray,n);
	float glint=texture(grain,vec2(u*.032,y*.012)).r;
	vec2 hi=vec2(dot(r,tangent)*18.,r.y*12.);
	float hi_light=smoothstep(.36,.39,fract(hi.x))*smoothstep(.5,.54,fract(hi.y));
	ALBEDO=vec3(.013,.022,.032);
	EMISSION=interior*(.28+.72*angle)+vec3(.068,.137,.205)*glint*(1.-angle+hi_light*.64);
	ROUGHNESS=.175;
}
