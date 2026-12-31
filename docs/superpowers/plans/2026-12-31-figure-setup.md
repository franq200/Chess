# Ustawienie figur: plan implementacji

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** `Board` umie zacząć od dowolnego ustawienia figur, a figury tworzy się z koloru, mapy tekstur i pozycji.

**Architecture:** Ustawienie to `std::vector<FigureSetup>` przekazywany do `Board`; bez niego `Board` używa standardowego. Figury nadal powstają wewnątrz `Chess.dll`, więc testy działają przez publiczne metody `Board` i `Player`.

**Tech Stack:** C++20, MSBuild, SFML 2.6.2, GoogleTest/GoogleMock.

**Spec:** `docs/superpowers/specs/2026-12-31-figure-setup-design.md`

## Global Constraints

- Praca na branchu `figure-setup`, bez worktree. Każde zadanie kończy się commitem, pokazaniem diffa i zatrzymaniem: następne dopiero po review użytkownika.
- Nie zmieniać `IBoard`, `Gameplay`, `ChessExe/Source.cpp` ani zasad gry; nie naprawiać błędów z `TODO.md`.
- Nie eksportować konstruktorów figur. Nie dodawać nowych użyć SFML.
- Osie: `x` 0..7 to kolumny a..h, `y == 0` to rząd 8, `y == 7` to rząd 1. Czyli e4 = `Pos(4, 4)`.
- Stan wyjściowy: build przechodzi, 24 testy przechodzą, jedno ostrzeżenie C4715 (`IsShortCastlePossible`).

**Build i testy** (dalej „zbuduj i uruchom testy”), w PowerShell z katalogu repo:

```powershell
$msbuild = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -prerelease -requires Microsoft.Component.MSBuild -find "MSBuild\Current\Bin\MSBuild.exe"
& $msbuild Chess.sln /m /p:Configuration=Debug /p:Platform=x64 /v:minimal
if ($LASTEXITCODE -eq 0) { .\x64\Debug\Sample-Test1.exe }
```

## Review Focus

1. Puste ustawienie: wyjątek zamiast crasha (Zadanie 2).
2. Związana figura we własnym ustawieniu: nie odsłania króla (Zadanie 2).
3. Bicie we własnym ustawieniu: figura znika też z listy przeciwnika (Zadanie 2).
4. Biały pion na ostatnim rzędzie: brak ruchów, brak crasha (Zadanie 3).
5. Biały pion ustawiony na e2: nadal może iść o 2 pola (Zadanie 3).

---

### Task 1: Test standardowego ustawienia na obecnym kodzie

**Files:**
- Modify/Test: `Sample-Test1/test.cpp`

**Interfaces:**
- Produces: fixture `BoardSetupTest : BasicChessTests` z polami `IPlayerPtr whitePlayer`, `IPlayerPtr blackPlayer` (prawdziwe `Player`) i metodą `IFigurePtr FigureAt(const IPlayerPtr& player, Pos pos)`, zwracającą `nullptr`, gdy gracz nie ma figury na polu.

- [ ] **Step 1:** W `CreateTextures()` zamień `TextureMock` na `testing::NiceMock<TextureMock>`, żeby wywołania `GetTexture` nie zaśmiecały wyniku.

- [ ] **Step 2:** Dodaj fixture i testy. `Board` twórz przez `Board(functions::CreateCells(), texturesMock)`, a potem wołaj `CreateFigures(texturesMock, whitePlayer, blackPlayer)`.

`StandardSetupHasAllFiguresOnTheirCells`: obaj gracze mają po 16 figur. Dla białych `y = 7`, a piony `y = 6`; dla czarnych `y = 0`, a piony `y = 1`. Rodzaj rozpoznawaj tak (liczba ruchów to `CalculatePossibleMoves({}, {}).size()`, czyli na pustej planszy):

| x | oczekiwane |
|---|---|
| 0, 7 | `IsRook()` |
| 1, 6 | 3 ruchy (skoczek) |
| 2, 5 | 7 ruchów (goniec) |
| 3 | 21 ruchów (hetman) |
| 4 | `IsKing()` |
| 0..7 w rzędzie pionów | `IsPawn()` |

