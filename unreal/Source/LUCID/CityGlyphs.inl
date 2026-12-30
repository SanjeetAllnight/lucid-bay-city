// A single set of hand-drawn marks for the guide, pass and title screen.
// Draw in virtual pixels so the printed card has the same proportions.
auto Seal=[&](float X,float Y,float R,FLinearColor C)
{
    const float B=R*.14f;
    Dot(X+R*.21f,Y-R*.30f,.51f*R,Gold);
    for(int I=0;I<3;I++)
    {
        const float Extent=R*(1.f-.18f*I);
        Round(X-Extent,Y+.05f*R+.305f*R*I,Extent*2,B,B/2,C);
    }
    Round(X-.84f*R,Y-.30f*R,.15f*R,.45f*R,.04f*R,C);
    Round(X-.58f*R,Y-.75f*R,.16f*R,.90f*R,.04f*R,C);
};
auto Icon=[&](int K,float X,float Y,float Size,FLinearColor Paint)
{
    const float U=Size/24.f,Thick=FMath::Max(1.35f,1.72f*U);
    auto Line=[&](float A,float B,float C,float D)
    {
        Stroke(X+U*A,Y+U*B,X+U*C,Y+U*D,Thick,Paint);
        Dot(X+U*A,Y+U*B,.5f*Thick,Paint);
        Dot(X+U*C,Y+U*D,.5f*Thick,Paint);
    };
    auto Box=[&](float A,float B,float C,float D)
    {
        Line(A,B,C,B);Line(C,B,C,D);Line(C,D,A,D);Line(A,D,A,B);
    };
    auto Arc=[&](float A,float B,float R,float Begin=-UE_PI,float End=UE_PI)
    {
        for(int I=0;I<24;I++)
        {
            float P=Begin+(End-Begin)*I/24.f,Q=Begin+(End-Begin)*(I+1)/24.f;
            Stroke(X+U*(A+R*cos(P)),Y+U*(B+R*sin(P)),
                   X+U*(A+R*cos(Q)),Y+U*(B+R*sin(Q)),Thick,Paint);
        }
    };
    switch(K)
    {
    case CityBook::Prints:
        Box(-10,-6,10,8);Arc(0,1,4.1);
        Line(-5,-6,-3,-9);Line(-3,-9,3,-9);Line(3,-9,5,-6);
        Dot(X+7*U,Y-3*U,1.1*U,Paint);break;
    case CityBook::Parcels:
        Line(0,-10,9,-5);Line(0,-10,-9,-5);Line(9,-5,0,0);Line(-9,-5,0,0);
        Line(9,-5,9,5);Line(-9,-5,-9,5);Line(9,5,0,10);Line(-9,5,0,10);Line(0,0,0,10);
        Line(-4.5,-7.5,4.5,-2.5);break;
    case CityBook::Lines:
        Box(-8,-10,8,7);Line(-8,-6,8,-6);Line(-8,1,8,1);
        for(float I:{-1.f,1.f}) {Line(I*6,7,I*6,10);Line(I*4,4,I*5,4);}
        break;
    case CityBook::Goals:
        Arc(0,0,10.2);
        for(int I=0;I<5;I++)
        {
            float A=I*UE_PI*.4f-UE_PI*.5f,B=A+UE_PI*.4f;
            Line(4.2f*cos(A),4.2f*sin(A),4.2f*cos(B),4.2f*sin(B));
            Line(4.2f*cos(A),4.2f*sin(A),9.f*cos(A),9.f*sin(A));
        }
        break;
    case CityBook::Tracks:
        Line(-8,-9,-8,10);Box(-8,-9,10,3);
        for(int I=0;I<3;I++) Rect(X+(-8+I*6)*U,Y+(-9+I%2*6)*U,6*U,6*U,Paint);
        break;
    case CityBook::Dispatch:
        Dot(X,Y-2*U,2.15f*U,Paint);Line(0,-2,-4,10);Line(0,-2,4,10);Line(-3,7,3,7);
        for(float D:{5.5f,10.f}) for(float A:{0.f,UE_PI}) Arc(0,-2,D,A-.87f,A+.87f);
        break;
    case CityBook::Edition:
        Box(-9,-10,9,10);Line(-5,6,5,6);Box(-5,-6,5,2);
        Line(-5,2,-1,-2);Line(-1,-2,3,2);Dot(X+2.7f*U,Y-3.5f*U,U,Paint);break;
    }
};
auto Arrow=[&](float X,float Y,float R,FLinearColor C)
{
    Stroke(X-R,Y,X+R,Y,2.f,C);
    Stroke(X+.25f*R,Y-.75f*R,X+R,Y,2.f,C);
    Stroke(X+.25f*R,Y+.75f*R,X+R,Y,2.f,C);
};
