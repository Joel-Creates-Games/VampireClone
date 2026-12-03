// Fill out your copyright notice in the Description page of Project Settings.


#include "Variant_TwinStick/Gameplay/CombatMessageSubsystem.h"
#include "SwarmManager.h"
#include "TwinStickCharacter.h"
#include "SwarmRenderer.h"

void UCombatMessageSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UWorld* inWorld = GetWorld();
	if (inWorld == nullptr) { return; }
	if (inWorld->IsGameWorld()) 
	{
		_swarm.Reserve(10);
		inWorld->GetTimerManager().SetTimerForNextTick(this, &UCombatMessageSubsystem::PostBeginPlaySetup);
		PreActorTickHandle = FWorldDelegates::OnWorldPreActorTick.AddUObject(this, &UCombatMessageSubsystem::PreActorTick);
	}
}

void UCombatMessageSubsystem::Deinitialize()
{
	Super::Deinitialize();
	if (PreActorTickHandle.IsValid()) {
		FWorldDelegates::OnWorldPreActorTick.Remove(PreActorTickHandle);
		PreActorTickHandle.Reset();
	}
}

void UCombatMessageSubsystem::PreActorTick(UWorld* World, ELevelTick TickType, float DeltaSeconds)
{
	if (World == nullptr) { return; }
	if (World->IsGameWorld() && TickType != LEVELTICK_ViewportsOnly)
	{
		SetGridPositions();
	}
}

void UCombatMessageSubsystem::PostBeginPlaySetup()
{
	_allSwarmTransforms.Reserve(enemyCount);
	_swarmRenderer = GetWorld()->SpawnActor<ASwarmRenderer>();
	SetupSpatialGrid();
}

void UCombatMessageSubsystem::Tick(float DeltaTime)
{
	_allSwarmTransforms.Reset();
	for (size_t i = 0; i < _swarm.Num(); i++)
	{
		_allSwarmTransforms.Append(_swarm[i]->GetTransformData(), _swarm[i]->GetAliveCount());
	}
	_swarmRenderer->RenderSwarmTransforms(_allSwarmTransforms);
	ResetSpatialGrid();
}


//FVector* UCombatMessageSubsystem::GetSwarmEnemyPosition(int pos)
//{
//	if (_swarm.Num() <= 0) { return nullptr; }
//	size_t length = _swarm.Num();
//
//	for (size_t i = 0; i < length; i++)
//	{
//
//	}
//	return _swarm->GetEnemyPosition(pos);
//}

//FVector* UCombatMessageSubsystem::GetSwarmEnemyScale(int pos)
//{
//	if (_swarm == nullptr) { return nullptr; }
//	return _swarm->GetEnemyScale(pos);
//}

int UCombatMessageSubsystem::SetSwarmManager(ASwarmManager* swarm)
{
	_swarm.Add(swarm);// = swarm;
	enemyCount += swarm->GetEnemyCount();
	return _swarm.Num() - 1;
}

void UCombatMessageSubsystem::SetTwinStickCharacter(ATwinStickCharacter* player)
{
	_player = player;
}

FSwarmClosestData UCombatMessageSubsystem::GetClosestSwarm(FVector location)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Swarm_GetClosestEnemyIndex);
	FSwarmClosestData closestData = CheckClosestGrid(location);
	if (closestData.swarmEnemyPos != -1) { return closestData; }
	float closest = FLT_MAX;
	for (size_t i = 0; i < _swarm.Num(); i++)
	{
		FSwarmClosestData checkThisData = _swarm[i]->GetClosestEnemyIndex(location);
		if (checkThisData.swarmDistance == -1) { continue; }
		if (checkThisData.swarmDistance < closest) {
			closestData = checkThisData;
			closestData.swarmCombatPos = i;
			closest = checkThisData.swarmDistance;
		}
	}
	return closestData;
}

void UCombatMessageSubsystem::SwarmTakeDamage(FSwarmDamageData damageData)
{
	if (damageData.swarmCombatPos == -1) { return; }
	if (damageData.swarmCombatPos >= _swarm.Num()) { return; }
	_swarm[damageData.swarmCombatPos]->TakeDamage(damageData.swarmEnemyPos, damageData.damage);
}

