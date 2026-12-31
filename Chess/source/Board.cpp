#include "Board.h"
#include <algorithm>
#include "interface/IPlayer.h"
#include "interface/IWindow.h"
#include "figures/Rook.h"
#include "figures/Queen.h"
#include "figures/Pawn.h"
#include "figures/Knight.h"
#include "figures/King.h"
#include "figures/Bishop.h"
#include "interface/ICell.h"
#include "interface/ITexture.h"
#include "interface/IRectangleShape.h"
#include "IMoveExecutor.h"

namespace
{
	std::vector<Pos> GetOpponentTakingMoves(const FiguresVector& opponentPlayerFigures, const FiguresVector& currentPlayerFigures)
	{
		std::vector<Pos> takingMoves;
		for (auto& opponentFigure : opponentPlayerFigures)
		{
			std::vector<MoveExecutorPtr> possibleMoves = opponentFigure->CalculatePossibleMoves(opponentPlayerFigures, currentPlayerFigures);
			for (auto& move : possibleMoves)
			{
				if (opponentFigure->IsFigureTaking(move->GetDestinationPos(), currentPlayerFigures))
				{
					takingMoves.push_back(move->GetDestinationPos());
				}
			}
		}
		return takingMoves;
	}

	std::vector<FigureSetup> StandardSetup()
	{
		const std::array<FigureType, 8> figuresRow = {
			FigureType::rook, FigureType::knight, FigureType::bishop, FigureType::queen,
			FigureType::king, FigureType::bishop, FigureType::knight, FigureType::rook
		};

		std::vector<FigureSetup> setup;
		for (int16_t x = 0; x < size::boardCellsX; x++)
		{
			setup.push_back({ figuresRow[x], PlayerColor::black, Pos(x, 0) });
			setup.push_back({ FigureType::pawn, PlayerColor::black, Pos(x, 1) });
			setup.push_back({ FigureType::pawn, PlayerColor::white, Pos(x, 6) });
			setup.push_back({ figuresRow[x], PlayerColor::white, Pos(x, 7) });
		}
		return setup;
	}

	void ValidateSetup(const std::vector<FigureSetup>& setup)
	{
		for (PlayerColor color : { PlayerColor::white, PlayerColor::black })
		{
			auto isKing = [color](const FigureSetup& figure) {return figure.type == FigureType::king && figure.color == color; };
			if (std::count_if(setup.begin(), setup.end(), isKing) != 1)
			{
				throw(std::exception("each player must have exactly one king"));
			}
		}

		for (const auto& figure : setup)
		{
			const Pos pos = figure.pos;
			if (pos.x < 0 || pos.x >= size::boardCellsX || pos.y < 0 || pos.y >= size::boardCellsY)
			{
				throw(std::exception("figure outside of the board"));
			}
			if (std::count_if(setup.begin(), setup.end(), [pos](const FigureSetup& other) {return other.pos == pos; }) != 1)
			{
				throw(std::exception("two figures on the same cell"));
			}
		}
	}

	IFigurePtr CreateFigure(const FigureSetup& figure, const TexturesMap& textures)
	{
		const Size size = Size(size::cellSizeXPix, size::cellSizeYPix);
		const std::string color = figure.color == PlayerColor::white ? "white" : "black";
		switch (figure.type)
		{
		case FigureType::pawn: return std::make_shared<Pawn>(*textures.at(color + "Pawn"), figure.pos, size);
		case FigureType::rook: return std::make_shared<Rook>(*textures.at(color + "Rook"), figure.pos, size);
		case FigureType::knight: return std::make_shared<Knight>(*textures.at(color + "Knight"), figure.pos, size);
		case FigureType::bishop: return std::make_shared<Bishop>(*textures.at(color + "Bishop"), figure.pos, size);
		case FigureType::queen: return std::make_shared<Queen>(*textures.at(color + "Queen"), figure.pos, size);
		case FigureType::king: return std::make_shared<King>(*textures.at(color + "King"), figure.pos, size);
		default: throw(std::exception("unknown figure type"));
		}
	}
}

