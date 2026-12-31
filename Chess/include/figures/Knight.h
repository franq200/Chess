#pragma once
#include <memory>
#include <vector>
#include "Helper.h"
#include "Figure.h"

class Knight : public Figure
{
public:
	Knight() = default;
	Knight(PlayerColor color, const TexturesMap& textures, Pos pos);
	__declspec(dllexport) std::shared_ptr<IFigure> Clone() override;
	__declspec(dllexport) FigureType GetType() const override;
protected:
	bool IsMoveAllowedForThisFigure(Pos destinationCell, const FiguresVector& currentPlayerFigures, const FiguresVector& opponentPlayerFigures) const;
	std::vector<Pos> GetMovePath(Pos destinationCell, Pos currentPos) const;
};