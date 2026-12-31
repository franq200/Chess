#pragma once
#include <memory>
#include "Figure.h"
#include "../IMoveExecutor.h"

using Positions = std::vector<Pos>;

class Bishop : public Figure
{
public:
	Bishop() = default;
	Bishop(PlayerColor color, const TexturesMap& textures, Pos pos);
	__declspec(dllexport) std::shared_ptr<IFigure> Clone() override;
	__declspec(dllexport) FigureType GetType() const override;
protected:
	bool IsMoveAllowedForThisFigure(Pos destinationCell, const FiguresVector& currentPlayerFigures, const FiguresVector& opponentPlayerFigures) const override;
};