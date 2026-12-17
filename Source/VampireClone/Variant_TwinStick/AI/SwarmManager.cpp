// Fill out your copyright notice in the Description page of Project Settings.


#include "SwarmManager.h"
#include "ProgressionMessageSubsystem.h"

// Sets default values
ASwarmManager::ASwarmManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void ASwarmManager::BeginPlay()
{
	Super::BeginPlay();
	Setup();

	//if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Blue, TEXT("Setup Finished!"));
}
void ASwarmManager::Setup()
{
	UWorld* world = GetWorld();
	if (!ensure(world)) return;
	ProgressRadio = GetWorld()->GetSubsystem<UProgressionMessageSubsystem>();

	CombatRadio = GetWorld()->GetSubsystem<UCombatMessageSubsystem>();
	if (CombatRadio) {
		CombatSwarmPosition = CombatRadio->SetSwarmManager(this);
		CombatRadio->OnEnemySpawnType.AddDynamic(this, &ASwarmManager::SpawnEnemyListener);
	}

	FTransform HiddenTransform;
	HiddenTransform.SetLocation(FVector(0, 0, -999999.0f));
	_InstanceTransforms.Init(HiddenTransform, _enemyCount);

	_cleanupFlags.Init(0, _enemyCount);

	_EnemyDirection.Init(FVector(0, 0, 0), _enemyCount);
	_EnemyPosition.Init(FVector(0, 0, 0), _enemyCount);
	_EnemyVelocity.Init(FVector(0, 0, 0), _enemyCount);
	_EnemyPushOffset.Init(FVector(0, 0, 0), _enemyCount);
	_EnemyChecked.Init(false, _enemyCount);
	_EnemyScale.Init(FVector(_scale, _scale, _scale), _enemyCount);
	_speed.Init(BaseSpeed, _enemyCount);
	_damage.Init(BaseDamage, _enemyCount);
	_health.Init(BaseHealth, _enemyCount);
	_EnemyFlowFieldGridPos.Init(FVector2D(0, 0), _enemyCount);
}

void ASwarmManager::ControlEnemy(float DeltaTime)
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
	}
}

void ASwarmManager::DrawEnemyMesh()
{
	//int index = 0;
	//int size = _aliveEnemies.Num();
	for (int i = 0; i < _aliveEnemiesCount; i++)
	{
		//index = _aliveEnemies[i];
		_InstanceTransforms[i].SetLocation(_EnemyPosition[i]);
	}
}

int ASwarmManager::GetNextDeadEnemy() 
{
	if (_aliveEnemiesCount == _enemyCount) {
		//GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Purple, FString::Printf(TEXT("None Left: %d"), HISMComponent->GetInstanceCount()));
		return -1; }
	//GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Purple, FString::Printf(TEXT("Some Left: %d"), HISMComponent->GetInstanceCount()));
	_aliveEnemiesCount++;
	return _aliveEnemiesCount - 1;
}

void ASwarmManager::KillEnemy(const int Index)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Swarm_KillEnemy);
	//_deadEnemies.Push(Enemy);
	ProgressRadio->ExpDropsSpawnExp(&_EnemyPosition[Index]);
	SwapSOA(Index, _aliveEnemiesCount-1);
	_InstanceTransforms[_aliveEnemiesCount-1].SetLocation(FVector(0, 0, -999999.0f));
	_aliveEnemiesCount--;
	//_aliveEnemies.RemoveAtSwap(Index);
	//////swap SOA data for the dead enemy with the last alive enemy
}

void ASwarmManager::TakeDamage(const int Index, const float Damage)
{
	_health[Index] = FMath::Max(0.0f, _health[Index] - Damage);
}

void ASwarmManager::TakeAOEDamage(const FVector& center, float radiusX, float radiusY, float damage)
{
	//int index = 0;
	//int size = _aliveEnemies.Num();
	for (int i = 0; i < _aliveEnemiesCount; i++)
	{
		//index = _aliveEnemies[i];
		FVector relativeToPlayer = FVector(_EnemyPosition[i].X - center.X, _EnemyPosition[i].Y - center.Y, 0);
		float bounds = _scale * 50;
		float ellipse = (FMath::Square(relativeToPlayer.X) / (radiusX + FMath::Square(bounds))) +
						(FMath::Square(relativeToPlayer.Y) / (radiusY + FMath::Square(bounds)));
		TakeDamage(i, (damage) * (ellipse < 1.0f));
	}
}

// Called every frame
void ASwarmManager::Tick(float DeltaTime)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Swarm_Tick);
	double startTime = FPlatformTime::Seconds();
	Super::Tick(DeltaTime);
	ControlEnemy(DeltaTime);
	//UpdateGrid();
	CleanupTickFrame();
	DrawEnemyMesh();
	_EnemyChecked.Init(false, _EnemyChecked.Num());
	double endTime = FPlatformTime::Seconds();
	if (endTime - startTime > 0.16) {
		UE_LOG(LogTemp, Error, TEXT("SPIKE CAUGHT: swarm Loop took %f ms"), (endTime - startTime) * 1000.0);
	}
}

void ASwarmManager::SpawnEnemy(const FVector& SpawnLocation)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Swarm_SpawnEnemy);
	int nextDeadEnemy = GetNextDeadEnemy();
	if (nextDeadEnemy == -1) { return; }
	_health[nextDeadEnemy] = BaseHealth;
	_EnemyPosition[nextDeadEnemy] = SpawnLocation;
}

void ASwarmManager::SpawnEnemies(const int Count)
{
	for (int i = 0; i < Count; i++)
	{
		SpawnEnemy(SetSpawnLocation());
	}
}

int ASwarmManager::GetAliveCount()
{
	return _aliveEnemiesCount;
}

