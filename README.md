# Adanos ItemMap 0.1.9

[Polski](#polski) · [English](#english)

## Polski

[**← Wróć do centrum pobierania**](https://github.com/Bezimienny111/Adanos-Core/blob/main/DOWNLOADS.md#polski)

[**🐞 Zgłoś błąd na Discordzie**](https://discord.gg/hP2g4MQS5T) · Podaj nazwę wtyczki i numery wersji gry, Core oraz wtyczki. Opisz, jak odtworzyć problem.

W **F6** kliknij **Auto**, **PL** lub **EN** w nagłówku dowolnej zakładki. Core 0.1.21 od razu zmieni język wtyczek i zapisze wybór w `AdanosCore.ini`. Tryb Auto korzysta z języka tekstów gry.

ItemMap 0.1.9 korzysta z **Adanos Core 0.1.21** z API 1 i Adanosa 1.3.1 (1e5bb572) na Windows x64. ReShade instalujesz raz z Core. Pozostałe moduły są opcjonalne.

## Instalacja i obsługa

Przy zamkniętej grze rozpakuj wydanie ZIP obok `adanos.exe`. Sprawdź obecność `AdanosPlugins\ItemMap.dll`. Ustawienia otworzysz klawiszem **F6**. Zmiany trafiają do `ItemMap.ini` obok pliku gry. Wzór `.ini.example` można zostawić bez zmian.

Domyślnie **F7** otwiera i zamyka mapę świata. W **F6 → ItemMapa → Skrót otwierania mapy** kliknij wiersz lub wybierz go i naciśnij Enter. Naciśnij nowy klawisz, opcjonalnie z Ctrl, Shift lub Alt. Esc anuluje przypisywanie. Zajęty skrót przyspieszenia czasu i klawisze sterowania menu są zarezerwowane. Aby przywrócić ustawienie domyślne, przypisz F7 lub ustaw `MapShortcut=118` w sekcji `[Main]` pliku `ItemMap.ini`.

Kliknij kategorię, przeciągnij mapę LPM i użyj kółka do przybliżania. Najedź na znacznik, aby odczytać nazwę. PPM ustawia cel, Delete go usuwa. **Esc** zamyka mapę.

Po zamknięciu mapy złota strzałka przy krawędzi ekranu wskazuje kierunek do celu poza kadrem. Obok niej widać odległość. Strzałka u dołu oznacza cel za plecami. Gdy cel znajdzie się w kadrze, zobaczysz znacznik w świecie.

W **F6 → ItemMapa** przyciski − i + lub kółko myszy zmieniają trzy ustawienia. Wartości zapisują się w sekcji `[Main]` pliku `ItemMap.ini`.

| Ustawienie | Zakres | Domyślnie | Klucz |
|---|---|---|---|
| Rozmiar ikon mapy | 10–72 px | 24 px | `IconSize` |
| Rozmiar punktów śladu | 50–250% | 100% | `TrailSize` |
| Długość śladu | 6–36 m | 18 m | `TrailLength` |

Zmiana rozmiaru ikon na mapie skaluje również kropki i obszar wyboru celu. Przy dużych ikonach więcej przedmiotów może znaleźć się pod jednym znacznikiem. Przybliż mapę kółkiem, żeby je rozdzielić. VobLocator zachowuje własny rozmiar ikon.

**Złoty ślad do celu** jest domyślnie włączony. Po wskazaniu celu PPM zamknij mapę. Domyślnie złote punkty wyznaczają najbliższe 18 m trasy. Delikatna fala światła przesuwa się w stronę celu. W DX12 Core dopasowuje ślad do kamery przy każdej prezentacji klatki. Działa to również przy ukrytych ikonach VobLocator. Po zejściu z niej o ponad 2 m wtyczka przeliczy drogę w tle. Aby zostawić samą strzałkę i znacznik, wyłącz **F6 → ItemMapa → Złoty ślad do celu** lub ustaw `GoldenTrail=0` w `[Main]` pliku `ItemMap.ini`.

Trasa pochodzi z lokalnej siatki Adanosa w `cache/navmesh`. Od wersji 0.1.6 trasa może przechodzić przez krótkie dwukierunkowe połączenia przy wejściach. Limit długości wynosi 3,25 m, a dopuszczalną różnicę wysokości określa profil postaci na siatce (0,65 m). Zamknięte drzwi i zmiany w świecie mogą blokować trasę. Efekt rysuje HUD, więc część śladu może być widoczna przez wzniesienia. Gdy brakuje jednoznacznej siatki lub pełnej drogi, zostaje zwykły wskaźnik. W `AdanosPlugins.log` szukaj wpisów `GoldenTrail`. Wartość `samples=0` oznacza brak pełnej trasy. Przy takim wpisie `from` i `goal` wskazują współrzędne gracza i celu w metrach, w kolejności X, Y, Z.

Mapa korzysta z archiwów gry i działa bez VobLocatora, Pythona, `VobLocator.dat` oraz mapy w ekwipunku. Po zmianie modów uruchom grę ponownie. Jeśli wcześniej korzystałeś z Locatora, mapa przejmie z jego INI brakujące ustawienia. Zmiany w F6 zapisuje oddzielnie.

Gdy brakuje obrazu mapy lub bohater znajduje się poza jej granicami, widok przełącza się na siatkę dopasowaną do bohatera i obiektów świata. Liczba metrów w lewym górnym rogu oznacza szerokość jednego pola. Północ jest u góry. Filtry, przybliżanie, przeciąganie i wybór celu działają tak samo w obu widokach.

PPM na obiekcie wskazuje jego rzeczywistą pozycję. PPM na pustym miejscu wybiera najwyższą powierzchnię terenu, więc w jaskini cel może pojawić się nad nią. Gdy brakuje danych terenu, cel przyjmuje wysokość bohatera lub kamery.

Mapa pokazuje pulpity alchemii, kowalstwa i pradawnej wiedzy oraz stałe tablice pradawnej wiedzy. Pomija zwykłe pulpity, kroniki i tablice bez premii, także w widoku wszystkich przedmiotów. Przy otwarciu mapa sprawdza oznaczenia użycia oraz listę wykorzystanych punktów w grze. Jeśli nie uda się dopasować wpisu gry do pozycji z indeksu świata, marker z premią może pozostać po przeczytaniu.

Aby wyłączyć wtyczkę, po zamknięciu gry dodaj końcówkę `.off` do nazwy DLL. W razie problemów sprawdź wpis ItemMap w `AdanosPlugins.log`.

## Budowanie

Pobierz SDK z wydania Core 0.1.21 albo umieść repozytorium Adanos-Core obok tego projektu. W PowerShell uruchom `.\build.ps1` lub `.\release.ps1`. Jeżeli używasz rozpakowanego SDK, dodaj `-Sdk 'ścieżka\sdk'`. Wymagany jest MSVC 2022 x64 z Windows SDK. Paczka trafia do `dist`.

Pierwsza kompilacja pobiera źródła Detour z RecastNavigation 1.6.0, sprawdza SHA-256 i dołącza bibliotekę statycznie. Zobacz [licencję Detour](third_party/Detour-LICENSE.txt). Użytkownik gry nie musi instalować dodatkowej biblioteki. Polecenie `.\build.ps1 -GameRoot 'D:\Steam\steamapps\common\Gothic 3\Adanos'` dodatkowo sprawdza trasy na danych lokalnych bez uruchamiania gry.

[**← Wróć do centrum pobierania**](https://github.com/Bezimienny111/Adanos-Core/blob/main/DOWNLOADS.md#polski)

## English

[**← Back to the download center**](https://github.com/Bezimienny111/Adanos-Core/blob/main/DOWNLOADS.md#english)

[**🐞 Report a bug on Discord**](https://discord.gg/hP2g4MQS5T) · Include your Adanos and Core versions, the plugin name and version, and steps to reproduce the issue.

Close the game. Install [Adanos Core 0.1.23](https://github.com/Bezimienny111/Adanos-Core) with compatible ReShade on Adanos 1.3.1 (1e5bb572), Windows x64. Keep any existing ReShade files. Place `AdanosPlugins/ItemMap.dll` in the folder containing `adanos.exe` and start the game normally. F6 saves changes to `ItemMap.ini` beside the executable.

In **F6**, click **Auto**, **PL** or **EN** at the top of any tab. Core switches the plugin language immediately and saves your choice in `AdanosCore.ini`. Auto follows the game text language.

Press **F7** to open or close the world map. Change the hotkey under **F6 → ItemMap → Map hotkey**. Select a category, drag with the left mouse button to pan and use the wheel to zoom. Hover over a marker to see its name. Right-click to set a destination, press **Delete** to clear it and **Esc** to close the map.

**Golden trail to target** draws the next stretch of your route in the world. In F6 you can adjust the map icon size (10–72 px, default 24), trail dot size (50–250%, default 100%) and trail length (6–36 m, default 18 m). The trail works independently of VobLocator.

The map uses the game archives. If the map image is unavailable or you move beyond its bounds, a north-up grid replaces it. An object marker uses the object's actual elevation. An empty spot may select the terrain above a cave. Restart after changing mods.

To disable the plugin, close the game and append `.off` to the DLL name. For a source build, place the Adanos-Core repository beside this project and run `.\build.ps1` with Visual Studio 2022 x64 C++ tools and the Windows SDK installed.

[**← Back to the download center**](https://github.com/Bezimienny111/Adanos-Core/blob/main/DOWNLOADS.md#english)

## Licencja / License

Własny kod projektu udostępniamy na [Mozilla Public License 2.0](https://github.com/Bezimienny111/Adanos-ItemMap/blob/main/LICENSE). [Kod źródłowy](https://github.com/Bezimienny111/Adanos-ItemMap) jest dostępny na GitHubie. Wybierz tag zgodny z numerem wydania.

Original project code is licensed under the [Mozilla Public License 2.0](https://github.com/Bezimienny111/Adanos-ItemMap/blob/main/LICENSE). Get the [source code](https://github.com/Bezimienny111/Adanos-ItemMap) from the tag matching your release.

Zależności zachowują własne licencje. / Third-party components retain their own licenses.

- Detour (RecastNavigation 1.6.0) · [Zlib](https://github.com/Bezimienny111/Adanos-ItemMap/blob/main/third_party/Detour-LICENSE.txt) · Copyright 2009 Mikko Mononen
