#include "gtest/gtest.h"
#include "TextureMock.h"
#include "WindowMock.h"
#include "BoardMock.h"
#include "PlayerMock.h"
#include "FigureMock.h"
#include "CellMock.h"
#include "Game.h"
#include "Board.h"
#include "Player.h"
#include "Helper.h"
#include "MouseMock.h"

namespace
{
	std::array<ICellPtr, 64> CreateCells()
	{
		std::array<ICellPtr, 64> cells;
		for (int i = 0; i < cells.size(); i++)
		{
			cells[i] = std::make_unique<testing::NiceMock<CellMock>>();
		}
		return cells;
	}

	FiguresVector CreateFigures()
	{
		FiguresVector figures;
		for (int i = 0; i < 16; i++)
		{
			figures.push_back(std::make_shared<testing::NiceMock<FigureMock>>());
		}
		return figures;
	}

	TexturesMap CreateTextures()
	{
		TexturesMap textures;
		textures["blackPawn"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["blackQueen"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["blackKing"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["blackKnight"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["blackRook"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["blackBishop"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["whitePawn"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["whiteQueen"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["whiteKing"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["whiteKnight"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["whiteRook"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["whiteBishop"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["boardGrey"] = std::make_unique<testing::NiceMock<TextureMock>>();
		textures["boardRed"] = std::make_unique<testing::NiceMock<TextureMock>>();
		return textures;
	}
}

class BasicChessTests : public testing::Test
{
protected:
	std::unique_ptr<testing::NiceMock<BoardMock>> boardMock{ std::make_unique<testing::NiceMock<BoardMock>>() };
	std::unique_ptr<testing::NiceMock<WindowMock>> windowMock{ std::make_unique<testing::NiceMock<WindowMock>>() };
	std::unique_ptr<testing::NiceMock<MouseMock>> mouseMock{ std::make_unique<testing::NiceMock<MouseMock>>() };
	std::unique_ptr<testing::NiceMock<PlayerMock>> white = std::make_unique<testing::NiceMock<PlayerMock>>();
	std::unique_ptr<testing::NiceMock<PlayerMock>> black = std::make_unique<testing::NiceMock<PlayerMock>>();
	TexturesMap texturesMock = CreateTextures();
};

class GameTest : public BasicChessTests
{
protected:
	Game createSut()
	{
		Game game(texturesMock, std::move(boardMock), std::move(windowMock), std::move(mouseMock), std::move(white), std::move(black));
		return game;
	}

	void ExpectWhitePlayerFigures(const FiguresVector& figures)
	{
		EXPECT_CALL(*white, GetFigures()).Times(testing::AtLeast(1)).WillRepeatedly(testing::ReturnRefOfCopy(figures));
	}

	void ExpectBlackPlayerFigures(const FiguresVector& figures)
	{
		EXPECT_CALL(*black, GetFigures()).Times(testing::AtLeast(1)).WillRepeatedly(testing::ReturnRefOfCopy(figures));
	}

	void ExpectTexturesLoaded()
	{
		for (auto& [key, texture] : texturesMock)
		{
			EXPECT_CALL(dynamic_cast<TextureMock&>(*texture), LoadFromFile(testing::_)).Times(1).WillOnce(testing::Return(true));
		}
	}

	void ExpectSomeTexturesToFail(int amountOfTexturesToFail)
	{
		int i = 0;
		for (auto& [key, texture] : texturesMock)
		{
			if (i < amountOfTexturesToFail)
			{
				EXPECT_CALL(dynamic_cast<TextureMock&>(*texture), LoadFromFile(testing::_)).Times(1).WillOnce(testing::Return(false));
			}
			else
			{
				EXPECT_CALL(dynamic_cast<TextureMock&>(*texture), LoadFromFile(testing::_)).Times(1).WillOnce(testing::Return(true));
			}
			i++;
		}
	}
};

TEST_F(GameTest, AreTexturesBeingLoaded)
{
	ExpectTexturesLoaded();
	Game game = createSut();
}

TEST_F(GameTest, DoesTexturesDetectIfOneTextureFailsToLoadAndThrowException)
{
	ExpectSomeTexturesToFail(1);
	EXPECT_THROW(Game game = createSut(), std::exception);
}

TEST_F(GameTest, DoesTexturesDetectIfFiveTextureFailsToLoadAndThrowException)
{
	ExpectSomeTexturesToFail(5);
	EXPECT_THROW(Game game = createSut(), std::exception);
}

TEST_F(GameTest, WindowClearAndDisplayFunctionsShouldBeCalledAsLongAsFunctionIsOpenReturnTrue)
{
	ExpectTexturesLoaded();
	ExpectBlackPlayerFigures(CreateFigures());
	EXPECT_CALL(*white, IsAnyMovePossible(testing::_)).WillRepeatedly(testing::Return(true));
	EXPECT_CALL(*windowMock, IsOpen()).Times(4).WillOnce(testing::Return(true)).WillOnce(testing::Return(true)).WillOnce(testing::Return(true)).WillOnce(testing::Return(false));
	EXPECT_CALL(*mouseMock, IsMouseInWindow(testing::_)).WillRepeatedly(testing::Return(true));
	EXPECT_CALL(*windowMock, Clear()).Times(3);
	EXPECT_CALL(*boardMock, Draw(testing::_)).Times(3);
	EXPECT_CALL(*windowMock, Display()).Times(3);
	EXPECT_CALL(*windowMock, PollEvent(testing::_)).Times(testing::AtLeast(1));
	Game game = createSut();
	game.Update();
}

// Window events (e.g. clicking X) have to be handled no matter where the mouse is.
// The X button lies on the title bar, so the mouse is outside of the board when it is clicked.
class GameWindowEventsTest : public GameTest
{
protected:
	void SetUp() override
	{
		ExpectTexturesLoaded();
		ON_CALL(*black, GetFigures()).WillByDefault(testing::ReturnRef(m_noFigures));
		ON_CALL(*white, IsAnyMovePossible(testing::_)).WillByDefault(testing::Return(true));
		EXPECT_CALL(*windowMock, IsOpen()).WillOnce(testing::Return(true)).WillRepeatedly(testing::Return(false));
	}

	void SetMouseInWindow(bool isInWindow)
	{
		ON_CALL(*mouseMock, IsMouseInWindow(testing::_)).WillByDefault(testing::Return(isInWindow));
	}

	const FiguresVector m_noFigures;
};

TEST_F(GameWindowEventsTest, PollsEventsWhenMouseIsInsideWindow)
{
	SetMouseInWindow(true);
	EXPECT_CALL(*windowMock, PollEvent(testing::_)).Times(testing::AtLeast(1));

	Game game = createSut();
	game.Update();
}

TEST_F(GameWindowEventsTest, PollsEventsWhenMouseIsOutsideWindow)
{
	SetMouseInWindow(false);
	EXPECT_CALL(*windowMock, PollEvent(testing::_)).Times(testing::AtLeast(1));

	Game game = createSut();
	game.Update();
}

TEST_F(GameWindowEventsTest, DoesNotCloseWindowWhenThereAreNoEvents)
{
	SetMouseInWindow(true);
	EXPECT_CALL(*windowMock, Close()).Times(0);

	Game game = createSut();
	game.Update();
}

struct GetCellIndexFixture : public ::testing::Test
{
};

struct Parameters
{
	Pos index;
	int result = 0;
};

class GetCellIndexParameterizedTestFixtureCorrectNumbers : public ::testing::TestWithParam<Parameters> {};

TEST_P(GetCellIndexParameterizedTestFixtureCorrectNumbers, GetCellIndexTestCorrectNumbers)
{
	Parameters parameters = GetParam();
	EXPECT_EQ(functions::GetCellIndex(parameters.index), parameters.result);
}

INSTANTIATE_TEST_SUITE_P(GetCellIndexTestCorrectNumbers, GetCellIndexParameterizedTestFixtureCorrectNumbers, ::testing::Values(
	Parameters{ {7, 1}, 15 },
	Parameters{ {1, 4}, 33 },
	Parameters{ {3, 7}, 59 },
	Parameters{ {7, 7}, 63 },
	Parameters{ {0, 0}, 0 },
	Parameters{ {1, 1}, 9 },
	Parameters{ {5, 5}, 45 }
));


class GetCellIndexParameterizedTestFixtureWrongNumbers : public ::testing::TestWithParam<Parameters> {};

TEST_P(GetCellIndexParameterizedTestFixtureWrongNumbers, GetCellIndexTestWrongNumbers)
{
	Parameters parameters = GetParam();
	EXPECT_THROW(functions::GetCellIndex(parameters.index), std::exception);
}

INSTANTIATE_TEST_SUITE_P(GetCellIndexTestWrongNumbers, GetCellIndexParameterizedTestFixtureWrongNumbers, ::testing::Values(
	Parameters{ {8, 4}, 34 },
	Parameters{ {3, 8}, 1 },
	Parameters{ {9, 9}, 16 }
));


class BoardTest : public BasicChessTests
{
protected:
	Board CreateSut()
	{
		Board board(std::move(cellsMock), texturesMock);
		return board;
	}
	std::array <ICellPtr, 64> cellsMock = CreateCells();
};

TEST_F(BoardTest, jjjj)
{
	Pos expectedPos = Pos(0, 0);
	testing::NiceMock<CellMock>* expectedMock = dynamic_cast<testing::NiceMock<CellMock>*>(cellsMock[functions::GetCellIndex(expectedPos)].get());
	EXPECT_TRUE( expectedMock != nullptr);
    EXPECT_CALL(*expectedMock, IsOccupiedByPlayer(testing::_)).WillOnce(testing::Return(true));
//	EXPECT_CALL(*cellsMock[functions::GetCellIndex(expectedPos)], IsOccupiedByPlayer(testing::_)).WillOnce(testing::Return(true));
	Board board = CreateSut();

	board.IsCellOccupied(Pos(0, 0), std::move(white));
}

class BoardSetupTest : public BasicChessTests
{
protected:
	IFigurePtr FigureAt(const IPlayerPtr& player, Pos pos)
	{
		for (const auto& figure : player->GetFigures())
		{
			if (figure->GetPosition() == pos)
			{
				return figure;
			}
		}
		return nullptr;
	}

	// The number of moves on an empty board tells apart figures which have no Is...() method.
	void ExpectFigureWithMoves(const IPlayerPtr& player, Pos pos, size_t movesOnEmptyBoard)
	{
		IFigurePtr figure = FigureAt(player, pos);
		ASSERT_TRUE(figure != nullptr) << "no figure at " << pos.x << "," << pos.y;
		EXPECT_EQ(figure->CalculatePossibleMoves({}, {}).size(), movesOnEmptyBoard) << "figure at " << pos.x << "," << pos.y;
	}

	void ExpectStandardFigures(const IPlayerPtr& player, int16_t figuresRow, int16_t pawnsRow)
	{
		const size_t knightMoves = 3;
		const size_t bishopMoves = 7;
		const size_t rookMoves = 14;
		const size_t queenMoves = 21;
		const size_t kingMoves = 5;

		EXPECT_EQ(player->GetFigures().size(), 16);
		ExpectFigureWithMoves(player, Pos(0, figuresRow), rookMoves);
		ExpectFigureWithMoves(player, Pos(1, figuresRow), knightMoves);
		ExpectFigureWithMoves(player, Pos(2, figuresRow), bishopMoves);
		ExpectFigureWithMoves(player, Pos(3, figuresRow), queenMoves);
		ExpectFigureWithMoves(player, Pos(4, figuresRow), kingMoves);
		ExpectFigureWithMoves(player, Pos(5, figuresRow), bishopMoves);
		ExpectFigureWithMoves(player, Pos(6, figuresRow), knightMoves);
		ExpectFigureWithMoves(player, Pos(7, figuresRow), rookMoves);
		for (int16_t x = 0; x < 8; x++)
		{
			IFigurePtr pawn = FigureAt(player, Pos(x, pawnsRow));
			ASSERT_TRUE(pawn != nullptr) << "no figure at " << x << "," << pawnsRow;
			EXPECT_TRUE(pawn->IsPawn());
		}
	}

	void ExpectTextureUsed(const std::string& name, int times)
	{
		EXPECT_CALL(dynamic_cast<TextureMock&>(*texturesMock.at(name)), GetTexture()).Times(times).WillRepeatedly(testing::Return(nullptr));
	}

	IPlayerPtr whitePlayer = std::make_unique<Player>();
	IPlayerPtr blackPlayer = std::make_unique<Player>();
};

TEST_F(BoardSetupTest, StandardSetupHasAllFiguresOnTheirCells)
{
	Board board(functions::CreateCells(), texturesMock);
	board.CreateFigures(texturesMock, whitePlayer, blackPlayer);

	ExpectStandardFigures(whitePlayer, 7, 6);
	ExpectStandardFigures(blackPlayer, 0, 1);
	EXPECT_TRUE(FigureAt(whitePlayer, Pos(4, 7))->IsKing());
	EXPECT_TRUE(FigureAt(blackPlayer, Pos(4, 0))->IsKing());
	for (int16_t x = 0; x < 8; x++)
	{
		EXPECT_TRUE(board.IsCellOccupied(Pos(x, 7), whitePlayer));
		EXPECT_TRUE(board.IsCellOccupied(Pos(x, 6), whitePlayer));
		EXPECT_TRUE(board.IsCellOccupied(Pos(x, 1), blackPlayer));
		EXPECT_TRUE(board.IsCellOccupied(Pos(x, 0), blackPlayer));
	}
}

TEST_F(BoardSetupTest, StandardSetupUsesTextureOfEachFigure)
{
	for (const std::string color : { "white", "black" })
	{
		ExpectTextureUsed(color + "Pawn", 8);
		ExpectTextureUsed(color + "Rook", 2);
		ExpectTextureUsed(color + "Knight", 2);
		ExpectTextureUsed(color + "Bishop", 2);
		ExpectTextureUsed(color + "Queen", 1);
		ExpectTextureUsed(color + "King", 1);
	}

	Board board(functions::CreateCells(), texturesMock);
	board.CreateFigures(texturesMock, whitePlayer, blackPlayer);
}

class PlayerTest : public BasicChessTests
{
protected:
	Player CreateSut()
	{
		Player player;
		return player;
	}
};

// The window is 1000x1000 px, so valid pixels are 0..999 on both axes.
// Pixel 1000 would give cell 8, which does not exist on the board (cells are 0..7).
TEST(IsPixelInWindowTest, FirstPixelIsInside)
{
	EXPECT_TRUE(functions::IsPixelInWindow(Pos(0, 0)));
}

TEST(IsPixelInWindowTest, LastPixelIsInside)
{
	EXPECT_TRUE(functions::IsPixelInWindow(Pos(999, 999)));
}

TEST(IsPixelInWindowTest, PixelJustBehindRightEdgeIsOutside)
{
	EXPECT_FALSE(functions::IsPixelInWindow(Pos(1000, 500)));
}

TEST(IsPixelInWindowTest, PixelJustBehindBottomEdgeIsOutside)
{
	EXPECT_FALSE(functions::IsPixelInWindow(Pos(500, 1000)));
}

TEST(IsPixelInWindowTest, PixelJustBeforeLeftEdgeIsOutside)
{
	EXPECT_FALSE(functions::IsPixelInWindow(Pos(-1, 500)));
}

TEST(IsPixelInWindowTest, PixelJustAboveTopEdgeIsOutside)
{
	EXPECT_FALSE(functions::IsPixelInWindow(Pos(500, -1)));
}
