#include "Gravity2.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/AutomationCommon.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"

AGravity2::AGravity2() { PrimaryActorTick.bCanEverTick = true; }
void AGravity2::BeginPlay() { Super::BeginPlay(); }
void AGravity2::Tick(float DeltaTime) { Super::Tick(DeltaTime); }
void AGravity2::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) { Super::SetupPlayerInputComponent(PlayerInputComponent); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTest_Yercekimi, "OyunTestleri.Dinamik.YercekimiTesti",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

    bool FTest_Yercekimi::RunTest(const FString& Parameters)
{
    static TStrongObjectPtr<AStaticMeshActor> DusenNesne;

    // haritayı
    FAutomationEditorCommonUtils::LoadMap(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson"));
    if (UWorld* PreparedWorld = GEditor->GetEditorWorldContext().World())
    {
        PreparedWorld->GetPackage()->SetDirtyFlag(false);
    }

    //Simülasyonu başlat
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(true));

    // Küpü 1500 yüksekliğinde, itme kuvveti olmadan saf yerçekimiyle doğurt
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
        {
            UWorld* PIEWorld = GEditor->PlayWorld;
            if (!PIEWorld) return false;

            // 1500 koordinatında saf serbest düşüş için spawn
            AStaticMeshActor* SpawnedActor = PIEWorld->SpawnActor<AStaticMeshActor>(
                AStaticMeshActor::StaticClass(), FVector(0.f, 0.f, 1500.f), FRotator::ZeroRotator);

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
                MeshComp->SetEnableGravity(true);

                MeshComp->WakeAllRigidBodies();
             
            }

            DusenNesne.Reset(SpawnedActor);
            return true;
        }));

    // düşüş için bekle
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(3.0f));

    //konum doğrulaması ve temizlik
    ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
        {
            if (DusenNesne.IsValid())
            {
                const float SonZ = DusenNesne->GetActorLocation().Z;

                TestTrue(
                    FString::Printf(TEXT("Yercekimi nesneyi asagi cekmeli. SonZ = %.2f"), SonZ),
                    SonZ < 300.f);

                DusenNesne->Destroy();
                DusenNesne.Reset();
            }
            return true;
        }));

    // gözlem süresi

    // kapat
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    return true;
}
