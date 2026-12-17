// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "FlowFieldGrid.h"
#include "CombatMessageSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerHitSigniture, float, DamageAmount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerMoveRight, bool, IsRight);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEnemySpawnType, FGameplayTag, enemyTag);

USTRUCT()
struct FSwarmClosestData
{
	GENERATED_BODY()

	FVector enemyPos = FVector(0, 0, 0);
	FVector enemyScale = FVector(0, 0, 0);

	float swarmDistance = -1.0f;
	int swarmCombatPos = -1;
	int swarmEnemyPos = -1;

	bool operator==(const FSwarmClosestData& Other) const {
		return (swarmCombatPos == Other.swarmCombatPos) && (swarmEnemyPos == Other.swarmEnemyPos);
	}
};

USTRUCT()
struct FSwarmDamageData
{
	GENERATED_BODY()

	float damage = -1.0f;
	int swarmEnemyPos = -1;
	int swarmCombatPos = -1;
};

USTRUCT()
struct FSwarmPosData
{
	GENERATED_BODY()

	bool operator==(const FSwarmPosData& Other) const {
		return (swarmCombatPos == Other.swarmCombatPos) && (swarmEnemyPos == Other.swarmEnemyPos);
	}

	int swarmCombatPos = -1;
	int swarmEnemyPos = -1;
};

class ASwarmRenderer;

UCLASS()
class UCombatMessageSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	FOnPlayerHitSigniture OnPlayerHit;
	FOnPlayerMoveRight OnPlayerMoveRight;
	FOnEnemySpawnType OnEnemySpawnType;

	virtual TStatId GetStatId() const override;

private:
	UPROPERTY()
	ASwarmRenderer* _swarmRenderer = nullptr;

public:
	FVector* GetSwarmEnemyPosition(FSwarmPosData pos);
	FVector* GetSwarmEnemyScale(FSwarmPosData pos);
	bool GetSwarmEnemyChecked(FSwarmPosData pos);
	int SetSwarmManager(class ASwarmManager* swarm);
	void SetTwinStickCharacter(class ATwinStickCharacter* player);
	FSwarmClosestData GetClosestSwarm(FVector location, const FSwarmClosestData& enemyData = FSwarmClosestData{});
	void SwarmTakeDamage(FSwarmDamageData damageData);
	void SwarmTakeAOEDamage(const FVector& center, float radiusX, float radiusY, float damage);
	//void SwarmSpawnEnemies(int count);
	FVector* GetPlayerPosition();

private:
	FSwarmClosestData CheckClosestGrid(const FVector& Location, const FSwarmClosestData& enemyData = FSwarmClosestData{});

	//void CalculateEnemyOverlap();


	virtual void Tick(float DeltaTime) override;

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	FDelegateHandle PreActorTickHandle;
	void PreActorTick(UWorld* World, ELevelTick TickType, float DeltaSeconds);


	/// <summary>
	/// Collision logic for spatial hashing, we will check for collisions between enemies and the player or attacks
	/// </summary>
public:
	int CalculateHitZone(const FVector& Location, const FVector& PlayerLocation);
	void ResetSpatialGrid();
	void SetupSpatialGrid();
	void SetCombatGridPositions();
	void SetFlowFieldGridPositions();

	TArray<TArray<FSwarmClosestData>>* GetSpatialGrid();
	int GetHitZoneDepth();
	TArray<TArray<FSwarmClosestData>> spatialGrid;

	TArray<FVector2D> GetEnemyGridPositions(const FVector& SnappedPlayerPos, TArray<FVector>* positions, int alive);

private:

	TArray<int> hitZonesX;
	TArray<int> hitZonesY;
	int32 flowFieldGridWidth = 100;
	int32 flowFieldGridHeight = 100;
	int hitZoneDepth = 100;
	int zoneWidth = 100;
	int zoneHeight = 100;

	FVector FlowFieldAnchorLocation = FVector(0, 0, 0);

	//////////////

private:
	void PostBeginPlaySetup();

	TArray<FTransform> _allSwarmTransforms;
	TArray<ASwarmManager*> _swarm;// = nullptr;
	ATwinStickCharacter* _player = nullptr;
	int enemyCount = 0;
	FFlowFieldGrid _flowFieldGrid;
};
