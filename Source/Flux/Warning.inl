// Inside FluxContact. Both the arena ring and countdown teeth are grouped
// in quads. Keep the original template for rotation and wave expansion.
void FitContour(const FFluxNav& Nav,FZone& Z)
{
    if(!Highline::Reserved(Nav.Spans,Z.Pos,(Z.Wave?2790.:Z.Radius)+80.))return;
    for(int Pass=0;Pass<3;Pass++){
        auto* Mesh=Pass==2?static_cast<UProceduralMeshComponent*>(Z.Ring->GetChildComponent(0)):Z.Ring;
        const int Id=Pass==1?1:0;
        auto* Section=Mesh?Mesh->GetProcMeshSection(Id):nullptr;
        if(!Section || Section->ProcVertexBuffer.Num()%4) continue;
        auto& Base=Z.Contour[Pass];
        if(Base.IsEmpty()){
            Base.Reserve(Section->ProcVertexBuffer.Num());
            for(const auto& Vertex:Section->ProcVertexBuffer) Base.Add(Vertex.Position);
        }
        const FTransform& Transform=Mesh->GetComponentTransform();
        auto& Out=Z.Warped;
        Out.SetNumUninitialized(Base.Num());
        for(int I=0;I<Base.Num();I+=4){
            FVector World[4];
            bool Valid=true;
            for(int K=0;K<4;K++){
                const FVector V=Base[I+K];
                World[K]=Transform.TransformPosition(V);
                World[K].Z=Highline::Floor(Nav.Spans,World[K])+6.+(Pass==2?2.:V.Z);
                Out[I+K]=Transform.InverseTransformPosition(World[K]);
                for(int J=0;J<K;J++)Valid&=Highline::LegalRise(World[J],World[K]);
            }
            // Skip pieces bridging two different heights across a parapet.
            if(!Valid)for(int K=1;K<4;K++) Out[I+K]=Out[I];
        }
        Mesh->UpdateMeshSection(Id,Out,{},{},{},{});
    }
}
