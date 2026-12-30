// The surveyor is a single GPU-skinned component. The imported joints are
// children of a common root. Preserve the FBX bind axes and drive them with
// the same component-space gait used for contacts and the low-cost fallback.
struct PlayerRig
{
    UPoseableMeshComponent* Body=nullptr;
    UMaterialInstanceDynamic* Fabric=nullptr;
    int JointIndex[Canopy]{};
    FQuat Bind[Canopy];
    FTransform Root;
    int Triangles[3]{};
    float LastWet=-1;

    bool Init(ASurveyWalker* Walker,UProceduralMeshComponent* Ground)
    {
        auto* Asset=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Pedestrians/SK_Surveyor.SK_Surveyor"));
        if(!Asset || !Asset->GetSkeleton()) return false;
        const auto& Ref=Asset->GetRefSkeleton();
        const auto& Rest=Ref.GetRefBonePose();
        const auto* Data=Asset->GetResourceForRendering();
        if(Rest.IsEmpty() || !Data || Data->LODRenderData.Num()<3) return false;
        for(int I=0;I<3;++I) Triangles[I]=Data->LODRenderData[I].GetTotalFaces();
        static const FName Names[]={TEXT("chest"),TEXT("head"),TEXT("l_thigh"),TEXT("r_thigh"),
            TEXT("l_shin"),TEXT("r_shin"),TEXT("l_boot"),TEXT("r_boot"),TEXT("l_arm"),TEXT("r_arm"),
            TEXT("l_fore"),TEXT("r_fore"),TEXT("l_hand"),TEXT("r_hand")};
        static_assert(UE_ARRAY_COUNT(Names)==Canopy);
        Root=Rest[0];
        for(int I=0;I<Canopy;++I)
        {
            int K=JointIndex[I]=Ref.FindBoneIndex(Names[I]);
            if(K<=0 || Ref.GetParentIndex(K)!=0) return false;
            Bind[I]=(Rest[K]*Root).GetRotation();
        }
        V Shoulder=(Rest[JointIndex[RArm]]*Root).GetLocation();
        UE_LOG(LogTemp,Display,TEXT("LUCID SURVEYOR shoulder=%s triangles=%d/%d/%d sections=%d"),
            *Shoulder.ToString(),Triangles[0],Triangles[1],Triangles[2],Data->LODRenderData[0].RenderSections.Num());
        Body=NewObject<UPoseableMeshComponent>(Walker);
        Body->SetupAttachment(Ground);
        Body->SetSkinnedAssetAndUpdate(Asset);
        Body->SetCanEverAffectNavigation(false);
        Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetBoundsScale(1.28f);
        Body->SetVisibility(false);
        Body->RegisterComponent();
        // Update after the walking pawn has solved this frame's pose.
        Body->AddTickPrerequisiteActor(Walker);
        Fabric=Body->CreateDynamicMaterialInstance(0);
        return true;
    }
    void Pose(const FTransform* Rig,int Level)
    {
        if(Body->GetForcedLOD()!=Level+1) Body->SetForcedLOD(Level+1);
        for(int I=0;I<Canopy;++I)
        {
            const FTransform Target(Rig[I].GetRotation()*Bind[I],Rig[I].GetTranslation());
            Body->BoneSpaceTransforms[JointIndex[I]]=Target.GetRelativeTransform(Root);
        }
        Body->MarkRefreshTransformDirty();
    }
    void Wet(float Amount)
    {
        if(!Fabric || FMath::Abs(LastWet-Amount)<.024f) return;
        static const FName Wetness(TEXT("Wetness"));
        Fabric->SetScalarParameterValue(Wetness,Amount);
        LastWet=Amount;
    }
};