Board::Board(std::array<ICellPtr, 64> cells, TexturesMap& textures) :
	Board(std::move(cells), textures, StandardSetup())
{
}

Board::Board(std::array<ICellPtr, 64> cells, TexturesMap& textures, std::vector<FigureSetup> setup) :
	m_setup(std::move(setup))
{
	ValidateSetup(m_setup);
	CreateBoard(cells);
}

void Board::Draw(IWindowPtr& window)
{
	DrawCells(window);
	DrawFiguresAndHighlights(window);
}

std::pair<FiguresVector, IFigurePtr> Board::CloneFigures(const IFigurePtr& currentKing, const FiguresVector& currentPlayerFigures) const
{
	FiguresVector clonedFigures;
	IFigurePtr clonedKing;
	for (const auto& figure : currentPlayerFigures)
	{
		if (figure == currentKing)
		{
			clonedKing = figure->Clone();
			clonedFigures.emplace_back(clonedKing);
		}
		else
		{
			clonedFigures.emplace_back(figure->Clone());
		}
	}
	return std::pair<FiguresVector, IFigurePtr>(clonedFigures, clonedKing);
}

FiguresVector Board::CloneOpponentFigures(const FiguresVector& opponentPlayerFigures) const
{
	FiguresVector clonedFigures;
	for (const auto& figure : opponentPlayerFigures)
	{
		clonedFigures.emplace_back(figure->Clone());
	}
	return clonedFigures;
}

bool Board::IsShortCastlePossible(const Positions& opponentTakingMoves) const
{
	//if king not under attack
	//if rook pos.y == king pos.y and rook pos.x == 0

	if (std::find_if(opponentTakingMoves.begin(), opponentTakingMoves.end(), [this](auto takingMove) {return takingMove == m_whiteKing->GetPosition() || takingMove == m_blackKing->GetPosition(); }) != opponentTakingMoves.end())
	{
		return false;
	}

}

bool Board::IsLongCastlePossible(const Positions& opponentTakingMoves) const
{
	return false;
}

std::vector<Pos> Board::GetTakingMoves(const IFigurePtr& currentFigure, const Figures& opponentFigures, const MoveExecutors& possibleMoves) const
{
	std::vector<Pos> takingMoves;
	for (auto& move : possibleMoves)
	{
		if (currentFigure->IsFigureTaking(move->GetDestinationPos(), opponentFigures))
		{
			takingMoves.push_back(move->GetDestinationPos());
		}
	}
	return takingMoves;
}

void Board::HighlightMoves(const MoveExecutors& possibleMoves)
{
	for (auto& move : possibleMoves)
	{
		auto moveDestinationPos = move->GetDestinationPos();
		if (!m_takingMoves.empty() && std::find_if(m_takingMoves.begin(), m_takingMoves.end(), [moveDestinationPos](auto takingMove) {return takingMove.x == moveDestinationPos.x;}) == m_takingMoves.end())
		{
			m_board.at(moveDestinationPos.x).at(moveDestinationPos.y)->HighlightAsTaking();
		}
		else
		{
			m_board.at(moveDestinationPos.x).at(moveDestinationPos.y)->Highlight();
		}
	}
}

bool Board::IsCellOccupied(Pos mouseCell, const IPlayerPtr& currentPlayer) const
{
	return m_board.at(mouseCell.x).at(mouseCell.y)->IsOccupiedByPlayer(currentPlayer);
}

void Board::SetCurrentFigure(Pos mouseCell, PlayerColor currentPlayer)
{
	RemoveHighlights();
	m_selectedFigureCell = mouseCell;
	auto currentFigure = GetCurrentFigure();
	UpdatePossibleMoves(currentPlayer);
}

bool Board::IsMovePossible(Pos mouseCell) const
{
	if (IsCurrentFigureSet())
	{
		const IFigurePtr currentFigure = GetCurrentFigure();
		return currentFigure->IsInPossibleMoves(mouseCell);
	}
	return false;
}

