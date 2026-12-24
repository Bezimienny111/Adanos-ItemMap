# Adanos ItemMap

Wymagane są **Adanos Core 0.1.3** z API 1 i Adanos 1.3.1 (1e5bb572) na Windows x64. ReShade instalujesz raz z Core. Pozostałe moduły są opcjonalne.

## Instalacja i obsługa

Przy zamkniętej grze rozpakuj wydanie ZIP obok `adanos.exe`. Sprawdź obecność `AdanosPlugins\ItemMap.dll`. Ustawienia otworzysz klawiszem **F6**. Zmiany trafiają do `ItemMap.ini` obok pliku gry. Wzór `.ini.example` można zostawić bez zmian.

Domyślnie **F7** otwiera i zamyka mapę świata. W **F6 → ItemMapa → Skrót otwierania mapy** kliknij wiersz lub wybierz go i naciśnij Enter. Naciśnij nowy klawisz, opcjonalnie z Ctrl, Shift lub Alt. Esc anuluje przypisywanie. Zajęty skrót przyspieszenia czasu i klawisze sterowania menu są zarezerwowane. Aby przywrócić ustawienie domyślne, przypisz F7 lub ustaw `MapShortcut=118` w sekcji `[Main]` pliku `ItemMap.ini`.

Kliknij kategorię, przeciągnij mapę LPM i użyj kółka do przybliżania. Najedź na znacznik, aby odczytać nazwę. PPM ustawia cel, Delete go usuwa. **Esc** zamyka mapę.

Po pierwszej instalacji i zmianie modów uruchom `Prepare-Index.cmd` z Core. Jeśli wcześniej korzystałeś z Locatora, mapa przejmie z jego INI brakujące ustawienia. Zmiany w F6 zapisuje oddzielnie.

Mapa pokazuje pulpity alchemii, kowalstwa i pradawnej wiedzy oraz stałe tablice pradawnej wiedzy. Pomija zwykłe pulpity, kroniki i tablice bez premii, także w widoku wszystkich przedmiotów. Przy otwarciu mapa sprawdza oznaczenia użycia oraz listę wykorzystanych punktów w grze. Jeśli nie uda się dopasować wpisu gry do pozycji z indeksu świata, marker z premią może pozostać po przeczytaniu.

Aby wyłączyć wtyczkę, po zamknięciu gry dodaj końcówkę `.off` do nazwy DLL. W razie problemów sprawdź wpis ItemMap w `AdanosPlugins.log`.

## Budowanie

Pobierz SDK z wydania Core 0.1.3 albo umieść repozytorium Adanos-Core obok tego projektu. W PowerShell uruchom `.\build.ps1` lub `.\release.ps1`. Jeżeli używasz rozpakowanego SDK, dodaj `-Sdk 'ścieżka\sdk'`. Wymagany jest MSVC 2022 x64 z Windows SDK. Paczka trafia do `dist`.
