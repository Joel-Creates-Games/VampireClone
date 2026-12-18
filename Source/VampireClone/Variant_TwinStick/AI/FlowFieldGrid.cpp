// Fill out your copyright notice in the Description page of Project Settings.


#include "Variant_TwinStick/AI/FlowFieldGrid.h"

void FFlowFieldGrid::InitializeGrid(int32 Width, int32 Height)
{
	Grid.Reserve(Height);
	for (int32 i = 0; i < Height; i++)
	{
		Grid.Push(TArray<FFlowFieldCell>());
		Grid[i].Reserve(Width);
		for (int32 o = 0; o < Width; o++)
		{
			Grid[i].Push(FFlowFieldCell());
			Grid[i][o].Position = FVector2D(o, i);
			Grid[i][o].height = INT32_MAX;
		}
	}
	queue.Reserve(GridHeight* GridWidth);
}

FVector FFlowFieldGrid::GetPlayerGridPosition(const FVector& Location)
{
	return FVector(
		FMath::FloorToFloat(Location.X / CellSize) * CellSize,
		FMath::FloorToFloat(Location.Y / CellSize) * CellSize,
		0.0f
	);
}

void FFlowFieldGrid::ResetGrid(int32 Width, int32 Height)
{
	for (int32 i = 0; i < Grid.Num(); i++)
	{
		Grid[i].Reset();
		for (int32 o = 0; o < Width; o++)
		{
			Grid[i].Push(FFlowFieldCell());
			Grid[i][o].Position = FVector2D(o, i);
			Grid[i][o].height = INT32_MAX;
		}
	}
	CalculateFieldMap();
	CalculateFieldDirection();
}

void FFlowFieldGrid::CalculateFieldMap()
{
	int playerY = GridHeight / 2;
	int playerX = GridWidth / 2;
	int head = 0;
	queue.Reset();
	queue.Push(Grid[playerY][playerX]);
	Grid[playerY][playerX].height = 0;
	while (head < queue.Num()) 
	{
		FVector2D currentPos = queue[head].Position;
		CheckCell(currentPos, -1, 0);
		CheckCell(currentPos, 1, 0);
		CheckCell(currentPos, 0, 1);
		CheckCell(currentPos, 0, -1);
		CheckCell(currentPos, 1, 1);
		CheckCell(currentPos, -1, 1);
		CheckCell(currentPos, 1, -1);
		CheckCell(currentPos, -1, -1);
		head++;
	}
}

void FFlowFieldGrid::CalculateFieldDirection()
{
	for (int32 i = 0; i < GridHeight; i++)
	{
		for (int32 o = 0; o < GridWidth; o++)
		{
			int32 leftHeight = Grid[i][o].height;
			int32 rightHeight = Grid[i][o].height;
			int32 upHeight = Grid[i][o].height;
			int32 downHeight = Grid[i][o].height;
			if (0 > o - 1)
			{

			}
			if (o + 1 >= GridWidth) 
			{

			}
			if (0 > i - 1) 
			{

			}
			if (i + 1 >= GridHeight)
			{

			}

		}
	}
}

void FFlowFieldGrid::CheckCell(FVector2D currentPos, int xChange, int yChange)
{
	if (0 > currentPos.X + xChange || currentPos.X + xChange >= GridWidth || 0 > currentPos.Y + yChange || currentPos.Y + yChange >= GridHeight) { return; }
	FVector2D newPos = FVector2D(currentPos.X + xChange, currentPos.Y + yChange);
	if (Grid[newPos.Y][newPos.X].bIsObstacle) { return; }
	int32 heightChange = (xChange == 0 || yChange == 0) ? 10 : 14;
	if (Grid[currentPos.Y][currentPos.X].height + heightChange >= Grid[newPos.Y][newPos.X].height) { return; }
	Grid[newPos.Y][newPos.X].height = Grid[currentPos.Y][currentPos.X].height + heightChange;
	queue.Push(Grid[newPos.Y][newPos.X]);
}
