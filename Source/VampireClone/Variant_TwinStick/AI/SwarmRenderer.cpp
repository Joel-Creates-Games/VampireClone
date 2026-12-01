// Fill out your copyright notice in the Description page of Project Settings.


#include "Variant_TwinStick/AI/SwarmRenderer.h"
#include <Kismet/GameplayStatics.h>

// Sets default values
ASwarmRenderer::ASwarmRenderer()
{
	ISMComponent = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("ISMComponent"));
	RootComponent = ISMComponent;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(TEXT("StaticMesh'/PCG/SampleContent/MeshSockets/Meshes/1M_CubeWithSocket.1M_CubeWithSocket'"));
	if (MeshAsset.Succeeded())
	{
		ISMComponent->SetStaticMesh(MeshAsset.Object);
	}
}

// Called when the game starts or when spawned
void ASwarmRenderer::BeginPlay()
{
	Super::BeginPlay();
	ISMComponent->SetVisibleInRayTracing(false);
	ISMComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ISMComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	ISMComponent->SetCanEverAffectNavigation(false);
	ISMComponent->SetCastShadow(false);

	ISMComponent->SetBoundsScale(10000.0f);
}

void ASwarmRenderer::RenderSwarmTransforms(const TArray<FTransform>& Transforms)
{
	ISMComponent->ClearInstances();
	if (Transforms.Num() > 0)
	{
		FVector Loc = Transforms[0].GetLocation();
		FVector Scale = Transforms[0].GetScale3D();
		GEngine->AddOnScreenDebugMessage(2, 0.0f, FColor::Cyan, FString::Printf(TEXT("Cube 0 - Loc: %s | Scale: %s"), *Loc.ToString(), *Scale.ToString()));
	}
	ISMComponent->AddInstances(Transforms, false, true);
	ISMComponent->UpdateBounds();
	ISMComponent->MarkRenderStateDirty();
}

// Called every frame
void ASwarmRenderer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