`StandardSetupUsesTextureOfEachFigure`: przed `CreateFigures` ustaw `EXPECT_CALL(..., GetTexture()).Times(n)` dla prefiksów `white` i `black`: `Pawn` 8, `Rook` 2, `Knight` 2, `Bishop` 2, `Queen` 1, `King` 1.

> **Zmiana po review:** rodzaj figury podaje `IFigure::GetType()` (`Chess/include/FigureType.h`), a test porównuje całą planszę narysowaną przez `std::string DrawBoard(const Board& board)`: białe wielkimi literami, czarne małymi, `.` to puste pole. Zastępuje to tabelę powyżej.

- [ ] **Step 3:** Zbuduj i uruchom testy. Oczekiwane: 26 testów przechodzi; w `Chess/` doszło tylko `GetType()`. Jeśli nowy test nie przechodzi, popraw test, nie grę.

---

### Task 2: Własne ustawienie w `Board`

**Files:**
- Create: `Chess/include/FigureSetup.h`
- Modify: `Chess/include/Board.h`, `Chess/source/Board.cpp`, `Chess/Chess.vcxproj`, `Chess/Chess.vcxproj.filters`
- Test: `Sample-Test1/test.cpp`

**Interfaces:**
- Consumes: `BoardSetupTest` z Zadania 1.
- Produces:

```cpp
struct FigureSetup { FigureType type; PlayerColor color; Pos pos; };

__declspec(dllexport) Board(std::array<ICellPtr, 64> cells, TexturesMap& textures);
__declspec(dllexport) Board(std::array<ICellPtr, 64> cells, TexturesMap& textures, std::vector<FigureSetup> setup);
```

W fixture: `Board CreateBoard(std::vector<FigureSetup> setup)`, które woła też `CreateFigures`, oraz `bool CanMove(Board& board, PlayerColor color, Pos from, Pos to)`, czyli `SetCurrentFigure(from, color)` i wynik `IsMovePossible(to)`.

- [ ] **Step 1:** Utwórz `FigureSetup.h` (dołącza `Helper.h`, `FigureType.h` i `interface/IBoard.h`), dodaj go jako `ClInclude` do `.vcxproj` i `.filters` obok `IMoveExecutor.h`. Zadeklaruj nowy konstruktor w `Board.h`, a w `Board.cpp` tymczasowo ignoruj `setup`, żeby testy się linkowały.

- [ ] **Step 2:** Dodaj testy:

- `CustomSetupHasOnlyGivenFigures`: biały król e1 `(4,7)`, biały hetman b6 `(1,2)`, czarny król a8 `(0,0)`. Białe mają 2 figury, czarne 1; `IsCellOccupied` daje `true` na tych polach i `false` na `(0,6)`.
- `PinnedRookMovesOnlyAlongPinLine`: biały król `(4,7)`, biała wieża `(4,6)`, czarna wieża `(4,0)`, czarny król `(0,0)`. Wieża może iść na `(4,3)` i `(4,0)`, nie może na `(3,6)`.
- `TakingRemovesFigureFromOpponent`: to samo ustawienie; po zaznaczeniu białej wieży i `MoveCurrentFiguresToNewCell(Pos(4,0), blackPlayer)` czarne mają 1 figurę, a pole `(4,0)` zajmują białe.
- `InvalidSetupThrows`: `EXPECT_THROW(..., std::exception)` przy samym tworzeniu `Board` dla: pustej listy; braku białego króla; braku czarnego króla; dwóch białych królów; dwóch figur na jednym polu; pozycji `(8,0)` i `(0,-1)`. W każdym przypadku reszta ustawienia jest poprawna.

- [ ] **Step 3:** Zbuduj i uruchom testy. Oczekiwane: 4 nowe testy nie przechodzą, 26 wcześniejszych przechodzi.

