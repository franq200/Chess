#pragma once
#include <memory>
#include "Figure.h"
#include "IMoveExecutor.h"

enum class MoveDirection : int8_t
{
	up = -1,
	down = 1,
	unknown = 0
};

class Pawn : public Figure
{
public:
	Pawn() = default;
	Pawn(PlayerColor color, const TexturesMap& textures, Pos pos);
	__declspec(dllexport) MoveExecutorPtr GenerateExecutor(Pos moveCell, const FiguresVector& currentPlayerFigures, const FiguresVector& opponentPlayerFigures) const override;
	__declspec(dllexport) std::shared_ptr<IFigure> Clone() override;
	__declspec(dllexport) FigureType GetType() const override;
	__declspec(dllexport) bool IsPawn() const override;
private:
	bool IsPromotion(Pos moveCell);
	void SetDirection(PlayerColor color);
	int8_t GetDirectionAsNumber() const;
	MoveDirection m_dir = MoveDirection::unknown;
	uint8_t m_startingHeight = 0;
protected:
	bool IsMoveAllowedForThisFigure(Pos destinationCell, const FiguresVector& currentPlayerFigures, const FiguresVector& opponentPlayerFigures) const override;
};

