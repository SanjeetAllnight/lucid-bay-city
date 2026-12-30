shader_type spatial;
render_mode cull_disabled;
uniform sampler2D history: filter_linear, repeat_disable;
uniform sampler2D grain: repeat_enable, filter_linear_mipmap;
uniform float tick=30.0;
uniform vec2 footprint;
uniform float age=1.;
uniform float road=1.0;
uniform float clock_time=0.;
uniform float rain=0.7;
uniform sampler2D mirror_tex:filter_linear,repeat_disable;
uniform float mirror_strength=1.;
uniform vec3 sun;
varying vec3 pos;
varying float mm;

float water_at(vec2 p) {
	vec2 grid=clamp(p/640.+0.5,vec2(0.5/128.),vec2(127.5/128.));
	vec2 uv=vec2(grid.x,(grid.y+floor(tick))/31.);
	vec2 a=textureLod(history,uv,0.).rg;
	vec2 b=textureLod(history,uv+vec2(0.,1./31.),0.).rg;
	vec2 both=mix(a,b,fract(tick));
	return mix(both.g,both.r,road)*1000.;
}
float base(vec2 p) {
	float pad=1.-smoothstep(3.,9.,abs(p.x));
	return .002*p.x-.00055*p.y+road*.32*pad;
}
void vertex() {
	vec2 p=(MODEL_MATRIX*vec4(VERTEX,1.)).xz;
	mm=water_at(p);
	float on_water=smoothstep(10.,30.,mm);
	float wave=.014*sin(p.x*2.+p.y*3.+clock_time*2.)+.01*cos(p.x*3.-clock_time*1.3);
	VERTEX.y=base(p)+max(0.,mm-12.)*.0024+wave*on_water;
	pos=vec3(p.x, VERTEX.y,p.y);
}
float rings(vec2 p,float time) {
	vec2 cell=floor(p);
	float seed=fract(sin(dot(cell,vec2(23.27, 45.13)))*5422.37);
	vec2 uv=fract(p)-.5+vec2(seed-.5,fract(59.*seed)-.5)*.28;
	float t=fract(time+seed*6.5);
	float r=length(uv)-t*.31;
	return (1.-smoothstep(0.,.022,abs(r)))*(1.-t)*step(.48,seed);
}
void fragment() {
	vec2 p=pos.xz;
	vec3 grain1=texture(grain,p*.019).rgb;
	vec3 grain2=texture(grain,p*.116).rgb;
	float patch=texture(grain,p*.004).r;
	float grit=grain2.b+.6*grain1.b-.8;
	float dist=length(CAMERA_POSITION_WORLD-pos);
	vec2 side=abs(mod(p-vec2(0.,32.5)+40.,vec2(80.))-40.);
	float across=min(side.x,side.y);
	float along=max(side.x,side.y);
	float axial=step(side.x,side.y);
	float meter=mix(p.x,p.y,axial);
	float wear=.59+.34*grain1.g+.48*grit+.21*grain2.g;
	float street=1.-smoothstep(8.7,8.95,across);
	float promenade=(1.-road)*(1.-smoothstep(8.55,8.75,abs(p.x)))*smoothstep(8.,9.,side.y);
	float line1=(1.-smoothstep(.065,.087,abs(across-.135)))*smoothstep(13.,13.2,along);
	float dash=(1.-smoothstep(.06,.094,abs(across-3.48)))*step(3.,mod(meter,6.))*smoothstep(14.,14.1,along);
	float shoulder=1.-smoothstep(.075,.11,abs(across-6.8));
	float zebra=step(9.05,along)*step(along,12.36)*step(across,8.2)*step(.385,fract(across*.94));
	float stop=(1.-smoothstep(.165,.22,abs(along-13.4)))*step(across,6.9);
	float white=max(max(dash,zebra),max(stop,shoulder*smoothstep(13.,14.,along)));
	vec3 asphalt=vec3(.043,.048,.056)*wear*(.65+.52*patch);
	float distress=smoothstep(.10,.66,grain2.g*.65+grain1.g*.35+.32*grit);
	asphalt=mix(asphalt,mix(vec3(.93,.48,.055),vec3(.7,.73,.71),white),max(line1,white)*(.36+.61*distress));
	vec2 tile=fract(p*vec2(1.5,3.));
	float seam=1.-.43*step(.46,max(abs(tile.x-.5),abs(tile.y-.5)));
	vec3 ground=mix(asphalt,vec3(.154,.148,.134)*wear*seam,max(1.-street,promenade));
	// Recessed circular iron covers with slotted tread.
	vec2 hole=mod(p-vec2(2.15,6.)+20.,40.)-20.;
	float disk=length(hole);
	float tread=.62+.24*smoothstep(.2,.26,abs(fract(dot(hole,vec2(16.,10.)))-.5));
	ground=mix(ground,vec3(.07,.074,.077)*tread,1.-smoothstep(.42,.435,disk));
	ground*=.52+.48*smoothstep(.012,.022,abs(disk-.39));
	float track=abs(mod(across,3.47)-1.735);
	vec2 stains=texture(grain,p*vec2(.32,.009)).rg;
	ground*=1.-.44*smoothstep(.55,.78,track)*(1.-smoothstep(.88,1.13,track))*(.54+stains.x);
	float slit=step(.48,abs(fract(p.x*.67)-.5))*smoothstep(12.,13.,along);
	ground*=1.-.18*slit;
	float wet=smoothstep(9.,22.,mm+grain1.r*4.-2.);
	float pool=smoothstep(17.,58.,mm);
	vec2 ripple1=texture(grain,p*.032+clock_time*vec2(.0018,.003)).rg-.5;
	vec2 ripple2=texture(grain,p*.055-vec2(.003,-.002)*clock_time).gr-.5;
	float drops=rain*(rings(p*1.8,clock_time*1.5)+rings(p*2.7+1.32,clock_time*1.16))*(1.-smoothstep(10.,48.,dist));
	vec3 n=normalize(cross(dFdy(pos),dFdx(pos)));
	if(n.y<0.){n=-n;}
	n=mix(n,vec3(0.,1.,0.),.73*pool);
	vec2 impact=p-footprint;
	float wave=length(impact)-age*1.75;
	float wake=(1.-smoothstep(.0,.19,abs(wave)))*(1.-smoothstep(.25,.96,age))*sin(wave*48.);
	n.xz+=.16*wake*impact;
	n=normalize(n+vec3(ripple1.x+ripple2.y,0.,ripple1.y+ripple2.x)*(.035+wet*.115)+vec3(drops*.2,0.,drops*.35));
	vec3 look=normalize(pos-CAMERA_POSITION_WORLD);
	vec3 ref=reflect(look,n);
	float fresnel=pow(1.-clamp(-dot(look,n),0.,1.),3.);
	vec2 wave_uv=vec2(SCREEN_UV.x,1.-SCREEN_UV.y);
	vec2 bump=vec2(dot(n,INV_VIEW_MATRIX[0].xyz),dot(n,INV_VIEW_MATRIX[2].xyz));
	vec2 rough=vec2(grain1.b,grain1.g)-.5;
	vec2 dc=vec2(.048,.145)*bump+vec2(.003,.015)*(rough+grit*.27);
	wave_uv+=dc*min(1.,dist/3.);
	vec3 mirrored=texture(mirror_tex,wave_uv).rgb;
	// A narrow reflection stretches in the direction of the road's grain.
	mirrored=.54*mirrored+.23*texture(mirror_tex,wave_uv+vec2(.001,.004)).rgb
	                 +.23*texture(mirror_tex,wave_uv-vec2(.001,.004)).rgb;
	mirrored=pow(mirrored,vec3(2.12))*mirror_strength;
	float slick=smoothstep(.23,.72,.59*grain1.r+.41*patch+grit*.13);
	float puddle=mix(.16,.75,slick)*smoothstep(0.,5.,tick);
	vec3 deep=mix(vec3(.012,.046,.051),vec3(.004,.021,.036),pool);
	// Contact shadow beneath the parked curb lane and wet wheel tracks.
	float bay=mod(p.y-32.5,80.)-step(0.,p.x);
	float parking=min(abs(bay-20.5),abs(bay-54.));
	parking=min(parking,abs(bay-45.)+step(.5,mod(floor((p.y-32.5)/80.),2.))*10.);
	float occl=smoothstep(.04,.82,max(abs(abs(p.x)-6.64)-.9,parking-2.21));
	occl=mix(.24+.76*occl,1.,smoothstep(146.,169.,abs(p.y)));
	ground*=occl;
	ALBEDO=mix(ground*(1.-.32*min(tick/10.,1.)),deep,wet);
	ROUGHNESS=mix(.71,.25,clamp(wet+puddle,0.,1.));
	SPECULAR=.29;
	float polish=mix(.024+fresnel*.09,puddle*(.26+fresnel*.77),min(tick/8.,1.));
	polish=mix(polish,.14+.55*fresnel,wet);
	EMISSION=mirrored*polish*occl+vec3(.007,.016,.021)*wet+drops*.16*(wet+.22);
	NORMAL=normalize(mat3(VIEW_MATRIX)*n);
}
