// Fill out your copyright notice in the Description page of Project Settings.


#include "Variant_TwinStick/AI/LinearSwarmManager.h"
#include "LinearSwarmManager.h"
#include "CombatMessageSubsystem.h"
#include "DrawDebugHelpers.h"

void ALinearSwarmManager::ControlEnemy(float DeltaTime)
{
	FVector* playerPos = CombatRadio->GetPlayerPosition();

	for (int i = 0; i < _aliveEnemiesCount; i++)
	{
		FVector EnemyDirection = *playerPos - _EnemyPosition[i];
		EnemyDirection.Normalize();
		_EnemyDirection[i] = EnemyDirection;
		_EnemyVelocity[i] = EnemyDirection * _speed[i];
		CheckEnemyOverlap(i);
		_EnemyPosition[i] += (_EnemyVelocity[i] + _EnemyPushOffset[i]) * DeltaTime;
		_EnemyPushOffset[i] = FVector::ZeroVector;
		if (UWorld* World = GetWorld())
		{
			// Enemy position (e.g., _EnemyPosition[i])
			DrawDebugSphere(World, _EnemyPosition[i], 30.0f, 12, FColor::Green, false, 0.0f, 0, 2.0f);

			// Target / player position you're chasing (uncomment and plug in your target vector)
			// DrawDebugSphere(World, TargetLocation, 30.0f, 12, FColor::Red, false, 0.0f, 0, 2.0f);
		}
	}
}
