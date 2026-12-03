// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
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
	int swarmEnemyPos = -1;
	int swarmCombatPos = -1;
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

	int swarmCombatPos;
	int swarmEnemyPos;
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
	//FVector* GetSwarmEnemyPosition(int pos);
	//FVector* GetSwarmEnemyScale(int pos);
	int SetSwarmManager(class ASwarmManager* swarm);
	void SetTwinStickCharacter(class ATwinStickCharacter* player);
	FSwarmClosestData GetClosestSwarm(FVector location);
	void SwarmTakeDamage(FSwarmDamageData damageData);
	void SwarmTakeAOEDamage(const FVector& center, float radiusX, float radiusY, float damage);
	//void SwarmSpawnEnemies(int count);
	FVector* GetPlayerPosition();

private:
	FSwarmClosestData CheckClosestGrid(const FVector& Location);
	FSwarmClosestData GetClosestEnemyIndex(const FVector& Location);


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
	int CalculateHitZone(const FVector& Location);
	void ResetSpatialGrid();
	void SetupSpatialGrid();
	void SetGridPositions();

	TArray<TArray<FSwarmPosData>>* GetSpatialGrid();
	int GetHitZoneDepth();
	TArray<TArray<FSwarmPosData>> spatialGrid;

private:

	TArray<int> hitZonesX;
	TArray<int> hitZonesY;
	int hitZoneDepth = 100;
	int zoneWidth = 20;
	int zoneHeight = 20;

	//////////////

private:
	void PostBeginPlaySetup();

	TArray<FTransform> _allSwarmTransforms;
	TArray<ASwarmManager*> _swarm;// = nullptr;
	ATwinStickCharacter* _player = nullptr;
	int enemyCount = 0;
};
