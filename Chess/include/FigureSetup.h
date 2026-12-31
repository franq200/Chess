#pragma once
#include "Helper.h"
#include "FigureType.h"
#include "interface/IBoard.h"

struct FigureSetup
{
	FigureType type;
	PlayerColor color;
	Pos pos;
};
