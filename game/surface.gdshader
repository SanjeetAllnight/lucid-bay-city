shader_type spatial;
render_mode cull_disabled;
uniform sampler2D noise_tex:repeat_enable,filter_linear_mipmap;
varying vec3 wp;
void vertex(){wp=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;}
void fragment(){
	vec2 uv=vec2(wp.x+wp.z,wp.y);
	float grit=texture(noise_tex,uv*.17).b;
	float mark=texture(noise_tex,uv*vec2(.08,.016)).r;
	vec3 base=pow(COLOR.rgb,vec3(2.2))*(.43+.41*grit+.63*mark);
	ALBEDO=base;
	ROUGHNESS=.28+mark*.46;
	METALLIC=.2;
}
