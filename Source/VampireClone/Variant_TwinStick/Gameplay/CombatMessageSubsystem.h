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
	void SetSwarmManager(class ASwarmManager* swarm);
	void SetTwinStickCharacter(class ATwinStickCharacter* player);
	FSwarmClosestData GetClosestSwarm(FVector location);
	void SwarmTakeDamage(FSwarmDamageData damageData);
	void SwarmTakeAOEDamage(const FVector& center, float radiusX, float radiusY, float damage);
	//void SwarmSpawnEnemies(int count);
	FVector* GetPlayerPosition();


	virtual void Tick(float DeltaTime) override;

protected:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

private:
	void PostBeginPlaySetup();

	TArray<FTransform> _allSwarmTransforms;
	TArray<ASwarmManager*> _swarm;// = nullptr;
	ATwinStickCharacter* _player = nullptr;
	int enemyCount = 0;
};
