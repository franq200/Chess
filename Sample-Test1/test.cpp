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

	char GetFigureSymbol(const IFigure& figure)
	{
		switch (figure.GetType())
		{
		case FigureType::pawn: return 'p';
		case FigureType::rook: return 'r';
		case FigureType::knight: return 'n';
		case FigureType::bishop: return 'b';
		case FigureType::queen: return 'q';
		case FigureType::king: return 'k';
		default: return '?';
		}
	}

	// Draws the board as seen in the window. White figures are uppercase, black are lowercase, '.' is an empty cell.
	std::string DrawBoard(const Board& board)
	{
		std::string drawing;
		for (int16_t y = 0; y < 8; y++)
		{
			for (int16_t x = 0; x < 8; x++)
			{
				const Pos cell(x, y);
				char symbol = '.';
				if (board.IsCellOccupied(cell, whitePlayer))
				{
					symbol = static_cast<char>(std::toupper(GetFigureSymbol(*FigureAt(whitePlayer, cell))));
				}
				else if (board.IsCellOccupied(cell, blackPlayer))
				{
					symbol = GetFigureSymbol(*FigureAt(blackPlayer, cell));
				}
				drawing += symbol;
			}
			drawing += '\n';
		}
		return drawing;
	}

	void ExpectTextureUsed(const std::string& name, int times)
	{
		EXPECT_CALL(dynamic_cast<TextureMock&>(*texturesMock.at(name)), GetTexture()).Times(times);
	}

	Board CreateBoard(const std::vector<FigureSetup>& setup)
	{
		Board board(functions::CreateCells(), texturesMock, setup);
		board.CreateFigures(texturesMock, whitePlayer, blackPlayer);
		return board;
	}

	bool CanMove(Board& board, PlayerColor color, Pos from, Pos to)
	{
		board.SetCurrentFigure(from, color);
		return board.IsMovePossible(to);
	}

	IPlayerPtr whitePlayer = std::make_unique<Player>();
	IPlayerPtr blackPlayer = std::make_unique<Player>();
};

