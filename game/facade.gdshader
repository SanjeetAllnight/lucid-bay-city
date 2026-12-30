shader_type spatial;
render_mode cull_disabled;
uniform sampler2D grain: repeat_enable, filter_linear_mipmap;
uniform vec3 glasscolor;
varying vec3 wp;
varying vec3 normal;
float hash12(vec2 p) {
	vec3 p3=fract(p.xyx*.1031);
	p3+=dot(p3,p3.yzx+33.33);
	return fract((p3.x+p3.y)*p3.z);
}
void vertex(){
	wp=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
	normal=MODEL_NORMAL_MATRIX*NORMAL;
}
float border(float d,float width,float feather) {
	return smoothstep(width-feather,width+feather,d);
}
void fragment(){
	// Each bay is a shallow room. Intersect the view ray with all six
	// interior planes to give the lit offices depth at walking speed.
	vec3 n=normalize(normal);
	vec3 eye=normalize(wp-CAMERA_POSITION_WORLD);
	vec2 along=n.zx*vec2(1.,-1.);
	float alt=wp.y;
	float style=floor(COLOR.r*6.);
	float seed=floor(COLOR.b*240.);
	float pane=style<2.?1.65:(style<4.?2.55:3.0);
	vec2 xy=vec2(dot(wp.xz,along),alt);
	vec2 uv=vec2(xy.x/pane, (xy.y-5.0)/3.45);
	vec2 cell=floor(uv)+seed;
	float rnd=hash12(cell);
	float row=hash12(vec2(cell.y,seed));
	float weather=texture(grain,xy*vec2(.047,.012)).r;
	vec2 f=fract(uv);
	vec2 d=.5-abs(f-.5);
	float px=clamp(fwidth(uv.x)*.54,.002,.06);
	float gx=style<2.?.016:(style<4.?.123:.071);
	float gy=style<2.?.043:(style<4.?.174:.092);
	float inside=border(d.x,gx,px)*border(d.y,gy,px);
	vec2 local=clamp((f-vec2(gx,gy))/(1.-2.*vec2(gx,gy)),0.,1.);
	vec3 to_room=vec3(dot(eye.xz,along)/pane,eye.y/3.45,max(.0001,-dot(eye,n))/4.);
	vec3 start=vec3(local,0.);
	vec3 hit=(step(vec3(0.),to_room)-start)/(to_room+vec3(.00001));
	float distance_in=min(hit.z,min(hit.x,hit.y));
	vec3 room=start+to_room*distance_in;
	float vertical=step(hit.z,min(hit.x,hit.y));
	float ceiling=step(hit.y,min(hit.z,hit.x))*step(0.,eye.y);
	float u=vertical>.5?room.x:room.z;
	float light_on=step(.66-.37*COLOR.g,.27*row+.73*rnd);
	vec3 bulb=mix(vec3(.42,.76,1.),vec3(1.,.45,.18),step(.55,hash12(cell+9.)));
	bulb=mix(bulb,vec3(1.,.75,.47),step(.69,row));
	float lamp=(1.-smoothstep(.06,.085,abs(room.z-.49)))*(1.-smoothstep(.27,.31,abs(room.x-.5)))*ceiling;
	float dim=(.075+.14*room.y+.075*vertical+.11*ceiling)*(1.-.5*room.z);
	dim*=.45+.55*smoothstep(.01,.27,min(u,1.-u));
	float blinds=step(1.18-hash12(cell+11.)*.72,local.y);
	dim=mix(dim,.14+.035*cos(f.y*128.),blinds);
	float shelves=step(room.y,.08+.27*hash12(floor(vec2(u*7.,rnd*120.))));
	dim*=1.-.88*shelves;
	float division=1.-(1.-smoothstep(.009,.021,abs(f.x-.5)))*step(1.5,style);
	vec3 glow=bulb*light_on*(dim+lamp*2.2*(1.-blinds))*division;
	vec3 reflected=reflect(eye,n);
	float skyline=sin(reflected.x*6.+reflected.z*4.+.09*weather)*.04+.31;
	float skylight=smoothstep(skyline-.05,skyline+.23,reflected.y);
	vec3 glass=mix(vec3(.005,.011,.023),vec3(.046,.092,.17),skylight)*(.65+.52*rnd);
	float fresnel=pow(1.-abs(dot(eye,n)),3.);
	glow*=1.51-fresnel*.94;
	vec3 masonry=mix(vec3(.072,.088,.114),vec3(.28,.214,.166),COLOR.g);
	if(style<2.) masonry=vec3(.038,.057,.072);
	if(style==2.||style==4.) {
		vec2 brick=xy*vec2(3.,7.);
		brick.x+=floor(brick.y)*.5;
		masonry=mix(vec3(.21,.091,.063),vec3(.108,.074,.063),COLOR.g);
		masonry*=.75+.37*hash12(floor(brick));
		masonry+=.06*(1.-smoothstep(.004,.024,min(fract(brick.x),fract(brick.y))));
	}
	masonry*=.52+.58*weather;
	masonry*=.65+.35*smoothstep(.005,.03,min(abs(d.x-gx),abs(d.y-gy)));
	float band=1.-smoothstep(.012,.023,d.y);
	masonry*=1.-.38*band;
	ALBEDO=mix(masonry,vec3(.016,.027,.047),inside);
	EMISSION=inside*(glow+glass*(1.+fresnel)) + masonry*.024;
	ROUGHNESS=mix(.83,.24,inside);
	if(abs(n.y)>.5){ ALBEDO=vec3(.07,.076,.085);EMISSION=vec3(0.); }
}