void UCombatMessageSubsystem::SwarmTakeAOEDamage(const FVector& center, float radiusX, float radiusY, float damage)
{
	if (_swarm.Num() <= 0) { return; }
	for (size_t i = 0; i < _swarm.Num(); i++)
	{
		_swarm[i]->TakeAOEDamage(center, radiusX, radiusY, damage);
	}
}

//void UCombatMessageSubsystem::SwarmSpawnEnemies(int count)
//{
//	if (_swarm == nullptr) { return; }
//	_swarm->SpawnEnemies(count);
//}

FVector* UCombatMessageSubsystem::GetPlayerPosition()
{
	if (_player == nullptr) { return nullptr; }
	return _player->GetPosition();
}

TStatId UCombatMessageSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCombatMessageSubsystem, STATGROUP_Tickables);
}

///spatial hashing for swarm collision detection

int UCombatMessageSubsystem::CalculateHitZone(const FVector& Location)
{
	int gridX = Location.X / zoneWidth;
	int gridY = Location.Y / zoneHeight;

	int WrappedX = FMath::Abs(gridX) % zoneWidth;
	int WrappedY = FMath::Abs(gridY) % zoneHeight;

	int BucketIndex = WrappedX + (WrappedY * hitZoneDepth);
	return BucketIndex;
}

void UCombatMessageSubsystem::ResetSpatialGrid()
{
	int size = spatialGrid.Num();
	if (size <= 0) { return; }
	for (int i = 0; i < size; i++)
	{
		spatialGrid[i].Reset();
	}
}

//void UCombatMessageSubsystem::UpdateGrid()
//{
//	TRACE_CPUPROFILER_EVENT_SCOPE(Swarm_UpdateGrid);
//	for (int i = 0; i < spatialGrid.Num(); i++)
//	{
//		spatialGrid[i].Reset();
//	}
//	//int index = 0;
//	//int size = _aliveEnemies.Num();
//	for (int i = 0; i < _aliveEnemiesCount; i++)
//	{
//		//index = _aliveEnemies[i];
//		int BucketIndex = CalculateHitZone(_EnemyPosition[i]);
//		spatialGrid[BucketIndex].Push(i);
//	}
//}

void UCombatMessageSubsystem::SetupSpatialGrid()
{
	spatialGrid.Reserve(hitZoneDepth * hitZoneDepth);
	for (int i = 0; i < hitZoneDepth * hitZoneDepth; i++)
	{
		spatialGrid.Push(TArray<FSwarmPosData>());
		spatialGrid[i].Reserve(100);
	}
}

void UCombatMessageSubsystem::SetGridPositions()
{
	for (size_t i = 0; i < _swarm.Num(); i++)
	{
		_swarm[i]->SetGridPositions();
	}
}

TArray<TArray<FSwarmPosData>>* UCombatMessageSubsystem::GetSpatialGrid()
{
	return &spatialGrid;
}
int UCombatMessageSubsystem::GetHitZoneDepth()
{
	return hitZoneDepth;
}
/////////

FSwarmClosestData UCombatMessageSubsystem::CheckClosestGrid(const FVector& Location)
{
	FSwarmClosestData closestData;
	if (spatialGrid.Num() == 0) { return closestData; }
	int index = CalculateHitZone(Location);
	if (spatialGrid[index].Num() == 0) { return closestData; }
	int closestEnemyIndex = -1;
	float minDistance = FLT_MAX;
	for (int i = -1; i <= 1; i++)
	{
		for (int j = -1; j <= 1; j++)
		{
			int pos = (index + i) + (j * hitZoneDepth);
			if (pos < 0 || pos >= spatialGrid.Num()) { continue; }
			for (int k = 0; k < spatialGrid[pos].Num(); k++)
			{
				if (spatialGrid[pos].Num() == 0) { continue; }
				int enemyIndex = spatialGrid[pos][k].swarmEnemyPos;
				int swarmIndex = spatialGrid[pos][k].swarmCombatPos;
				FVector* enemyPos = _swarm[swarmIndex]->GetEnemyPosition(enemyIndex);
				float distance = FVector::DistSquared(*enemyPos, Location);
				if (distance < minDistance)
				{
					closestData.enemyPos = *enemyPos;
					closestData.enemyScale = *_swarm[swarmIndex]->GetEnemyScale(enemyIndex);
					closestData.swarmEnemyPos = enemyIndex;
					closestData.swarmDistance = distance;
					minDistance = distance;
					closestEnemyIndex = enemyIndex;
				}
			}
		}
	}
	return closestData;
}