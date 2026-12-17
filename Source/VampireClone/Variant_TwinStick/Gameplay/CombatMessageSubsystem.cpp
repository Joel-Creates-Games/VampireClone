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
	_flowFieldGrid = FFlowFieldGrid();
	_flowFieldGrid.InitializeGrid(flowFieldGridWidth, flowFieldGridHeight);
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
		SetCombatGridPositions();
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


//void UCombatMessageSubsystem::CalculateEnemyOverlap()
//{
//	for (size_t i = 0; i < spatialGrid.Num(); i++)
//	{
//		for (size_t o = 0; o < spatialGrid[i].Num(); o++)
//		{
//			FSwarmPosData posData = spatialGrid[i][o];
//			if (posData.swarmCombatPos == -1) { continue; }
//			if (posData.swarmEnemyPos == -1) { continue; }
//			_swarm[posData.swarmCombatPos]->CheckEnemyOverlap(posData, spatialGrid[i]);
//		}
//	}
//}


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

FVector* UCombatMessageSubsystem::GetSwarmEnemyPosition(FSwarmPosData pos)
{
	return _swarm[pos.swarmCombatPos]->GetEnemyPosition(pos.swarmEnemyPos);
}

FVector* UCombatMessageSubsystem::GetSwarmEnemyScale(FSwarmPosData pos)
{
	return _swarm[pos.swarmCombatPos]->GetEnemyScale(pos.swarmEnemyPos);;
}

bool UCombatMessageSubsystem::GetSwarmEnemyChecked(FSwarmPosData pos)
{
	return _swarm[pos.swarmCombatPos]->GetEnemyChecked(pos.swarmEnemyPos);
}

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

FSwarmClosestData UCombatMessageSubsystem::GetClosestSwarm(FVector location, const FSwarmClosestData& enemyData)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Swarm_GetClosestEnemyIndex);
	FSwarmClosestData closestData = CheckClosestGrid(location, enemyData);
	if (closestData.swarmEnemyPos != -1 || enemyData.swarmCombatPos != -1) { return closestData; }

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

int UCombatMessageSubsystem::CalculateHitZone(const FVector& Location, const FVector& PlayerLocation)
{
	const FVector RelativePos = Location - PlayerLocation;

	// Shift by half a cell so the player is strictly in the center of the middle zone
	const float ShiftedX = RelativePos.X + (zoneWidth * 0.5f);
	const float ShiftedY = RelativePos.Y + (zoneHeight * 0.5f);

	const int32 gridX = FMath::FloorToInt(ShiftedX / zoneWidth) + (hitZoneDepth / 2);
	const int32 gridY = FMath::FloorToInt(ShiftedY / zoneHeight) + (hitZoneDepth / 2);

	const int32 CellX = FMath::Clamp(gridX, 0, hitZoneDepth - 1);
	const int32 CellY = FMath::Clamp(gridY, 0, hitZoneDepth - 1);

	return CellX + (CellY * hitZoneDepth);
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

void UCombatMessageSubsystem::SetupSpatialGrid()
{
	spatialGrid.Reserve(hitZoneDepth * hitZoneDepth);
	for (int i = 0; i < hitZoneDepth * hitZoneDepth; i++)
	{
		spatialGrid.Push(TArray<FSwarmClosestData>());
		spatialGrid[i].Reserve(16);
	}
}

void UCombatMessageSubsystem::SetCombatGridPositions()
{
	for (size_t i = 0; i < _swarm.Num(); i++)
	{
		_swarm[i]->SetGridPositions();
	}
}

TArray<FVector2D> UCombatMessageSubsystem::GetEnemyGridPositions(const FVector& SnappedPlayerPos, TArray<FVector>* positions, int alive)
{
	TArray<FVector2D> gridPositions;
	gridPositions.Reserve(alive);
	for (size_t i = 0; i < alive; i++)
	{

		const FVector RelativePos = (*positions)[i] - SnappedPlayerPos;

		// Shift by half a cell so the player is strictly in the center of the middle zone
		const float ShiftedX = RelativePos.X + (_flowFieldGrid.GridWidth * 0.5f);
		const float ShiftedY = RelativePos.Y + (_flowFieldGrid.GridHeight * 0.5f);

		const int32 gridX = FMath::FloorToInt(ShiftedX / _flowFieldGrid.CellSize) + (_flowFieldGrid.GridWidth / 2);
		const int32 gridY = FMath::FloorToInt(ShiftedY / _flowFieldGrid.CellSize) + (_flowFieldGrid.GridHeight / 2);

		if (gridX < 0 || gridX >= _flowFieldGrid.GridWidth || gridY < 0 || gridY >= _flowFieldGrid.GridHeight)
		{
			return;
		}
		gridPositions.Add(FVector2D(gridX, gridY));
	}
	return gridPositions;
}

void UCombatMessageSubsystem::SetFlowFieldGridPositions()
{
	FVector PlayerLocation = *GetPlayerPosition();
	FVector SnappedPlayerPos = _flowFieldGrid.GetPlayerGridPosition(PlayerLocation);
	if (SnappedPlayerPos != FlowFieldAnchorLocation)
	{
		FlowFieldAnchorLocation = SnappedPlayerPos;
		_flowFieldGrid.ResetGrid();
	}
	for (size_t i = 0; i < _swarm.Num(); i++)
	{
		int alive = _swarm[i]->GetAliveCount();
		_swarm[i]->SetFlowGridPositions(GetEnemyGridPositions(PlayerLocation, _swarm[i]->GetEnemyPositions(), alive));
	}
}

TArray<TArray<FSwarmClosestData>>* UCombatMessageSubsystem::GetSpatialGrid()
{
	return &spatialGrid;
}
int UCombatMessageSubsystem::GetHitZoneDepth()
{
	return hitZoneDepth;
}
/////////

FSwarmClosestData UCombatMessageSubsystem::CheckClosestGrid(const FVector& Location, const FSwarmClosestData& enemyData)
{
	FSwarmClosestData closestData;
	if (spatialGrid.Num() == 0) { return closestData; }

	int index = CalculateHitZone(Location, *GetPlayerPosition());
	int centerX = index % hitZoneDepth;
	int centerY = index / hitZoneDepth;
	float minDistance = FLT_MAX;

	for (int i = -1; i <= 1; i++)
	{
		for (int j = -1; j <= 1; j++)
		{
			int checkX = centerX + i;
			int checkY = centerY + j;
			if (checkX < 0 || checkX >= hitZoneDepth || checkY < 0 || checkY >= hitZoneDepth) { continue; }

			int pos = checkX + (checkY * hitZoneDepth);
			for (int k = 0; k < spatialGrid[pos].Num(); k++)
			{
				if (spatialGrid[pos].Num() == 0) { continue; }
				if (spatialGrid[pos][k] == enemyData) { continue; }

				int enemyIndex = spatialGrid[pos][k].swarmEnemyPos;
				int swarmIndex = spatialGrid[pos][k].swarmCombatPos;
				FVector enemyPos = spatialGrid[pos][k].enemyPos;//_swarm[swarmIndex]->GetEnemyPosition(enemyIndex);
				float distance = FVector::DistSquared(enemyPos, Location);
				if (distance < minDistance)
				{
					closestData.enemyPos = enemyPos;
					closestData.enemyScale = spatialGrid[pos][k].enemyScale;//_swarm[swarmIndex]->GetEnemyScale(enemyIndex);
					closestData.swarmEnemyPos = enemyIndex;
					closestData.swarmCombatPos = swarmIndex;
					closestData.swarmDistance = distance;
					minDistance = distance;
				}
			}
		}
	}

	return closestData;
}