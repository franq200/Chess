#pragma once
#include <memory>
#include "Figure.h"

class Queen : public Figure
{
public:
    Queen() = default;
    Queen(const ITexture& texture, Pos pos, Size size);
    __declspec(dllexport) std::shared_ptr<IFigure> Clone() override;
    __declspec(dllexport) FigureType GetType() const override;
protected:
    bool IsMoveAllowedForThisFigure(Pos destinationCell, const FiguresVector& currentPlayerFigures, const FiguresVector& opponentPlayerFigures) const override;
};

