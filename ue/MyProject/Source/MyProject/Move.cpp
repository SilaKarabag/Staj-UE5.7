#include "Move.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/AutomationCommon.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTest_Hareket, "OyunTestleri.Dinamik.IleriHareketTesti",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

    bool FTest_Hareket::RunTest(const FString& Parameters)
{
    static TStrongObjectPtr<AStaticMeshActor> FizikNesnesi;
    static FVector BaslangicKonum;

    // harita
    FAutomationEditorCommonUtils::LoadMap(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson"));
    if (UWorld* PreparedWorld = GEditor->GetEditorWorldContext().World())
    {
        PreparedWorld->GetPackage()->SetDirtyFlag(false);
    }

    // simülasyonu (PIE) bu gerçek haritada başlat
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(true));

    // Küpü sahneye spawn et ve kuvvet uygula
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
        {
            UWorld* PIEWorld = GEditor->PlayWorld;
            if (!PIEWorld) return false;

            AStaticMeshActor* SpawnedActor = PIEWorld->SpawnActor<AStaticMeshActor>(
                AStaticMeshActor::StaticClass(), FVector(0.f, 0.f, 300.f), FRotator::ZeroRotator);

            if (!SpawnedActor) return false;

            SpawnedActor->SetMobility(EComponentMobility::Movable);

            UStaticMeshComponent* MeshComp = SpawnedActor->GetStaticMeshComponent();
            if (MeshComp)
            {
                MeshComp->SetMobility(EComponentMobility::Movable);
                UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
                MeshComp->SetStaticMesh(CubeMesh);

                MeshComp->SetCollisionProfileName(TEXT("PhysicsActor"));
                MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                MeshComp->RecreatePhysicsState();

                MeshComp->SetSimulatePhysics(true);
                MeshComp->WakeAllRigidBodies();

                // Küpü ileri doğru fırlat
                MeshComp->AddImpulse(FVector::ForwardVector * 250000.f, NAME_None, true);
            }

            BaslangicKonum = SpawnedActor->GetActorLocation();
            FizikNesnesi.Reset(SpawnedActor);
            return true;
        }));

    //küpün fırlayışı
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(3.0f));

    //Doğrulama ve temizlik
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
        {
            if (FizikNesnesi.IsValid())
            {
                FVector BitisKonumu = FizikNesnesi->GetActorLocation();
                float MesafeAlinan = FVector::Dist(BaslangicKonum, BitisKonumu);

                TestTrue(FString::Printf(TEXT("Nesne hareket etmeli. Mesafe = %.2f"), MesafeAlinan), MesafeAlinan > 1.f);
                FizikNesnesi->Destroy();
                FizikNesnesi.Reset();
            }
            return true;
        }));


    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
