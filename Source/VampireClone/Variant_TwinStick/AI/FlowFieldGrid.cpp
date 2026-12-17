// Fill out your copyright notice in the Description page of Project Settings.


#include "Variant_TwinStick/AI/FlowFieldGrid.h"

void FFlowFieldGrid::InitializeGrid(int32 Width, int32 Height)
{
	Grid.Reserve(Height);
	for (int i = 0; i < Height; i++)
	{
		Grid.Push(TArray<FFlowFieldCell>());
		Grid[i].Reserve(Width);
		for (size_t o = 0; o < Width; o++)
		{
			Grid[i].Push(FFlowFieldCell());
			Grid[i][o].Position = FVector2D(o, i);
		}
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

void FFlowFieldGrid::ResetGrid()
{
	for (size_t i = 0; i < Grid.Num(); i++)
	{
		Grid[i].Reset();
	}
	CalculateFieldMap();
}

void FFlowFieldGrid::CalculateFieldMap()
{
	int playerY = GridHeight / 2;
	int playerX = GridWidth / 2;
	int head = 0;
	TArray<FFlowFieldCell> queue;
	queue.Reserve(GridHeight * GridWidth);
	queue.Push(Grid[playerY][playerX]);
	while (head < queue.Num()) 
	{
		FVector2D currentPos = queue[head].Position;
		if (0 > currentPos.X || currentPos.X >= GridWidth || 0 > currentPos.Y || currentPos.Y >= GridHeight) 
		{

		}
	}
}
