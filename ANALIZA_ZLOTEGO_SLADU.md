# Złoty ślad do celu w Adanosie

**Aktualizacja 0.1.6.** Wtyczka zachowuje połączenia Detour przy wejściach, jeśli są dwukierunkowe, mają do 3,25 m długości i pokonują wysokość do progu profilu postaci. Na lokalnej siatce `navmesh-a34aa0f0…` takie warunki spełnia 307 z 377 połączeń specjalnych. Test w Ardei prowadzi od A do punktu (−25,66, −1,75, −3,506) przez oba końce przejścia między kaflami 152 i 151. Poprzednio ten przypadek dawał pustą trasę. Test obejmuje również drogę powrotną. Zamknięcie drzwi w grze może uniemożliwić przejście.

**Aktualizacja 0.1.5 z Core 0.1.17.** Ślad ma punkty co 32 cm na odcinku do 18 m. Pozycja gracza jest rzutowana na odcinek trasy. Widoczność sprawdzamy po odrzuceniu budynków poza obszarem obejmującym kamerę i ślad. W DX12 Core oblicza położenia ekranowe oraz jasność przy prezentacji klatki i rysuje wszystkie punkty jednym wywołaniem. Nakładka okienkowa używa tego samego rozkładu punktów. Przełącznik w F6 pozostał bez zmian.

**Wdrożenie 0.1.4 z Core 0.1.14.** Navigation.h odczytuje siatkę profilu 1,90 m z promieniem 35 cm. Trail.h oblicza trasę w tle, a GoldenTrail.h rysuje jej początek na HUD. Testy poza grą potwierdziły wczytanie 11 261 kafli, przejścia między kaflami w obie strony i rozdzielenie wysokości przy tym samym X/Z. Widoczność w grze i dynamiczne przeszkody wymagają sprawdzenia. Poniżej pierwotna analiza.

**Rekomendacja** — rozszerzyć cel ItemMap o prowadzenie po siatce nawigacji zapisanej przez Adanosa. Najpierw potwierdzić trasę przez granicę dwóch kafli oraz właściwe piętro. Następnie rysować w świecie tylko pierwsze kilkanaście metrów drogi. Obecny znacznik i strzałka pozostają dostępne przy braku wiarygodnej trasy.

Analiza lokalna z 26.12.2026 dla Adanosa 1.3.1 (1e5bb572), Core 0.1.12 i ItemMap 0.1.3. Sprawdzono kod wtyczek, dane w katalogu gry i połączenia w obrębie jednego kafla. Bez uruchamiania gry i bez zmian w instalacji.

## Próba w Ardei

![Przykład obejścia na fragmencie siatki Adanosa](ARDEA_TRASA.svg)

Wybrano przykładowe punkty na kaflu (152, 100, warstwa 0) w pobliżu miejsca używanego w teście terenu Core. A i B to środki wielokątów, a nie odczyt bieżącego położenia bohatera. Współrzędne X/Y/Z w metrach wynoszą odpowiednio (−0,687, −1,698, −2,652) i (−11,021, −1,698, −11,719). Spośród 99 próbek wnętrza odcinka A–B aż 23 wypadają poza rzutem wielokątów tego kafla na X/Z. Sam brak pokrycia nie mówi, jaki obiekt powoduje przeszkodę.

Wyszukiwanie po sąsiedztwie z kosztem odległości między środkami dało ciąg lokalnych indeksów liczonych od zera `96 → 98 → 97 → 57 → 67 → 89 → 88 → 86 → 118 → 114 → 116 → 76 → 84 → 73`. Każda kolejna para ma wspólną krawędź. Na rysunku złota linia łączy środki tych krawędzi. To ilustracja przebiegu, przed skróceniem zakrętów. Nie potwierdzono jeszcze przejścia bohatera ani połączeń między kaflami.

## Skąd wziąć trasę

Lokalny katalog `D:\Steam\steamapps\common\Gothic 3\Adanos\cache\navmesh` zawiera dwa pliki `navmesh-*.bin`. W `THIRD_PARTY_NOTICES.txt` silnik wymienia Recast i Detour 1.6.0. W obu plikach sprawdzono kolejne rekordy aż do końca, sygnatury i profile. Nazwy i liczby opisują tę instalację.

