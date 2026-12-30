shader_type sky;
uniform sampler2D cloud : repeat_enable,filter_linear_mipmap;
uniform vec3 sun;
uniform float storm = 0.5;
uniform vec2 drift;
void sky() {
	vec3 d=EYEDIR;
	float y=max(d.y,0.0);
	float facing=max(0.,dot(d,sun));
	vec2 uv=d.xz/(y+.22)*.154+drift;
	float n=texture(cloud,uv).r*.71+texture(cloud,uv*3.2).r*.22+texture(cloud,uv*10.).r*.07;
	vec3 horizon=mix(vec3(.23,.345,.475),vec3(.56,.35,.254),pow(facing,5.));
	vec3 sky=mix(horizon,vec3(.021,.046,.106),smoothstep(.0,.68,y));
	sky*=1.35-.9*smoothstep(.27,.76,n+storm*.11);
	COLOR=sky*(1.-.32*storm);
}
