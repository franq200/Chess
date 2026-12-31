#pragma once
#include <memory>
#include "Figure.h"

class King : public Figure
{
public:
	King() = default;
	King(PlayerColor color, const TexturesMap& textures, Pos pos);
	__declspec(dllexport) std::shared_ptr<IFigure> Clone() override;
	__declspec(dllexport) FigureType GetType() const override;
	__declspec(dllexport) bool IsKing() const override;
protected:
	bool IsMoveAllowedForThisFigure(Pos destinationCell, const FiguresVector& currentPlayerFigures, const FiguresVector& opponentPlayerFigures) const override;
};

