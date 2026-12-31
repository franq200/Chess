#include "figures/Queen.h"
#include "interface/IRectangleShape.h"

Queen::Queen(PlayerColor color, const TexturesMap& textures, Pos pos) : Figure(color, "Queen", textures, pos)
{
    m_directions = {
            Pos(1, 0),
            Pos(0, 1),
            Pos(-1, 0),
            Pos(0, -1),
            Pos(1, 1),
            Pos(1, -1),
            Pos(-1, 1),
            Pos(-1, -1)
    };
}

std::shared_ptr<IFigure> Queen::Clone()
{
    return std::make_shared<Queen>(*this);
}

FigureType Queen::GetType() const
{
    return FigureType::queen;
}

bool Queen::IsMoveAllowedForThisFigure(Pos destinationCell, const FiguresVector& currentPlayerFigures, const FiguresVector& opponentPlayerFigures) const
{
    Pos pos = GetPosition();
    uint8_t yDifference = std::abs(destinationCell.y - pos.y);
    uint8_t xDifference = std::abs(destinationCell.x - pos.x);
    return (xDifference == yDifference && xDifference != 0) || ((xDifference == 0) ^ (yDifference == 0));
}
