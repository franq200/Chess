# Chess

Gra w szachy w C++, SFML do grafiki, GoogleTest do testów i mocki

## Zasady
- Nie zmieniaj więcej niż wymaga zadanie obecne
- SFML wolno używać tylko w: Window, Mouse, RectangleShape, Texture.
  Istniejące użycia w innych miejscach zostawiamy, dopóki nie dostaniesz zadania, żeby je usunąć.
- Nie commituj sam
- Jeśli polecenie jest niejednoznaczne pytaj zamiast zgadywać
- Po skończeniu zadania napisz krótko: które pliki zmieniłeś i dlaczego.


## Budowanie i Testy
- MSBuild znajdź przez vswhere (ścieżka do VS różni się między maszynami):
  `$msbuild = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -prerelease -requires Microsoft.Component.MSBuild -find "MSBuild\Current\Bin\MSBuild.exe"`
- Build: `& $msbuild Chess.sln /p:Configuration=Debug /p:Platform=x64`
- Testy: .\x64\Debug\Sample-Test1.exe
- Po każdej zmianie zbuduj projekt i uruchom testy

## Zależności
- Zależności zewnętrzne (SFML) deklaruje `vcpkg.json` w katalogu repo - vcpkg buduje je lokalnie
  pod kompilator danej maszyny. Nie trzymamy bibliotek w repo i nie instalujemy ich ręcznie.
- vcpkg jest częścią instalacji Visual Studio (komponent "vcpkg package manager"). Integrację
  z MSBuildem trzymają `Vcpkg.props` / `Vcpkg.targets` w katalogu repo, importowane przez
  wszystkie trzy projekty.
- Wersje są przypięte przez `builtin-baseline` + `overrides` w `vcpkg.json`, żeby każda maszyna
  dostała tę samą wersję. SFML jest przypięty do 2.6.2 - kod używa API SFML 2.x, a SFML 3 je złamał.
- GoogleTest/GoogleMock nadal idzie przez NuGet (`Sample-Test1/packages.config`).
- Pierwszy build na nowej maszynie buduje SFML ze źródeł (kilka minut). Żeby to przyspieszyć na
  kolejnej maszynie, można ustawić `VCPKG_BINARY_SOURCES` na wspólny katalog z cache.

## Superpowers
- Podczas wykonywania planu Superpowers możesz commitować tak, jak przewiduje skill, ale tylko na branchu
  zadania, nigdy na `main`. Poza tym nadal obowiązuje zasada „Nie commituj sam”.
- Nie twórz worktree. Pracuj na branchu zadania.
- Po każdym kroku planu pokaż diff, zatrzymaj się i czekaj na moje review.

## Log błędów
- Ścieżka: ai-log.md
- Dodajesz wpis tylko jeśli ci powiem
- Każdy wpis ma mieć datę, feature przy którym się pojawił, model AI który był używany, krótki opis błędu, Kategoria, Jak został wyłapany, Co zostało zmienione aby uniknąć podobnych błędów w przyszłości