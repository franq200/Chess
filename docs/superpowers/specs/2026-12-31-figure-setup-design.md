# Ustawienie figur i konstruktory z kolorem

## Cel
Umożliwić rozpoczęcie gry na `Board` z dowolnego ustawienia figur, żeby dało się testować
zasady (związanie, mat, pat), oraz uprościć tworzenie figur. Zwykła gra ma działać tak jak dziś.

## Poza zakresem
- Naprawa pata, podświetlania i innych błędów z `TODO.md`.
- Roszada, bicie w przelocie, promocja.
- Zmiana `operator==` figur i podwójnej listy figur w `Board` i `Player`.
- Eksportowanie konstruktorów figur z DLL.

## Podejścia
- **A. Figura pobiera teksturę globalnie, pozycja opcjonalna.** Najkrótsze wywołanie, ale wymaga
  globalnych tekstur, a pozycja domyślna nie ma sensu dla figur występujących wielokrotnie.
- **B. Figura dostaje kolor i mapę tekstur, domyślne ustawienie jest w `Board`. WYBRANE**
  przez Franciszka: jednakowe konstruktory, brak globalnych danych, testy nadal używają `TextureMock`.
- **C. Kolor tylko w `Pawn`.** Najmniej zmian, ale figury mają różne konstruktory, a `Board`
  nadal zna nazwy tekstur.

## Projekt

### Figury
Każda z sześciu figur ma konstruktor:

```cpp
King(PlayerColor color, const TexturesMap& textures, Pos pos);
```

- Figura sama wybiera teksturę, np. `whiteKing`, przez `textures.at(...)`.
- Parametr `Size` znika: rozmiar zawsze jest równy rozmiarowi pola.
- Kierunek i rząd startowy piona wynikają z koloru: biały idzie w górę z rzędu `y == 6`,
  czarny w dół z rzędu `y == 1`. Ruch o 2 pola jest możliwy tylko z rzędu startowego.

### Rodzaj figury
`IFigure` ma metodę `virtual FigureType GetType() const = 0;`, a każda figura zwraca swój rodzaj.
`FigureType` jest w osobnym pliku `Chess/include/FigureType.h`. `IsKing()`, `IsRook()` i `IsPawn()` zostają.

### Ustawienie
Nowy plik `Chess/include/FigureSetup.h`:

```cpp
struct FigureSetup
{
	FigureType type;
	PlayerColor color;
	Pos pos;
};
```

### Board
- `Board(cells, textures)` używa standardowego ustawienia.
- `Board(cells, textures, setup)` używa podanego `std::vector<FigureSetup>`.
- `CreateFigures` przechodzi jedną pętlą po ustawieniu; zastępuje to `CreateWhite` i `CreateBlack`.
- `IBoard`, `Gameplay`, `main()` i mocki pozostają bez zmian.

### Błędne ustawienie (propozycja Claude)
Konstruktor `Board` rzuca wyjątek, gdy któryś kolor nie ma dokładnie jednego króla, dwie figury
stoją na tym samym polu albo pozycja jest poza planszą. Bez tego brak króla kończyłby się crashem.

## Testy
1. Przed zmianą kodu gry: test standardowego ustawienia (po 16 figur, właściwe rodzaje na
   właściwych polach). Musi przejść na obecnym kodzie i po zmianie.
2. Własne ustawienie: na planszy są tylko podane figury, na podanych polach.
3. Biały pion ustawiony na e4 może iść na e5, a nie może na e3 ani e6; czarny pion na e5 odwrotnie.
4. Każdy rodzaj błędnego ustawienia rzuca wyjątek.

Po zmianach: build, wszystkie testy i ręczne sprawdzenie, że gra startuje i wygląda jak wcześniej.

## Pliki
- `Chess/include/FigureType.h` i `Chess/include/FigureSetup.h` (nowe, dodane do `Chess.vcxproj` i `.filters`)
- `Board.h`, `Board.cpp`
- `Figure`, `Pawn`, `Rook`, `Knight`, `Bishop`, `Queen`, `King`: pliki `.h` i `.cpp`
- `Chess/include/interface/IFigure.h`
- `Sample-Test1/test.cpp`, `Sample-Test1/FigureMock.h`
