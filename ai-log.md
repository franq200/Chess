# Log błędów AI

## RRRR-MM-DD - nazwa zadania
- Model: 
- Błąd: 
- Kategoria: 
- Jak znaleziony: 
- Co zmieniłem: 

## 2026-12-31 - przygotowanie testów zasad gry (ustawienie figur)
- Model: Claude Opus 5.6
- Błąd: AI zaproponowało eksport konstruktorów figur i `GetDestinationPos` z DLL tylko na potrzeby testów. Pominęło prostsze rozwiązanie: przekazanie ustawienia do `Board`. Nie zauważyło też od razu, że pion ustala kierunek po pozycji, więc testy z dowolnym ustawieniem dawałyby złe wyniki.
- Kategoria: projekt / architektura
- Jak znaleziony: użytkownik zakwestionował pomysł („czy to nie za sztuczne?”) przed zmianą kodu
- Co zmieniłem: ustawienie figur jako dane, projekt i plan przed kodem, review po każdym kroku (zasady w `CLAUDE.md`). Przed udostępnieniem wnętrza biblioteki dla testów najpierw sprawdzić, czy da się testować przez publiczne metody.
