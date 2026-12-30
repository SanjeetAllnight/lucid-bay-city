// Power.x distinguishes rotating tyre/rim (-1), steering-only caliper (-2)
// and everything attached to the body. Work in model metres before yaw.
if (Power.x>-.65 || Power.x< -2.35 || Radius<=0.) return float3(0,0,0);
float x=LocalXY.x-.37*Power.y, y=LocalXY.y+.61*Power.y;
float3 p=float3(x-sign(x)*Axle,y-sign(y)*Track,Power.y-Radius);
float3 q=p;
if(Power.x> -1.5){
    float s=sin(WheelAngle), c=cos(WheelAngle);
    q.x=p.x*c+p.z*s;
    q.z=p.z*c-p.x*s;
}
// Steer is wheelbase / turning radius. The inside wheel follows a
// smaller circle than the outside wheel. The rear pair stays straight.
if(x>0.){
    float a=atan(Steer/max(.55,1.-Steer*sign(y)*Track/(2.*Axle)));
    q.xy=float2(q.x*cos(a)-p.y*sin(a),q.x*sin(a)+p.y*cos(a));
}
float3 d=q-p;
return 100.*float3(d.x*cos(Heading)-d.y*sin(Heading),d.x*sin(Heading)+d.y*cos(Heading),d.z);