- [ ] **Step 4:** Zaimplementuj w `Board.cpp`:
  - `std::vector<FigureSetup> StandardSetup()` w anonimowej przestrzeni nazw, z pozycjami ze struktur `WhiteStartingIndex` i `BlackStartingIndex`. Konstruktor dwuargumentowy deleguje do trzyargumentowego.
  - `void ValidateSetup(const std::vector<FigureSetup>& setup)` w anonimowej przestrzeni nazw, wołane w konstruktorze. Rzuca `std::exception("...")` jak reszta kodu.
  - Pole `std::vector<FigureSetup> m_setup`.
  - `CreateFigures` tworzy figury jedną pętlą po `m_setup`, wstawia je do `m_figures[color]` i komórki oraz ustawia `m_whiteKing` / `m_blackKing`. Figury twórz na razie obecnymi konstruktorami.
  - Usuń `CreateWhite`, `CreateBlack` i struktury `...StartingIndex`.

- [ ] **Step 5:** Zbuduj i uruchom testy. Oczekiwane: 30 testów przechodzi, brak nowych ostrzeżeń.

---

### Task 3: Konstruktory figur z kolorem

**Files:**
- Modify: `Chess/include/figures/` i `Chess/source/figures/`: `Figure`, `Pawn`, `Rook`, `Knight`, `Bishop`, `Queen`, `King`; `Chess/source/Board.cpp`
- Test: `Sample-Test1/test.cpp`

**Interfaces:**
- Consumes: `CreateBoard`, `CanMove` i `FigureSetup` z Zadania 2.
- Produces:

```cpp
Figure(PlayerColor color, const std::string& name, const TexturesMap& textures, Pos pos); // name: "King", "Pawn", ...
King(PlayerColor color, const TexturesMap& textures, Pos pos); // tak samo pozostałe pięć
```

- [ ] **Step 1:** Dodaj testy. W każdym biały król stoi na `(7,7)`, a czarny na `(7,0)`:

- `WhitePawnInTheMiddleMovesUpByOne`: biały pion `(4,4)` może na `(4,3)`, nie może na `(4,5)` ani `(4,2)`.
- `BlackPawnInTheMiddleMovesDownByOne`: czarny pion `(4,3)` może na `(4,4)`, nie może na `(4,2)` ani `(4,5)`.
- `BlackPawnOnWhiteStartingRowMovesDown`: czarny pion `(4,6)` może na `(4,7)`, nie może na `(4,5)`.
- `WhitePawnOnStartingRowCanMoveByTwo`: biały pion `(4,6)` może na `(4,5)` i `(4,4)`.
- `WhitePawnOnLastRowHasNoMoves`: biały pion `(4,0)` nie może na `(4,1)`, a `CalculatePossibleMoves` z listami obu graczy jest puste.

- [ ] **Step 2:** Zbuduj i uruchom testy. Oczekiwane: nie przechodzą `WhitePawnInTheMiddleMovesUpByOne`, `BlackPawnOnWhiteStartingRowMovesDown` i `WhitePawnOnLastRowHasNoMoves`. Pozostałe dwa przechodzą już teraz i pilnują obecnego zachowania.

- [ ] **Step 3:** Zmień konstruktory:
  - `Figure` bierze teksturę przez `textures.at((color == PlayerColor::white ? "white" : "black") + name)`, a rozmiar z `size::cellSizeXPix` i `size::cellSizeYPix`. Kolor obrysu i `m_startingPos` bez zmian.
  - `Pawn::SetDirectionBasedOnStartingPos()` zastąp przez `SetDirection(PlayerColor color)`: biały ma kierunek `up` i `m_startingHeight = 6`, czarny `down` i `m_startingHeight = 1`.
  - Usuń stare konstruktory z `Size`. W `Board.cpp` usuń wybór tekstur i zmienną `Size`.

- [ ] **Step 4:** Zbuduj i uruchom testy. Oczekiwane: 35 testów przechodzi, brak nowych ostrzeżeń.

- [ ] **Step 5:** Uruchom grę z katalogu `ChessExe` (ścieżki tekstur są względne): `Start-Process .\x64\Debug\ChessExe.exe -WorkingDirectory .\ChessExe`. Sprawdź, że wszystkie figury mają właściwe tekstury i stoją na swoich miejscach, a e2-e4 i e7-e5 działają.

- [ ] **Step 6:** Przejrzyj `git diff --stat`: zmienione są tylko pliki z tego planu (`.claude/settings.json` był zmieniony wcześniej). Wypisz zmienione pliki i powody.