const FTransform* ASwarmManager::GetTransformData() const
{
	return _InstanceTransforms.GetData();
}

void ASwarmManager::SpawnEnemyListener(FGameplayTag spawnTag)
{
	if (spawnTag != enemyTag) { return; }
	SpawnEnemy(SetSpawnLocation());
}

void ASwarmManager::SetGridPositions()
{
	FSwarmClosestData posData = {};
	posData.swarmCombatPos = CombatSwarmPosition;
	FVector* playerPos = CombatRadio->GetPlayerPosition();
	for (int i = 0; i < _aliveEnemiesCount; i++)
	{
		int BucketIndex = CombatRadio->CalculateHitZone(_EnemyPosition[i], *playerPos);
		if (BucketIndex < 0 || BucketIndex >= 10000) { continue; }
		posData.swarmEnemyPos = i;
		posData.enemyPos = _EnemyPosition[i];
		posData.enemyScale = _EnemyScale[i];
		CombatRadio->spatialGrid[BucketIndex].Push(posData);
	}
}

void ASwarmManager::SetFlowGridPositions(const TArray<FVector2D>& gridPositions)
{
	for (size_t i = 0; i < _aliveEnemiesCount; i++)
	{
		_EnemyFlowFieldGridPos[i] = gridPositions[i];
	}
}

FSwarmClosestData ASwarmManager::GetClosestEnemyIndex(const FVector& Location, FSwarmPosData enemyData)
{
	FSwarmClosestData closestData;
	float minDistance = FLT_MAX;
	for (int i = 0; i < _aliveEnemiesCount; i++)
	{
		if (enemyData.swarmCombatPos == CombatSwarmPosition && enemyData.swarmEnemyPos == i) { continue; }
		float distance = FVector::DistSquared(_EnemyPosition[i], Location);
		if (distance < minDistance)
		{
			minDistance = distance;
			closestData.enemyPos = _EnemyPosition[i];
			closestData.enemyScale = _EnemyScale[i];
			closestData.swarmEnemyPos = i;
			closestData.swarmCombatPos = CombatSwarmPosition;
			closestData.swarmDistance = distance;
		}
	}
	return closestData;
}

void ASwarmManager::CleanupTickFrame()
{
	FVector* playerPos = CombatRadio->GetPlayerPosition();

	const float AttackRangeSqrt = 10000.0f;
	for (int i = 0; i < _aliveEnemiesCount; i++)
	{
		bool _healthZero = _health[i] <= 0;
		bool _inAttackRange = FVector::DistSquared(_EnemyPosition[i], *playerPos) < AttackRangeSqrt;
		bool isAttacking = !_healthZero && _inAttackRange;

		_cleanupFlags[i] = _healthZero + (isAttacking * 2);
	}
	for (int i = _aliveEnemiesCount - 1; i >= 0; i--)
	{
		if (_cleanupFlags[i] == 1)
		{
			KillEnemy(i);
		}
		else if (_cleanupFlags[i] == 2)
		{
			CombatRadio->OnPlayerHit.Broadcast(_damage[i]);
			KillEnemy(i);
		}
	}
}

void ASwarmManager::SwapSOA(int indexA, int indexB)
{
	_InstanceTransforms[indexA] = _InstanceTransforms[indexB];
	_EnemyDirection[indexA] = _EnemyDirection[indexB];
	_EnemyPosition[indexA] = _EnemyPosition[indexB];
	_EnemyVelocity[indexA] = _EnemyVelocity[indexB];
	_EnemyScale[indexA] = _EnemyScale[indexB];
	_speed[indexA] = _speed[indexB];
	_damage[indexA] = _damage[indexB];
	_health[indexA] = _health[indexB];
}

FVector ASwarmManager::SetSpawnLocation()
{
	FVector* playerPos = CombatRadio->GetPlayerPosition();
	float angle = FMath::RandRange(0.0f, 2.0f * PI);
	float radius = 3000.0f;
	float xOffset = FMath::Cos(angle) * radius;
	float yOffset = FMath::Sin(angle) * radius;
	FVector SpawnLocation = *playerPos + FVector(xOffset, yOffset, 0.0f);
	return SpawnLocation;
}

void ASwarmManager::CheckEnemyOverlap(int pos)
{
	FSwarmClosestData posData = CombatRadio->GetClosestSwarm(_EnemyPosition[pos], 
	{ 
		_EnemyPosition[pos],
		_EnemyScale[pos],
		-1.0f, CombatSwarmPosition, pos
	});

	if (posData.swarmCombatPos == -1) { return; }
	FVector enemyPos = posData.enemyPos;
	FVector enemyScale = posData.enemyScale;
	float totalRadius = FMath::Square((enemyScale.X * 50) + (_EnemyScale[pos].X * 50));
	float distance = FVector::DistSquared(_EnemyPosition[pos], enemyPos);
	if (distance < totalRadius)
	{
		FVector pushDirection = _EnemyPosition[pos] - enemyPos;
		pushDirection.Normalize();
		_EnemyPushOffset[pos] = pushDirection * 300.0f;
	}
}

TArray<FVector>* ASwarmManager::GetEnemyPositions()
{
	return &_EnemyPosition;
}

int ASwarmManager::GetEnemyCount()
{
	return _enemyCount;
}

FVector* ASwarmManager::GetEnemyPosition(const int EnemyIndex)
{
	return &_EnemyPosition[EnemyIndex];
}

FVector* ASwarmManager::GetEnemyScale(int EnemyIndex)
{
	return &_EnemyScale[EnemyIndex];
}

bool ASwarmManager::GetEnemyChecked(int EnemyIndex)
{
	return _EnemyChecked[EnemyIndex];
}
