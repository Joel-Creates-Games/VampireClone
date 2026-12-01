// Fill out your copyright notice in the Description page of Project Settings.


#include "Variant_TwinStick/Gameplay/CombatMessageSubsystem.h"
#include "SwarmManager.h"
#include "TwinStickCharacter.h"
#include "SwarmRenderer.h"

void UCombatMessageSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Reserve space for 10 pointers so the array doesn't reallocate in memory during gameplay
	_swarm.Reserve(10);

	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &UCombatMessageSubsystem::PostBeginPlaySetup);
	//need to change the swarms to for loops to check each swarm as there are now multiple swarms
}

void UCombatMessageSubsystem::PostBeginPlaySetup()
{
	_allSwarmTransforms.Reserve(enemyCount);
	_swarmRenderer = GetWorld()->SpawnActor<ASwarmRenderer>();
}

void UCombatMessageSubsystem::Tick(float DeltaTime)
{
	_allSwarmTransforms.Reset();
	for (size_t i = 0; i < _swarm.Num(); i++)
	{
		_allSwarmTransforms.Append(_swarm[i]->GetTransformData(), _swarm[i]->GetAliveCount());
	}
	_swarmRenderer->RenderSwarmTransforms(_allSwarmTransforms);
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

void UCombatMessageSubsystem::SetSwarmManager(ASwarmManager* swarm)
{
	_swarm.Add(swarm);// = swarm;
	enemyCount += swarm->GetEnemyCount();
}

void UCombatMessageSubsystem::SetTwinStickCharacter(ATwinStickCharacter* player)
{
	_player = player;
}

FSwarmClosestData UCombatMessageSubsystem::GetClosestSwarm(FVector location)
{
	FSwarmClosestData closestData;

	if (_swarm.Num() <= 0) { return closestData; }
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