| Początek nazwy | Kafle | Wielokąty łącznie | Wysokość / promień / krok w m |
|---|---:|---:|---|
| `navmesh-a34aa0f0…` | 11 261 | 465 171 | 1,90 / 0,35 / 0,65 |
| `navmesh-d23c6ebc…` | 22 904 | 229 660 | 3,40 / 1,60 / 0,65 |

Pierwszy profil jest kandydatem dla postaci ludzkiej. To wniosek z wymiarów, do sprawdzenia na schodach i przy wąskiej bramie. Jego 377 specjalnych połączeń wymaga osobnego rozpoznania. Na początek pominąć je, dopóki nie znamy warunków przejścia. Nie zakładać, że dowolny skok jest wykonalny. Plik `reach-*.bin` ma inny format i nie był potrzebny do tej próby.

**Zaobserwowany układ** — nagłówek `G3NAVMSH`, wersja 5, 64 znaki skrótu przy przesunięciu 12, następnie od 76 sześć liczb float granic świata, od 100 trzy współrzędne początku siatki i dwie szerokości 25,6 m, od 120 dwa limity i liczba kafli (uint32). Od 132 kolejne rekordy z rozmiarem uint32 i zawartością zaczynającą się od `VAND`, wersja 7. Liczby zapisano w kolejności little-endian. Dla całego mniejszego profilu rozmiary odpowiadają nagłówkowi kafla 100 B, wielokątom 32 B i łączom 16 B. Zestaw limitów 37 635 kafli i 1 048 576 wielokątów na kafel oraz rozmiar łącza wskazują na wariant Detour z opcją `DT_POLYREF64`. Zgodność potwierdzi dopiero próba wczytania i zapytania.

Czytać tylko lokalną kopię cache gracza w trybie do odczytu. Nie wybierać po stałej nazwie, rozmiarze ani dacie. Sprawdzać wersję, profil, zakresy, rozmiary i spójność z aktywnym światem. Sprawdzić generację cache po zmianie modów. Jeżeli kilka siatek pasuje i nie umiemy wskazać aktywnej, zostawić strzałkę. Nie dołączać danych gry do ZIP.

## Plan wdrożenia