void Board::UpdatePossibleMoves(PlayerColor currentPlayer)
{
	m_takingMoves.clear();
	const IFigurePtr currentFigure = GetCurrentFigure();
	auto [currentPlayerFigures, opponentFigures] = GetPlayersFigures(currentPlayer);
	auto opponentTakingMoves = GetOpponentTakingMoves(currentPlayerFigures, opponentFigures);
	MoveExecutors possibleMoves = currentFigure->CalculatePossibleMoves(currentPlayerFigures, opponentFigures);
	RemoveForbiddenMoves(possibleMoves, currentFigure, GetCurrentKing(currentPlayer), opponentFigures, currentPlayerFigures);
	currentFigure->SetPossibleMoves(possibleMoves);
	m_takingMoves = GetTakingMoves(currentFigure, opponentFigures, possibleMoves);
	HighlightMoves(possibleMoves);
}

bool Board::IsCurrentFigureSet() const
{
	return m_selectedFigureCell.has_value();
}

void Board::MoveCurrentFiguresToNewCell(Pos mouseCell, IPlayerPtr& opponent)
{
	const IFigurePtr currentFigure = GetCurrentFigure();
	currentFigure->OnMove(*this, opponent, mouseCell);
}

void Board::CreateFigures(TexturesMap& textures, IPlayerPtr& white, IPlayerPtr& black)
{
	for (const auto& setup : m_setup)
	{
		const IFigurePtr figure = CreateFigure(setup, textures);
		m_figures[setup.color].push_back(figure);
		m_board[setup.pos.x][setup.pos.y]->SetFigure(figure);
		if (setup.type == FigureType::king)
		{
			(setup.color == PlayerColor::white ? m_whiteKing : m_blackKing) = figure;
		}
	}
	white->AddFigures(m_figures[PlayerColor::white], m_whiteKing);
	black->AddFigures(m_figures[PlayerColor::black], m_blackKing);
}

void Board::Animate(const Pos& mousePos)
{
	if (IsCurrentFigureSet())
	{
		auto currentFigure = GetCurrentFigure();
		auto currentFigurePos = currentFigure->GetPixelTempPosition();
		if (m_mousePosInFigure.has_value())
		{
			int newXPos = currentFigurePos.x + (mousePos.x - (currentFigurePos.x + m_mousePosInFigure.value().x));
			int newYPos = currentFigurePos.y + (mousePos.y - (currentFigurePos.y + m_mousePosInFigure.value().y));
			currentFigure->SetShapePos(Pos(newXPos, newYPos));
		}
		else if (!m_mousePosInFigure.has_value())
		{
			m_mousePosInFigure = Pos(mousePos.x - currentFigurePos.x, mousePos.y - currentFigurePos.y);
		}
	}
}

void Board::EndAnimation(const Pos& mouseCell)
{
	const bool moveNotExectuted = IsCurrentFigureSet();
	if (moveNotExectuted)
	{
		auto currentFigure = GetCurrentFigure();
		currentFigure->RestorePositionBeforeAnimation();
	}
	m_mousePosInFigure = std::nullopt;
}

void Board::RemoveFigure(Pos mouseCell, IPlayerPtr& opponent)
{
	for (auto& [color, figures] : m_figures)
	{
		std::erase_if(figures, [mouseCell](auto figure) {return figure->GetPosition() == mouseCell; });
	}
	opponent->RemoveFigure(mouseCell);
}

bool Board::IsItTakingMove(const Pos& move) const
{
	if (!m_takingMoves.empty())
	{
		return std::find(m_takingMoves.begin(), m_takingMoves.end(), move) != m_takingMoves.end();
	}
	return false;
}

void Board::DrawCells(IWindowPtr& window)
{
	for (int x = 0; x < m_board.size(); x++)
	{
		for (int y = 0; y < m_board[x].size(); y++)
		{
			m_board[x][y]->Draw(window);
		}
	}
}