TEST_F(BoardSetupTest, StandardSetupHasAllFiguresOnTheirCells)
{
	Board board(functions::CreateCells(), texturesMock);
	board.CreateFigures(texturesMock, whitePlayer, blackPlayer);

	EXPECT_EQ(DrawBoard(board),
		"rnbqkbnr\n"
		"pppppppp\n"
		"........\n"
		"........\n"
		"........\n"
		"........\n"
		"PPPPPPPP\n"
		"RNBQKBNR\n");
	EXPECT_EQ(whitePlayer->GetFigures().size(), 16);
	EXPECT_EQ(blackPlayer->GetFigures().size(), 16);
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

TEST_F(BoardSetupTest, CustomSetupHasOnlyGivenFigures)
{
	Board board = CreateBoard({
		{ FigureType::king, PlayerColor::white, Pos(4, 7) },
		{ FigureType::queen, PlayerColor::white, Pos(1, 2) },
		{ FigureType::king, PlayerColor::black, Pos(0, 0) }
	});

	EXPECT_EQ(DrawBoard(board),
		"k.......\n"
		"........\n"
		".Q......\n"
		"........\n"
		"........\n"
		"........\n"
		"........\n"
		"....K...\n");
	EXPECT_EQ(whitePlayer->GetFigures().size(), 2);
	EXPECT_EQ(blackPlayer->GetFigures().size(), 1);
}

// Each player has different figures here, so swapped colors of textures are detected.
TEST_F(BoardSetupTest, FiguresUseTexturesOfTheirColor)
{
	ExpectTextureUsed("whiteKing", 1);
	ExpectTextureUsed("whiteQueen", 1);
	ExpectTextureUsed("whiteRook", 0);
	ExpectTextureUsed("blackKing", 1);
	ExpectTextureUsed("blackQueen", 0);
	ExpectTextureUsed("blackRook", 1);

	CreateBoard({
		{ FigureType::king, PlayerColor::white, Pos(4, 7) },
		{ FigureType::queen, PlayerColor::white, Pos(3, 7) },
		{ FigureType::king, PlayerColor::black, Pos(4, 0) },
		{ FigureType::rook, PlayerColor::black, Pos(0, 0) }
	});
}

// White rook on e2 stands between its king on e1 and black rook on e8.
class PinnedRookTest : public BoardSetupTest
{
protected:
	const std::vector<FigureSetup> pinnedRook = {
		{ FigureType::king, PlayerColor::white, Pos(4, 7) },
		{ FigureType::rook, PlayerColor::white, Pos(4, 6) },
		{ FigureType::rook, PlayerColor::black, Pos(4, 0) },
		{ FigureType::king, PlayerColor::black, Pos(0, 0) }
	};
};

TEST_F(PinnedRookTest, MovesOnlyAlongPinLine)
{
	Board board = CreateBoard(pinnedRook);

	EXPECT_TRUE(CanMove(board, PlayerColor::white, Pos(4, 6), Pos(4, 3)));
	EXPECT_TRUE(CanMove(board, PlayerColor::white, Pos(4, 6), Pos(4, 0)));
	EXPECT_FALSE(CanMove(board, PlayerColor::white, Pos(4, 6), Pos(3, 6)));
}

TEST_F(PinnedRookTest, TakingRemovesFigureFromOpponent)
{
	Board board = CreateBoard(pinnedRook);

	ASSERT_TRUE(CanMove(board, PlayerColor::white, Pos(4, 6), Pos(4, 0)));
	board.MoveCurrentFiguresToNewCell(Pos(4, 0), blackPlayer);

	EXPECT_EQ(DrawBoard(board),
		"k...R...\n"
		"........\n"
		"........\n"
		"........\n"
		"........\n"
		"........\n"
		"........\n"
		"....K...\n");
	EXPECT_EQ(blackPlayer->GetFigures().size(), 1);
	// The taken rook must not give check any more, so the king can enter its line.
	EXPECT_TRUE(CanMove(board, PlayerColor::white, Pos(4, 7), Pos(4, 6)));
}

TEST_F(BoardSetupTest, InvalidSetupThrows)
{
	const FigureSetup whiteKing = { FigureType::king, PlayerColor::white, Pos(4, 7) };
	const FigureSetup blackKing = { FigureType::king, PlayerColor::black, Pos(4, 0) };
	const std::map<std::string, std::vector<FigureSetup>> invalidSetups = {
		{ "empty", {} },
		{ "no white king", { blackKing } },
		{ "no black king", { whiteKing } },
		{ "two white kings", { whiteKing, blackKing, { FigureType::king, PlayerColor::white, Pos(0, 7) } } },
		{ "two figures on one cell", { whiteKing, blackKing, { FigureType::rook, PlayerColor::white, Pos(4, 0) } } },
		{ "x too small", { whiteKing, blackKing, { FigureType::rook, PlayerColor::white, Pos(-1, 0) } } },
		{ "x too big", { whiteKing, blackKing, { FigureType::rook, PlayerColor::white, Pos(8, 0) } } },
		{ "y too small", { whiteKing, blackKing, { FigureType::rook, PlayerColor::white, Pos(0, -1) } } },
		{ "y too big", { whiteKing, blackKing, { FigureType::rook, PlayerColor::white, Pos(0, 8) } } }
	};

	for (const auto& [name, setup] : invalidSetups)
	{
		EXPECT_THROW(Board(functions::CreateCells(), texturesMock, setup), std::exception) << name;
	}
}

class PawnDirectionTest : public BoardSetupTest
{
protected:
	Board CreateBoardWithPawn(PlayerColor color, Pos pos)
	{
		return CreateBoard({
			{ FigureType::king, PlayerColor::white, Pos(7, 7) },
			{ FigureType::king, PlayerColor::black, Pos(7, 0) },
			{ FigureType::pawn, color, pos }
		});
	}
};

TEST_F(PawnDirectionTest, WhitePawnInTheMiddleMovesUpByOne)
{
	Board board = CreateBoardWithPawn(PlayerColor::white, Pos(4, 4));

	EXPECT_TRUE(CanMove(board, PlayerColor::white, Pos(4, 4), Pos(4, 3)));
	EXPECT_FALSE(CanMove(board, PlayerColor::white, Pos(4, 4), Pos(4, 2)));
	EXPECT_FALSE(CanMove(board, PlayerColor::white, Pos(4, 4), Pos(4, 5)));
}

TEST_F(PawnDirectionTest, BlackPawnInTheMiddleMovesDownByOne)
{
	Board board = CreateBoardWithPawn(PlayerColor::black, Pos(4, 3));

	EXPECT_TRUE(CanMove(board, PlayerColor::black, Pos(4, 3), Pos(4, 4)));
	EXPECT_FALSE(CanMove(board, PlayerColor::black, Pos(4, 3), Pos(4, 5)));
	EXPECT_FALSE(CanMove(board, PlayerColor::black, Pos(4, 3), Pos(4, 2)));
}

TEST_F(PawnDirectionTest, BlackPawnOnWhiteStartingRowMovesDown)
{
	Board board = CreateBoardWithPawn(PlayerColor::black, Pos(4, 6));

	EXPECT_TRUE(CanMove(board, PlayerColor::black, Pos(4, 6), Pos(4, 7)));
	EXPECT_FALSE(CanMove(board, PlayerColor::black, Pos(4, 6), Pos(4, 5)));
}

TEST_F(PawnDirectionTest, WhitePawnOnStartingRowCanMoveByTwo)
{
	Board board = CreateBoardWithPawn(PlayerColor::white, Pos(4, 6));

	EXPECT_TRUE(CanMove(board, PlayerColor::white, Pos(4, 6), Pos(4, 5)));
	EXPECT_TRUE(CanMove(board, PlayerColor::white, Pos(4, 6), Pos(4, 4)));
}

TEST_F(PawnDirectionTest, BlackPawnOnStartingRowCanMoveByTwo)
{
	Board board = CreateBoardWithPawn(PlayerColor::black, Pos(4, 1));

	EXPECT_TRUE(CanMove(board, PlayerColor::black, Pos(4, 1), Pos(4, 2)));
	EXPECT_TRUE(CanMove(board, PlayerColor::black, Pos(4, 1), Pos(4, 3)));
}

TEST_F(PawnDirectionTest, WhitePawnOnLastRowHasNoMoves)
{
	Board board = CreateBoardWithPawn(PlayerColor::white, Pos(4, 0));

	EXPECT_FALSE(CanMove(board, PlayerColor::white, Pos(4, 0), Pos(4, 1)));
	EXPECT_TRUE(FigureAt(whitePlayer, Pos(4, 0))->CalculatePossibleMoves(whitePlayer->GetFigures(), blackPlayer->GetFigures()).empty());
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
