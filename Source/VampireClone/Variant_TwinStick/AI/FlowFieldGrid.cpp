// Fill out your copyright notice in the Description page of Project Settings.


#include "Variant_TwinStick/AI/FlowFieldGrid.h"

void FFlowFieldGrid::InitializeGrid(int32 Width, int32 Height)
{
	int size = Width * Height;
	Grid.Reserve(size);
	for (int i = 0; i < size; i++)
	{
		Grid.Push(TArray<FFlowFieldCell>());
		Grid[i].Reserve(16);
	}
}



FVector FFlowFieldGrid::GetPlayerGridPosition(const FVector& Location)
{
	return FVector(
		FMath::FloorToFloat(Location.X / CellSize) * CellSize,
		FMath::FloorToFloat(Location.Y / CellSize) * CellSize,
		0.0f
	);
}