void Board::DrawFiguresAndHighlights(IWindowPtr& window)
{
	for (int x = 0; x < m_board.size(); x++)
	{
		for (int y = 0; y < m_board[x].size(); y++)
		{
			m_board[x][y]->DrawFigures(window);
			m_board[x][y]->DrawHighlights(window);
		}
	}
	if (m_selectedFigureCell.has_value())
	{
		m_board[m_selectedFigureCell.value().x][m_selectedFigureCell.value().y]->DrawFigures(window);
	}
}

IFigurePtr Board::GetCurrentKing(PlayerColor currentPlayer) const
{
	if (currentPlayer == PlayerColor::white)
	{
		return m_whiteKing;
	}
	else
	{
		return m_blackKing;
	}
}

void Board::RemoveForbiddenMoves(MoveExecutors& possibleMoves, const IFigurePtr& currentFigure, const IFigurePtr& currentKing, const FiguresVector& opponentFigures, const FiguresVector& currentPlayerFigures)
{
	auto removeCondition = [&](const auto& possibleMove){
		auto [clonedFigures, clonedKing] = CloneFigures(currentKing, currentPlayerFigures);
		auto clonedOpponentFigures = CloneOpponentFigures(opponentFigures);
		auto currentFigureCopy = std::find(clonedFigures.begin(), clonedFigures.end(), currentFigure);

		(*currentFigureCopy)->SetPixelPosition(functions::GetPixelPosFromCellPos(possibleMove->GetDestinationPos()));
		std::erase_if(clonedOpponentFigures, [&](auto& figure) {return figure->GetPosition() == possibleMove->GetDestinationPos(); });
		auto opponentTakingMoves = GetOpponentTakingMoves(clonedOpponentFigures, clonedFigures);
		const auto& clonedKingPos = clonedKing->GetPosition();
		return std::any_of(opponentTakingMoves.begin(), opponentTakingMoves.end(), [&clonedKingPos](auto& el){return el == clonedKingPos;});
	};

	std::erase_if(possibleMoves, removeCondition);
}

std::pair<Figures, Figures> Board::GetPlayersFigures(PlayerColor currentPlayer) const
{
	Figures currentPlayerFigures = m_figures.at(currentPlayer);
	Figures opponentFigures;
	if (currentPlayer == PlayerColor::white)
	{
		opponentFigures = m_figures.at(PlayerColor::black);
	}
	else
	{
		opponentFigures = m_figures.at(PlayerColor::white);
	}
	return std::pair<Figures, Figures>(currentPlayerFigures, opponentFigures);
}

void Board::CreateBoard(std::array<ICellPtr, 64>& cells)
{
	for (int x = 0; x < 8; x++)
	{
		std::vector<ICellPtr> row;
		for (int y = 0; y < 8; y++)
		{
			uint8_t cellIndex = functions::GetCellIndex(Pos(x, y));
			if ((x + y) % 2 == 0)
			{
				cells[cellIndex]->SetFillColor(Color(0, 200, 0));
			}
			else
			{
				cells[cellIndex]->SetFillColor(Color(0, 0, 200));
			}
			cells[cellIndex]->SetPosition(Pos(static_cast<uint16_t>(x * size::cellSizeXPix), static_cast<uint16_t>(y * size::cellSizeYPix)));
			cells[cellIndex]->SetSize(Size(static_cast<uint8_t>(size::cellSizeXPix), static_cast<uint8_t>(size::cellSizeYPix)));
			row.push_back(std::move(cells[cellIndex]));
		}
		m_board.push_back(std::move(row));
	}
}

void Board::RemoveHighlights()
{
	for (int x = 0; x < m_board.size(); x++)
	{
		for (int y = 0; y < m_board[x].size(); y++)
		{
			m_board[x][y]->RemoveHighlight();
		}
	}
}

IFigurePtr Board::GetCurrentFigure() const
{
	if (IsCurrentFigureSet())
	{
		const int x = m_selectedFigureCell.value().x;
		const int y = m_selectedFigureCell.value().y;
		return m_board.at(x).at(y)->GetFigure();
	}
	return nullptr;
}
