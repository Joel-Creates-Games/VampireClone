// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "FlowFieldGrid.generated.h"

USTRUCT()
struct FFlowFieldCell
{
	GENERATED_BODY()

	FVector2D Position;
	FVector2D Direction;
	int32 height = INT32_MAX;
	bool bIsObstacle;
};

USTRUCT()
struct FFlowFieldGrid
{
	GENERATED_BODY()

	void InitializeGrid(int32 Width, int32 Height);
	FVector GetPlayerGridPosition(const FVector& Location);
	void ResetGrid(int32 Width, int32 Height);
	void CalculateFieldMap();
	void CalculateFieldDirection();
	void CheckCell(FVector2D currentPos, int xChange, int yChange);

	TArray<TArray<FFlowFieldCell>> Grid;
	TArray<FFlowFieldCell> queue;
	int32 GridWidth;
	int32 GridHeight;
	float CellSize;

};

////what you are going to do is this
////the flow field grid starts at the player in the middle of the grid so you'll need a function to place the middle onto the 
//player in that position
////using a breadth first search, but one that also include the diagonals you assign heights to the grid going outward
//10 for straight and 14 for diagonal, then if the height value was updated the cell is added to a queue
//we also need a check which is an array of bools to check whether that cell has already been placed on the queue
//it's okay to add the cell to the queue a second time if it isn't already in the queue
////we take the heights of the cells and we do left - right and up - down to get the direction of the flow field
//we then normalise the direction and store it in the cell
////the enemy will look at the cell to get it's direction rather than calculating the direction to the player
//this essentially allows pathfinding and is very very quick and works great for this kind of game