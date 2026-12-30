# Do zrobienia

## Błędy

- [x] Crash na krawędzi okna: `Mouse::IsMouseInWindow` (`Chess/source/Mouse.cpp`) dopuszcza pozycję równą rozmiarowi okna (1000 px), co daje komórkę 8 i wyjątek w `Board::IsCellOccupied`.
- [x] Zamykanie okna przez X: `Game::Update` (`Chess/source/Game.cpp`) obsługuje zdarzenia tylko, gdy kursor jest nad planszą.
- [ ] Pętla gry nie ma limitu klatek (`Game::Update`, `Chess/source/Game.cpp`), więc cały czas obciąża procesor.
- [ ] Brak wykrywania pata: `Player::IsAnyMovePossible` (`Chess/source/Player.cpp`) poza szachem nie odrzuca ruchów odsłaniających króla.
- [ ] Złe podświetlanie bić: warunek w `Board::HighlightMoves` (`Chess/source/Board.cpp`) jest odwrócony i porównuje tylko `x`.
- [ ] Skok figury przy przeciąganiu: `Gameplay::TryMoveAndSetCurrentFigure` (`Chess/source/Gameplay.cpp`) woła `Animate` przed zmianą zaznaczonej figury, więc nowa figura dostaje przesunięcie poprzedniej. Objaw (potwierdzony w grze): po zaznaczeniu jednej figury i przeciągnięciu drugiej ta druga przeskakuje w miejsce pierwszej, zamiast trzymać się kursora.

## Brakujące zasady

- [ ] Roszada. `Board::IsShortCastlePossible` (`Chess/source/Board.cpp`) nie zwraca wartości na końcu funkcji (warning C4715) — dokończyć przy implementacji roszady.
- [ ] Bicie w przelocie.
- [ ] Promocja piona (`Pawn::IsPromotion` istnieje, ale nic go nie wywołuje).

## Testy i repo

- [ ] Testy ruchów figur, szacha, mata i pata.
- [ ] Uruchamianie testów w CI (`.github/workflows/msbuild.yml` teraz tylko buduje).