1. **Test poza grą.** Użyć zgodnego Detour 1.6.0 z zachowaniem jego licencji. Wczytywać kafle do własnej, zapisywalnej pamięci, ponieważ łączenie kafli zmienia zawartość buforów. Przed przekazaniem danych sprawdzić rozmiary wszystkich sekcji i indeksy. Nie ufać nieograniczonym rozmiarom z nagłówka. Sprawdzić `addTile` i przejście na sąsiedni kafel w obie strony. Zmierzyć czas oraz RAM dla siatki o rozmiarze około 99 MiB na dysku. Wczytywać dopiero po włączeniu prowadzenia, poza wątkiem rysowania.
2. **Wybór punktów.** [ItemMap.h](ItemMap.h) zapisuje po PPM `ui.target`. Dla pustego punktu [Runtime.h](../Adanos-Core/Runtime.h) dopiero po rysowaniu wywołuje `terrain.place`. Planować po tej operacji, od `reader.player`. Użyć `findNearestPoly` z niewielką tolerancją wysokości. Dla przedmiotu na stole znaleźć miejsce podejścia obok, zachowując znacznik dokładnie na przedmiocie. [MapTerrain.h](../Adanos-Core/MapTerrain.h) zwraca najwyższą powierzchnię, więc kliknięcie pustego miejsca nad grotą oznacza powierzchnię. Dla punktu o znanej wysokości brać pod uwagę poziom i połączenie z graczem. Potwierdzić zgodność osi na trzech punktach kontrolnych, zanim dodamy jakiekolwiek przesunięcie.
3. **Droga.** Zapytanie `findPath` wyznacza korytarz. Sprawdzić status częściowej ścieżki, brak miejsca w buforze i zgodność ostatniego wielokąta z celem. Użyć `findStraightPath` do skrócenia zakrętów wewnątrz korytarza. Wysokość próbek liczyć na właściwym wielokącie przez `getPolyHeight`. Wyłączyć cięcie przez ściany, urwiska i inne piętra. Nie odczytywać archiwów terenu na każdą cząstkę. Przy braku drogi pozostawić standardowy wskaźnik. Drzwi i blokady fabularne mogą nie występować w statycznej siatce.
4. **Czas życia.** Planer powiązać z sesją w Core. Przy zmianie celu, Delete, zmianie świata lub wyładowaniu wtyczki anulować pracę i odrzucić spóźnione odpowiedzi. Przekazywać jedynie kopie pozycji i wynikową listę punktów. Odświeżać po zmianie celu i zejściu z drogi o kilka metrów, a na bieżąco skracać początek trasy. W [Controls.h](../Adanos-Core/sdk/Controls.h) `Waypoint::distance` używa tylko X/Z. [Runtime.h](../Adanos-Core/Runtime.h) usuwa cel poniżej 3 m. Dla aktywnej trasy wymagać również osiągnięcia końcowego fragmentu na właściwej wysokości, aby nie zgubić celu pod mostem.
5. **Efekt.** W [Hud::drawMap](ItemMap.h) przed `waypoint` wyświetlać od ok. 1 m przed bohaterem do 15–20 m dalej za pomocą `camera->project`. Nanieść półprzezroczyste plamki bursztynowego dymu 10–25 cm nad ziemią i kilka jaśniejszych drobin poruszających się w stronę celu. Wygaszać przy końcach, łagodnie unosić, zmniejszać z odległością. Cząstki oprzeć o stałe odległości wzdłuż drogi i czas, by nie migotały przy różnych FPS. Użyć kilku gotowych wariantów plamki GDI+, połączyć ich granice przez `UnionRect` i sprawdzić usuwanie poprzedniej klatki. Bez efektu podczas F6/F7. W F6 → ItemMapa dodać przełącznik „Złoty ślad” w `mapOptions` i zapisać ustawienie w `ItemMap.ini`.
6. **SDK.** [Frame w Hud.h](../Adanos-Core/sdk/Hud.h) nie udostępnia trasy. Udostępnić wynik wersjonowanym dodatkiem do interfejsu Core, sprawdzić zgodność starszej DLL i instalację samej ItemMap bez VobLocatora. Nie zmieniać bezwarunkowo układu struktur współdzielonych przez obecne wtyczki.

## Widoczność i odbiór

Oba wyjścia HUD korzystają ze wspólnego obrazu GDI+. [GpuHud.h](../Adanos-Core/GpuHud.h) nakłada go w DX12. Awaryjne okno Windows może wyświetlić ten sam efekt. Żaden tor nie zapewnia w tym miejscu testu głębi świata. Do ukrywania za budynkami można użyć `scenery.blocked` jak w [VobLocator.h](../Adanos-VobLocator/VobLocator.h). Obecnie Runtime wczytuje te dane warunkowo przy aktywnym Locatorze, trzeba uwzględnić też samą ItemMap. Widoczność za wzgórzem wymaga dodatkowego sprawdzenia przecięcia promienia kamery z terenem lub dostępu do głębi. Nie prowadzić wzroku przez ścianę przy niepewnym wyniku. Prawdziwy dym z cząsteczek silnika wymaga osobnego punktu integracji.

Do odbioru sprawdzić kolejno trasę w Ardei, przejście przez bramę, zmianę kafla, serpentynę na zboczu, dwa poziomy mostu, grotę, niedostępny cel, zamknięte drzwi i teleport. Następnie brak lub uszkodzenie cache, zmianę zapisu, ponowne PPM podczas obliczeń, Delete i wyłączenie efektu. Porównać koszt klatki oraz widoczność w DX12, w trybie awaryjnym, w OBS i przy generowaniu klatek. Wydanie testowe uzależnić od poprawnego przejścia przez granicę kafli i właściwego poziomu trasy.