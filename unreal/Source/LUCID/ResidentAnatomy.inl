// Cached rest geometry shared by every pedestrian. The player uses the same
// underlying anatomy but keeps its own skeletal mesh and material.
struct ResidentAnatomy
{
    struct Part
    {
        TArray<V> P;
        TArray<int32> Tri;
    };
    Part Parts[4];
    bool Ready=false;
    ResidentAnatomy()
    {
        Ready=Read();
        if(Ready)
        {
            UE_LOG(LogTemp,Display,TEXT("LUCID RESIDENTS head+hand triangles %d+%d / %d+%d"),
                Parts[0].Tri.Num()/3,Parts[1].Tri.Num()/3,Parts[2].Tri.Num()/3,Parts[3].Tri.Num()/3);
        }
        else UE_LOG(LogTemp,Warning,TEXT("LUCID RESIDENTS using fallback faces and hands"));
    }
    bool Read()
    {
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Survey/Residents.bin"))) ||
           Bytes.Num()<8 || FMemory::Memcmp(Bytes.GetData(),"LCFACE01",8)) return false;
        int Offset=8;
        auto Word=[&](){
            uint16 Value=uint16(Bytes[Offset])|(uint16(Bytes[Offset+1])<<8);
            Offset+=2;
            return Value;
        };
        for(auto& M:Parts)
        {
            if(Bytes.Num()-Offset<8) return false;
            const int Points=Word();
            if(Word()!=0 || Points<3 || Points>10000) return false;
            const int Faces=Word();
            if(Word()!=0 || Faces<1 || Faces>20000 || Bytes.Num()-Offset<6*(Points+Faces)) return false;
            M.P.Reserve(Points);
            M.Tri.Reserve(Faces*3);
            for(int I=0;I<Points;++I)
            {
                V P;
                for(int Axis=0;Axis<3;Axis++) P[Axis]=int16(Word())*.001;
                M.P.Add(P);
            }
            for(int I=0;I<Faces*3;++I)
            {
                int Index=Word();
                if(Index>=Points) return false;
                M.Tri.Add(Index);
            }
        }
        return Offset==Bytes.Num();
    }
};
const ResidentAnatomy& Anatomy()
{
    static const ResidentAnatomy Data;
    return Data;
}
