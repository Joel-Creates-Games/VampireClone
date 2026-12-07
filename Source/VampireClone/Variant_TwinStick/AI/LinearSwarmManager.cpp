// Fill out your copyright notice in the Description page of Project Settings.


#include "Variant_TwinStick/AI/LinearSwarmManager.h"
#include "LinearSwarmManager.h"
#include "CombatMessageSubsystem.h"
#include "DrawDebugHelpers.h"

void ALinearSwarmManager::ControlEnemy(float DeltaTime)
{
	FVector* playerPos = CombatRadio->GetPlayerPosition();

	ParallelFor(_aliveEnemiesCount, [&](int32 i)
	{
		FVector EnemyDirection = *playerPos - _EnemyPosition[i];
		EnemyDirection.Normalize();
		_EnemyDirection[i] = EnemyDirection;
		_EnemyVelocity[i] = EnemyDirection * _speed[i];
		CheckEnemyOverlap(i);
		_EnemyPosition[i] += (_EnemyVelocity[i] + _EnemyPushOffset[i]) * DeltaTime;
		_EnemyPushOffset[i] = FVector::ZeroVector;
	});
}
