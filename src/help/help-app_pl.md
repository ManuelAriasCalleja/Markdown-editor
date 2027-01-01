# Podręcznik użytkownika

**md-editor** to wizualny (WYSIWYG) edytor Markdown: piszesz i formatujesz na już
wyrenderowanym tekście, bez oglądania kodu. Przy zapisie dokument jest z powrotem
serializowany do czystego Markdown.

## Spis treści

- [Otwieranie i zapisywanie](#otwieranie-i-zapisywanie)
- [Formatowanie tekstu](#formatowanie-tekstu)
- [Nagłówki, listy i bloki](#nagłowki-listy-i-bloki)
- [Przekształcanie tekstu i schowek](#przekształcanie-tekstu-i-schowek)
- [Odnośniki i obrazy](#odnosniki-i-obrazy)
- [Przypisy](#przypisy)
- [Wyróżnienia, symbole i skróty tekstowe](#wyroznienia-symbole-i-skroty-tekstowe)
- [Snippety (fragmenty wielokrotnego użytku)](#snippety-fragmenty-wielokrotnego-uzytku)
- [Tabele](#tabele)
- [Wzory matematyczne](#wzory-matematyczne)
- [Diagramy](#diagramy)
- [Sprawdzanie pisowni](#sprawdzanie-pisowni)
- [Znajdź i zamień](#znajdz-i-zamien)
- [Struktura dokumentu](#struktura-dokumentu)
- [Statystyki dokumentu](#statystyki-dokumentu)
- [Tryb bez rozpraszania](#tryb-bez-rozpraszania)
- [Tryb skupienia](#tryb-skupienia)
- [Widok kodu](#widok-kodu)
- [Eksport i drukowanie](#eksport-i-drukowanie)
- [Motywy i wygląd](#motywy-i-wyglad)
- [Automatyczne odzyskiwanie](#automatyczne-odzyskiwanie)
- [Dostępność](#dostepnosc)
- [Skróty](#skroty)

## Otwieranie i zapisywanie

- **Plik → Nowy** (Ctrl+N) tworzy pusty dokument w nowej karcie.
- **Plik → Nowy z szablonu** tworzy dokument na podstawie szkieletu gotowego do
  wypełnienia. Szablony są pogrupowane według kategorii (Osobiste, Programowanie,
  Nauczanie, Firma, Pisanie…).
- **Zapisz jako szablon…** zapisuje bieżący dokument jako własny szablon (z nazwą i
  kategorią); pojawia się w powyższym menu obok wbudowanych. **Zarządzaj szablonami…**
  (na dole tego menu) pozwala je edytować lub usuwać.
- **Plik → Otwórz…** (Ctrl+O) otwiera istniejący `.md`. Aplikacja zapamiętuje
  ostatnio otwarte w **Plik → Otwórz ostatnie**.
- **Plik → Importuj** otwiera dokument z innego formatu, konwertując go na Markdown w
  nowej karcie bez tytułu (oryginał pozostaje nienaruszony): **Z pliku HTML…** (strona
  internetowa), **Z pliku EPUB…** (książka; rozdziały są czytane po kolei) oraz **Inne formaty
  (Pandoc)…** (DOCX, ODT, RTF, LaTeX, reStructuredText…, jeśli Pandoc jest zainstalowany).
  Działa najlepiej z prostą treścią; uwzględnia zadeklarowany zestaw znaków.
- **Zapisz** (Ctrl+S) i **Zapisz jako…** (Ctrl+Shift+S) zapisują dokument w UTF-8.
  **Otwórz folder dokumentu** otwiera folder dokumentu w menedżerze plików.
- **Przywróć do zapisanej wersji** odrzuca niezapisane zmiany i przeładowuje plik
  z dysku (pyta o potwierdzenie). Dostępne tylko, gdy dokument ma plik i oczekujące
  zmiany.
- Jeśli plik zmieni się poza edytorem, aplikacja to wykryje i — jeśli nie masz
  niezapisanych zmian — przeładuje go; jeśli masz, zapyta, co zrobić.
- **Zwykły tekst**: pliki `.txt` (UTF-8 lub ASCII) otwierają się w edytorze tekstu o stałej
  szerokości znaków i są zapisywane **bez zmian**, bez interpretowania czegokolwiek jako
  Markdown: zachowywane są spacje, końce wierszy i ich rodzaj (Windows lub Unix).
  Formatowanie, konspekt i widoki Markdown nie są w nich dostępne. Aby zamienić taki plik
  na Markdown, zapisz go z rozszerzeniem `.md`. **Plik → Nowy zwykły tekst** tworzy
  nowy. Pliki z innymi rozszerzeniami (kod, konfiguracja…) otwierają się tak samo, ale bez
  sprawdzania pisowni.
  Jeśli stary plik `.txt` lub `.md` nie jest w UTF-8, program to wyjaśnia i proponuje
  konwersję, pokazując najpierw wynik; plik nie zmienia się, dopóki go nie zapiszesz.
- **Strony HTML**: pliki `.html` i `.htm` edytuje się jako kolorowany kod, a obok widać
  podgląd odświeżany podczas pisania (**Widok → Widok podzielony** ukrywa go lub pokazuje).
  Podgląd jest uproszczony: podstawowy HTML i CSS, bez JavaScriptu i treści z Internetu.
  **Otwórz w przeglądarce** pokazuje prawdziwą, zapisaną stronę. Eksport i druk dają stronę,
  a nie jej kod.
- **Dane i konfiguracja**: pliki `.json`, `.xml` (także `.xsd` i `.xsl`), `.dtd`, `.css`,
  `.yaml`, `.toml`, `.ini` i `.conf` edytuje się jako kolorowany kod i zapisuje bez zmian. W
  JSON i XML podczas pisania zgłaszany jest pierwszy błąd: jest zaznaczony w tekście, a pasek
  stanu podaje wiersz i przyczynę; kliknij, aby tam przejść.
- **Rysunki SVG**: pliki `.svg` edytuje się jako XML, obok rysunku. Podgląd jest uproszczony
  (bez animacji i obrazów z innych plików); **Otwórz w przeglądarce** pokazuje rysunek taki,
  jaki jest.
- Plik możesz też **przeciągnąć i upuścić** na okno, aby go otworzyć.

### Karty (wiele dokumentów)

Możesz mieć otwartych kilka dokumentów naraz, każdy w osobnej **karcie**:

- **Nowy** (Ctrl+N), **Nowy z szablonu** i **Otwórz** (Ctrl+O) tworzą kartę (lub
  używają początkowej pustej karty). Upuszczenie pliku również otwiera go w karcie;
  jeśli jest już otwarty, następuje przejście do jego karty.
- Zmieniaj dokument, klikając jego kartę; przeciągaj karty, aby zmienić ich
  kolejność. Z klawiatury **Ctrl+Page Down / Ctrl+Page Up** (lub **Ctrl+Tab /
  Ctrl+Shift+Tab**) przechodzą do następnej lub poprzedniej karty.
- **Zamknij kartę** (Ctrl+W) zamyka bieżącą, pytając o niezapisane zmiany. Ostatnia
  karta nie jest zamykana: staje się nowym dokumentem.
- **Otwórz ponownie zamkniętą kartę** (Ctrl+Shift+R) otwiera ponownie ostatnio
  zamkniętą kartę (tylko te, które miały plik na dysku).
- Etykieta pokazuje nazwę pliku i kropkę (•), gdy są niezapisane zmiany.
- **Kliknięcie prawym przyciskiem** na karcie oferuje **Otwórz folder
  dokumentu**, **Kopiuj nazwę pliku** i **Kopiuj pełną ścieżkę**.
- Przy zamykaniu aplikacji otwarte dokumenty są zapamiętywane i wszystkie otwierane
  ponownie przy następnym uruchomieniu.

### *Front matter*

Jeśli dokument zaczyna się blokiem `---…---` (YAML) lub `+++…+++` (TOML), jest on
zachowywany bez zmian przy zapisie: nie jest widoczny w edytorze ani edytowany.
Służy do metadanych takich jak `title`, `lang` itp., używanych przy eksporcie.

## Formatowanie tekstu

Zaznacz fragment i nadaj formatowanie paskiem narzędzi lub menu **Format**:

- **Pogrubienie** (Ctrl+B), **Kursywa** (Ctrl+I), **Podkreślenie** (Ctrl+U),
  **Przekreślenie** (Ctrl+Shift+X).
- **Kod w wierszu** (Ctrl+E) dla fragmentów o `stałej szerokości`.
- **Odnośnik** (Ctrl+K): dodaje `[tekst](url)` na zaznaczeniu.
- **Wyróżnij** (Ctrl+Shift+H): otacza zaznaczenie znacznikami `==znacznik==`; tekst
  pojawia się z tłem wyróżnienia. Ponieważ `==` nie jest standardową składnią
  Markdown, zapisuje się jako zwykły tekst.
- **Indeks górny** (Ctrl+Shift+E) i **Indeks dolny** (Ctrl+Shift+-): podnoszą lub
  obniżają zaznaczony tekst; zapisywane jako `^tekst^` i `~tekst~` (styl Pandoc).

Przyciski paska odzwierciedlają formatowanie aktywne pod kursorem.

**Automatyczne parowanie.** Po wpisaniu `(`, `[`, `{` lub `` ` `` para domyka się
sama, a kursor zostaje w środku; jeśli tekst jest zaznaczony, zostaje nim otoczony.
Gdy wpiszesz znak zamykający tuż przed jego parą, edytor go „przeskakuje” zamiast
duplikować.

**Reguły wprowadzania.** Na początku wiersza wpisanie markera bloku Markdown i
spacji przekształca wiersz w miejscu (bez pozostawiania markera): `#` … `######` +
spacja → nagłówek H1…H6; `>` → cytat; `-`, `*` lub `+` → lista punktowana;
`1.` (lub `1)`) → lista numerowana. Daje ten sam format co pasek.
Wewnątrz listy `[ ]` lub `[x]` + spacja → pole wyboru zadania.

## Nagłówki, listy i bloki

- **Nagłówki** H1–H6 z **Format → H1** … **H6** lub przez Ctrl+1 … Ctrl+6.
  **Podnieś/obniż** nagłówek przy kursorze o jeden poziom przez
  Ctrl+Shift+[ / Ctrl+Shift+].
- **Listy**: punktowane (Ctrl+Shift+U), numerowane (Ctrl+Shift+O) i zadań
  (Ctrl+Shift+T, z polem wyboru). Enter na końcu
  punktu tworzy automatycznie następny; Enter na pustym punkcie opuszcza listę.
  **Kliknięcie pola wyboru** zadania zaznacza je lub odznacza.
- **Cytat** (Ctrl+Shift+Q, `>` na początku akapitu) i **blok kodu**
  (Ctrl+Shift+K) stosuje się z paska; oba
  poprawnie wracają do Markdown. Za pomocą **Format → Język bloku…** wybierasz
  język bloku kodu (gdy kursor jest w jego wnętrzu), aby jego składnia została
  podświetlona.
- Po **najechaniu** kursorem na blok kodu, w prawym górnym rogu pojawiają się jego **język** (kliknij, aby zmienić) i przycisk **kopiowania** kodu.
- **Wcięcie**: **Format → Zwiększ wcięcie** i **Zmniejsz wcięcie** (Ctrl+] / Ctrl+[) zagnieżdżają listy i cytaty.

## Przekształcanie tekstu i schowek

- **Edycja → Przekształć tekst** zmienia wielkość liter: **WIELKIE LITERY**,
  **małe litery** i **Pierwsze litery wielkie**. Działa na zaznaczeniu albo, gdy nic nie jest
  zaznaczone, na słowie pod kursorem.
- **Edycja → Sortuj wiersze** sortuje alfabetycznie zaznaczone wiersze. Tu
  zaznaczenie jest konieczne: bez niego nic się nie dzieje.
- **Inteligentna typografia** (w tym samym menu) zamienia w zaznaczeniu myślniki
  `--`/`---` na `–`/`—`, `...` na `…` oraz proste cudzysłowy na typograficzne w
  zależności od kontekstu.
- **Wklej jako zwykły tekst** (Ctrl+Shift+V) wkleja bez formatowania. **Wklej jako
  Markdown** (Ctrl+Alt+V) konwertuje sformatowaną zawartość schowka (HTML) na
  Markdown zamiast osadzać formatowanie źródła.
- **Kopiuj jako HTML** kopiuje zaznaczenie (lub dokument) jako HTML, do wklejenia
  w e-mailu, CMS-ie itp.
- **Kopiuj jako Markdown** kopiuje zaznaczenie (lub cały dokument) jako tekst
  Markdown, do wklejenia w innym edytorze Markdown lub w polu kodu.
- Po wklejeniu **adresu URL** na zaznaczonym tekście tekst zostaje automatycznie
  podlinkowany.
- **Edycja → Wyczyść Markdown** normalizuje cały dokument za jednym razem: ujednolica
  punkty list do `-`, przycina spacje na końcu każdego wiersza, łączy nadmiarowe
  puste wiersze i poprawia odstęp po `#` w nagłówkach. Działa zachowawczo: nie
  rusza wnętrza bloków kodu.

## Odnośniki i obrazy

- **Wstaw → Odnośnik…** otwiera okno z tekstem i adresem URL. Istniejące
  zaznaczenie jest użyte jako tekst.
- **Ctrl+kliknięcie** odnośnika otwiera go w przeglądarce systemowej; po najechaniu
  myszą URL pojawia się w dymku obok kursora i na pasku stanu.
- Odnośnik do `#nazwa` lub `inny.md#nazwa` prowadzi do **kotwicy** o tej nazwie
  (`<a id="nazwa"></a>`) albo do nagłówka. Kotwice widać jako mały znak i są zapisywane
  bez zmian; po najechaniu myszą pojawia się ich nazwa.
- **Widok → Otwórz odnośnik** (Ctrl+Enter) otwiera odnośnik, w którym jest kursor, także w
  widoku źródła, a **Widok → Wróć** (Alt+←) przenosi z powrotem do miejsca, z którego
  został otwarty, nawet w innym dokumencie.
- **Wstaw → Obraz…** pyta o tekst alternatywny i ścieżkę pliku (lub adres URL).
  Jeśli dokument jest już zapisany, ścieżka zapisuje się jako **względna** wobec
  `.md`, żeby dokument pozostał przenośny.
- **Wklejenie obrazu** ze schowka (Ctrl+V lub **Wstaw → Wklej obraz**) zapisuje
  go jako PNG obok `.md` i wstawia jako `![alt](ścieżka-względna)`, zamiast go
  osadzać: dzięki temu przetrwa konwersję do Markdown (obrazy osadzone nie).
- Przeciągnięcie pliku obrazu na okno **nie** wstawia go: jak każdy inny plik,
  zostaje otwarty w karcie.

## Przypisy

- **Wstaw → Przypis** (Ctrl+Shift+N) wstawia w miejscu kursora numerowane
  odwołanie `[^n]` i tworzy jego definicję `[^n]:` na końcu dokumentu, gotową na
  tekst przypisu.
- Odwołania są pokazywane w **indeksie górnym**; **kliknięcie** jednego z nich
  przenosi kursor do jego definicji.
- Są zapisywane jako standardowy Markdown (`tekst[^1]` w treści i niżej
  `[^1]: przypis`), więc są zgodne z innymi edytorami.

## Wyróżnienia, symbole i skróty tekstowe

- **Wstaw → Wyróżnienie** tworzy *callout* w stylu GitHuba: cytat, którego pierwszy
  wiersz to `[!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]` lub `[!CAUTION]`.
  Jest pokazywany z zabarwionym tłem i kolorowym tytułem oraz zapisywany jako
  Markdown zgodny z GitHubem.
- **Wstaw → Linia pozioma** wstawia między blokami linię oddzielającą (`---` w
  Markdown).
- **Wstaw → Symbole specjalne…** otwiera mapę znaków według kategorii
  (matematyczne, greka, strzałki, waluty, interpunkcja…); kliknięcie wstawia symbol,
  a okno pozostaje otwarte, aby wstawić kilka.
- **Skróty `:nazwa:`**: po wpisaniu kodu takiego jak `:alpha:` lub `:euro:` jest on
  rozwijany do odpowiedniego symbolu (α, €…).
- **Wstaw → Data** i **Data i godzina** wstawiają bieżącą datę (i godzinę) w
  formacie lokalnym.

## Snippety (fragmenty wielokrotnego użytku)

**Snippet** to fragment Markdown, który zapisujesz pod nazwą, aby później wstawić go
za pomocą paru kliknięć: podpis, szablon tabeli, często powtarzane ostrzeżenie…

- **Wstaw → Snippet** rozwija listę tych, które masz; po wybraniu jednego jego
  zawartość zostaje wstawiona w miejscu kursora (działa też w widoku kodu).
- **Wstaw → Snippet → Zarządzaj snippetami…** otwiera okno do tworzenia, edycji i
  usuwania Twoich snippetów. Każdy ma **nazwę** (tę widoczną w menu) oraz **treść**
  w Markdown.
- Są zapisywane w ustawieniach aplikacji, więc są dostępne we wszystkich Twoich
  dokumentach, nie tylko w bieżącym.

## Tabele

- Gdy kursor jest **wewnątrz tabeli**, nad edytorem pojawia się **rząd przycisków** do wstawiania/usuwania wierszy i kolumn oraz wyrównywania kolumny.
- **Tab** przechodzi do następnej komórki, a **Shift+Tab** do poprzedniej; **Tab** w ostatniej komórce dodaje wiersz.
- **Wstaw → Tabela…** pyta o wiersze i kolumny i tworzy tabelę w miejscu
  kursora.
- **Wstaw → Tabela ze schowka** zamienia w tabelę dane TSV/CSV (kolumny rozdzielone
  tabulatorami, przecinkami lub średnikami) skopiowane z arkusza kalkulacyjnego lub pliku CSV.
- Akcje menu **Tabela** (dodaj/usuń wiersz lub kolumnę, wyrównaj kolumnę) są
  aktywne tylko, gdy kursor jest w tabeli.
- Wyrównanie kolumny (do lewej/środka/prawej) jest zachowywane przy zapisie jako
  `:--`/`:-:`/`--:`.
- **Tabela → Sortuj wiersze według kolumny** (rosnąco/malejąco) porządkuje wiersze
  według kolumny kursora, zostawiając nagłówek na miejscu; wykrywa, czy kolumna jest
  liczbowa, czy tekstowa.

## Wzory matematyczne

md-editor obsługuje **wzory TeX** w wierszu (`$...$`) i w bloku (`$$...$$`), ze
zwykłą składnią LaTeX (Pandoc, Obsidian, Quarto…). Nie jest potrzebna żadna
zewnętrzna zależność.

- **Wstaw → Wzór…** (Ctrl+Shift+F) otwiera okno z polem na TeX i **podglądem na
  żywo**: w miarę pisania widzisz wynik. Wybierz *W wierszu* lub *Blok* i
  zatwierdź, aby go wstawić.
- Wzory są składane w **prawdziwym 2D**: ułamki (`\frac`) są piętrzone z kreską,
  duże operatory (`\sum`, `\int`, `\prod`…) pokazują granice nad i pod, pierwiastki
  (`\sqrt`) mają swoją kreskę, a są też macierze (`\begin{pmatrix}`…),
  współczynniki dwumianowe (`\binom`) i akcenty (`\hat`, `\vec`, `\bar`…).
  Prostsze (potęgi, indeksy dolne, greka) są składane w wierszu. Rysunek skaluje
  się z powiększeniem.
- **Dwukrotne kliknięcie** wzoru ponownie otwiera okno z wczytanym oryginalnym
  TeX-em: edytujesz, a po zatwierdzeniu zostaje zastąpiony.
- Wzory są **atomowe**: jeśli wpiszesz coś w środku, aplikacja przypomni o
  dwukrotnym kliknięciu; Backspace/Delete na krawędzi usuwają całą grupę.
- Przy **eksporcie** są zachowywane: do LaTeX-a są zapisywane bez zmian (z
  `amsmath` i `amssymb` w preambule); do HTML/PDF/ODF są sprowadzane do ich
  przybliżenia w wierszu.
- W **widoku kodu** pojawiają się jako `$...$` / `$$...$$`, ze wszystkimi znakami
  TeX (`\sum`, `\frac`, `_`, `*`) nienaruszonymi przy zapisie.

Przykłady:

```
Energia to $E = mc^2$.

$$
\sum_{i=1}^n a_i = \frac{n(n+1)}{2}
$$
```

> W kodzie źródłowym `$$...$$` może obejmować kilka wierszy (styl Obsidian/Pandoc);
> `$...$` musi otwierać się i zamykać w tym samym wierszu.

## Diagramy

Blok kodu z językiem `mermaid` lub `plantuml` jest **wyświetlany jako obraz**
podglądu tuż pod blokiem, bez naruszania kodu (który pozostaje edytowalny) ani
zapisanego Markdown.

- Wymaga zainstalowanego odpowiedniego narzędzia: **`plantuml`** (z Javą) dla
  PlantUML lub **`mmdc`** (mermaid-cli, z Node) dla Mermaid.
- Jeśli narzędzia brakuje, pod blokiem pojawia się komunikat z poleceniem
  instalacji dla Twojego systemu operacyjnego; blok pozostaje kodem.
- Obraz jest tylko prezentacją: nie jest zapisywany w Markdown i nie liczy się jako
  niezapisana zmiana.
- **Widok → Podgląd diagramów** włącza lub wyłącza ten automatyczny podgląd
  (domyślnie włączony). Wyłącz go, jeśli wolisz zostawić bloki jako kod — na
  przykład gdy sam wstawiasz pod blokiem wcześniej wyrenderowany obraz i nie
  chcesz go widzieć podwójnie.

Na przykład blok kodu oznaczony `mermaid` zawierający `flowchart LR  A --> B
--> C` jest wyświetlany jako odpowiedni schemat blokowy.

## Sprawdzanie pisowni

- Podkreśla na czerwono błędnie napisane słowa według **języka dokumentu** (z
  front matter `lang`, ustawienia języka lub systemu). Nie sprawdza kodu, wzorów
  ani odnośników.
- **Kliknięcie prawym przyciskiem** na podkreślonym słowie oferuje **podpowiedzi**
  (kliknięcie zastępuje słowo), **Dodaj do słownika** (trwała lista osobista) i
  **Ignoruj** (na czas sesji).
- Włącza się/wyłącza w **Widok → Sprawdzanie pisowni**, a język ustawia się w
  **Widok → Język sprawdzania pisowni** (lub zostawia automatyczny).
- Potrzebuje słowników Hunspell: w Linuksie systemowych (`hunspell-es`,
  `hunspell-en-us`…); w Windows/macOS są dołączone do aplikacji.

## Znajdź i zamień

- **Znajdź** (Ctrl+F) otwiera dolny pasek z polami do wyszukiwania i zamiany oraz
  opcjami (wielkość liter, całe słowo, wyrażenia regularne). **Zamień…** (Ctrl+H)
  otwiera ten sam pasek z fokusem w polu zamiany. ESC go zamyka.
- **Znajdź następny** (F3) i **Znajdź poprzedni** (Shift+F3) powtarzają ostatnie
  wyszukiwanie bez wracania do paska, nawet gdy jest zamknięty; jeśli jeszcze nic
  nie szukałeś, F3 otwiera pasek. Wyszukiwanie zawija się na końcu dokumentu.
- Pasek podświetla **wszystkie** dopasowania w dokumencie i pokazuje licznik **„N z M”** (na którym dopasowaniu jesteś, z ilu). **Zamień wszystko** zamienia je wszystkie naraz.
- Już podczas pisania zaznaczane jest pierwsze dopasowanie od kursora, w innym
  kolorze niż pozostałe; Enter przechodzi do następnego.

## Struktura dokumentu

Lewy panel boczny pokazuje strukturę nagłówków (spis treści): aktualizuje się
podczas pisania, a po kliknięciu pozycji kursor przeskakuje do tego nagłówka.
Pokazuje się/ukrywa klawiszem F9. Za pomocą **F6** przenosisz fokus
klawiatury na konspekt (pokazując go, jeśli jest ukryty); tam klawisze strzałek
przesuwają się po nagłówkach, a **Enter** przeskakuje do wybranego i przywraca
fokus do edytora. Ponowne naciśnięcie **F6** po prostu przywraca fokus
do edytora.

**Pole filtra** u góry panelu pokazuje tylko nagłówki pasujące do wpisanego tekstu
(oraz ich przodków); przyciski **⊞/⊟** rozwijają lub zwijają wszystko. Ustawione
zwinięcie jest **zachowywane** nawet podczas dalszej edycji.

W plikach **JSON, XML, SVG, YAML, TOML i INI** panel pokazuje klucze, sekcje lub elementy:
filtruje się je i przechodzi do nich tak samo, ale nie można ich przestawiać przeciąganiem.
Elementy listy mają podaną pozycję i pierwszą wartość, aby można je było odróżnić.

Pozycję struktury możesz **przeciągnąć**, aby **zmienić kolejność** tej sekcji —jej
nagłówka, treści i podsekcji— w dokumencie, bez zmiany poziomu. Ponadto **Wstaw →
Spis treści (TOC)** wstawia do dokumentu zagnieżdżoną listę nagłówków. **Widok →
Przejdź do nagłówka…** (Ctrl+G) przeskakuje do nagłówka po wpisaniu części jego
tekstu, a **Przejdź do wiersza…** (Ctrl+L) przenosi kursor do podanego numeru
wiersza (w widoku kodu — do wiersza Markdown). **Paleta poleceń**
(Ctrl+Shift+P) znajduje i wykonuje dowolne polecenie menu po wpisaniu części
jego nazwy.

## Statystyki dokumentu

- **Widok → Statystyki dokumentu…** pokazuje słowa, znaki (ze spacjami i bez),
  akapity, zdania i szacowany czas czytania (dokumentu lub zaznaczenia).
- **Widok → Pokaż licznik słów** włącza stały licznik na pasku stanu.
- **Widok → Pokaż wiersz i kolumnę** pokazuje pozycję kursora (wiersz i kolumna)
  na pasku stanu.

## Tryb bez rozpraszania

**Widok → Tryb bez rozproszeń** (F11) przechodzi na pełny ekran z ukrytym menu i
paskami oraz tekstem wyśrodkowanym w kolumnie do czytania. Struktura, jeśli jest
widoczna, pozostaje przy środkowym bloku. ESC lub F11 wychodzą.

## Tryb skupienia

**Widok → Tryb skupienia** (F12) pomaga skoncentrować się na tym, co piszesz, bez
opuszczania zwykłego okna. Jeden przełącznik włącza dwie rzeczy naraz:

- **Maszyna do pisania**: wiersz kursora pozostaje wyśrodkowany w pionie. W miarę
  pisania tekst przewija się tak, aby aktywny wiersz znajdował się na połowie
  wysokości, zamiast przylegać do dolnej krawędzi.
- **Przyciemnienie**: cały dokument jest wygaszony z wyjątkiem akapitu, w którym
  znajduje się kursor — ten pozostaje wyraźny.

Działa w edytorze wizualnym i w widoku kodu oraz jest **niezależny** od trybu bez
rozpraszania (F11): możesz używać obu naraz albo każdego z osobna.

## Widok kodu

**Widok → Źródło Markdown** (Ctrl+Shift+M) przełącza między edytorem wizualnym a
edytorem zwykłego tekstu, na pełnym ekranie, z surowym Markdown. Zmiany w trybie
źródła są przenoszone do dokumentu po powrocie do trybu wizualnego.

**Widok → Widok podzielony** (Ctrl+Shift+D) pokazuje oba naraz, obok siebie: edytor
wizualny i źródło, zsynchronizowane (to, co wpiszesz w jednym, odbija się w
drugim). Wyklucza się z trybem źródła na pełnym ekranie.

W widoku kodu dostępne są **polecenia wiersza** z klawiatury dla wiersza kursora:
**Alt+↑ / Alt+↓** przenoszą wiersz w górę/dół, **Ctrl+D** go duplikuje,
**Ctrl+Shift+K** go usuwa, a **Ctrl+J** łączy go z następnym.

**Widok → Numery wierszy** numeruje wiersze w edytorze kodu. Początkowo opcja jest włączona
dla danych, kodu i HTML, a wyłączona dla Markdown i zwykłego tekstu; wybór jest
zapamiętywany osobno dla każdej z tych grup. Numery nie pojawiają się w widoku wizualnym
ani w trybie bez rozpraszania.

Podczas pisania danych i kodu edytor pomaga: **Enter** zachowuje wcięcie i zwiększa je po `{`,
`[` lub kluczu YAML; **Tab** i **Shift+Tab** zwiększają lub zmniejszają wcięcie zaznaczonych
wierszy tak, jak robi to już plik (w YAML zawsze spacjami); nawiasy i cudzysłowy zamykają się
same, a gdy kursor dotyka nawiasu, podświetlany jest jego odpowiednik. **Edycja → Zakomentuj lub
odkomentuj wiersze** (Ctrl+/) działa we wszystkich tych formatach oprócz JSON, który nie ma
komentarzy.

**Edycja → Sformatuj JSON lub XML** (Ctrl+Shift+I) umieszcza każdy element w osobnym wierszu, a
**Zminimalizuj JSON lub XML** usuwa zbędne spacje. Treść się nie zmienia: w XML to, co miesza
tekst ze znacznikami, pozostaje bez zmian, bo tam spacje mają znaczenie. Jeśli plik zawiera
błąd, kursor przechodzi do niego i nic nie jest zmieniane. Oba polecenia działają też dla SVG.

## Eksport i drukowanie

**Plik → Eksportuj** oferuje **PDF**, **HTML**, **ODF (.odt)**, **DOCX (.docx)**,
**LaTeX (.tex)**, **EPUB (.epub)** i **zwykły tekst (.txt)**. W ODF, DOCX, LaTeX i
EPUB osadzany jest język dokumentu (z front matter `lang`/`language`, ustawienia
aplikacji lub, w ostatniej kolejności, języka systemu). W PDF osadzane są tytuł i
autor, gdy znajdują się we front matter (`title`, `author`).

Możesz też wyeksportować **tylko zaznaczenie do PDF** i użyć polecenia **Podgląd wydruku**.

**Plik → Drukuj** (Ctrl+P) otwiera okno systemowe; **Drukuj zaznaczenie** drukuje
tylko to, co zaznaczone.

**Widok → Numery stron przy drukowaniu** (domyślnie włączone) dodaje numer strony w
stopce (`N / M`) przy drukowaniu i eksporcie do PDF.

## Motywy i wygląd

- **Edycja → Preferencje…** (Ctrl+,) zbiera najczęstsze ustawienia (motyw, ciepłe światło, odstęp między wierszami, podświetlenie bieżącego wiersza, tryb skupienia, numery stron) w oknie z kartami.
- **Widok → Motyw** oferuje Jasny, Ciemny, GitHub Light, GitHub Dark, Monokai, Wysoki kontrast, Solarized Light i Solarized Dark. **Zgodnie z systemem** dopasowuje motyw jasny/ciemny do
  systemu operacyjnego.
- **Widok → Motyw → Ciepłe światło nocne** przyciemnia błękity tła zależnie od godziny.
- **Widok → Interlinia** ustawia odstęp między wierszami w edytorze: Pojedyncza, 1,5 wiersza lub Podwójna.
- **Widok → Podświetl bieżący wiersz** oznacza wiersz kursora subtelnym tłem.
- **Powiększenie**: Ctrl+kółko myszy, Ctrl++ / Ctrl+- i **Rozmiar normalny**
  (Ctrl+0) skalują cały interfejs (nie tylko tekst edytora).
- **Widok → Język** zmienia język interfejsu; stosuje się od razu (okno jest
  tworzone na nowo).

## Automatyczne odzyskiwanie

Podczas edycji treść jest automatycznie zapisywana co kilka sekund w kopii
roboczej. Jeśli aplikacja zamknie się nieprawidłowo, przy ponownym otwarciu
proponuje odzyskanie tego, co pisałeś.

## Dostępność

- **Czytniki ekranu**: edytor, panel konspektu, pola wyszukiwania i pozostałe elementy sterujące mają dostępne nazwy; ponadto komunikaty stanu (zapisano, „nie znaleziono”, zmiany na dysku…) są odczytywane na głos.
- **Tylko klawiatura**: każda akcja ma skrót lub pozycję w menu (F10 lub Alt otwiera pasek menu). Zobacz tabelę [Skróty](#skroty).
- **Kontrast i rozmiar**: motyw **Wysoki kontrast** oraz **powiększenie** całego interfejsu pomagają przy słabym wzroku; początkowy rozmiar czcionki pochodzi z systemu.
- **Fokus**: element z fokusem jest wyróżniany kolorem zaznaczenia motywu.

## Skróty

| Akcja                     | Skrót            |
|---------------------------|------------------|
| Nowy                      | Ctrl+N           |
| Zamknij kartę             | Ctrl+W           |
| Otwórz ponownie zamkniętą kartę | Ctrl+Shift+R |
| Następna / poprzednia karta | Ctrl+Page Down / Ctrl+Page Up (lub Ctrl+Tab / Ctrl+Shift+Tab) |
| Otwórz                    | Ctrl+O           |
| Zapisz                    | Ctrl+S           |
| Zapisz jako               | Ctrl+Shift+S     |
| Drukuj                    | Ctrl+P           |
| Preferencje               | Ctrl+,           |
| Cofnij / Ponów            | Ctrl+Z / Ctrl+Y  |
| Pogrubienie / Kursywa     | Ctrl+B / Ctrl+I  |
| Podkreślenie / Przekreślenie | Ctrl+U / Ctrl+Shift+X |
| Kod w wierszu             | Ctrl+E           |
| Odnośnik                  | Ctrl+K           |
| Wyróżnij (==znacznik==)    | Ctrl+Shift+H     |
| Indeks górny / dolny      | Ctrl+Shift+E / Ctrl+Shift+- |
| Wklej jako zwykły tekst   | Ctrl+Shift+V     |
| Wklej jako Markdown       | Ctrl+Alt+V       |
| Znajdź / Zamień           | Ctrl+F / Ctrl+H  |
| Znajdź następny/poprzedni | F3 / Shift+F3    |
| Nagłówek H1 … H6          | Ctrl+1 … Ctrl+6  |
| Podnieś / obniż nagłówek  | Ctrl+Shift+[ / Ctrl+Shift+] |
| Lista punktowana / numerowana / zadań | Ctrl+Shift+U / Ctrl+Shift+O / Ctrl+Shift+T |
| Zwiększ / zmniejsz wcięcie | Ctrl+] / Ctrl+[ |
| Cytat                     | Ctrl+Shift+Q     |
| Blok kodu                 | Ctrl+Shift+K     |
| Wstaw wzór                | Ctrl+Shift+F     |
| Wstaw przypis             | Ctrl+Shift+N     |
| Przejdź do nagłówka       | Ctrl+G           |
| Przejdź do wiersza        | Ctrl+L           |
| Otwórz odnośnik           | Ctrl+Enter       |
| Wróć po odnośniku         | Alt+←            |
| Paleta poleceń            | Ctrl+Shift+P     |
| Fokus na konspekt / powrót do edytora | F6     |
| Widok źródła Markdown     | Ctrl+Shift+M     |
| Widok podzielony          | Ctrl+Shift+D     |
| Przenieś wiersz ↑ / ↓ (kod) | Alt+↑ / Alt+↓  |
| Duplikuj / usuń / połącz wiersz (kod) | Ctrl+D / Ctrl+Shift+K / Ctrl+J |
| Zakomentuj wiersze (kod) | Ctrl+/ |
| Sformatuj JSON lub XML | Ctrl+Shift+I |
| Struktura                 | F9               |
| Bez rozpraszania          | F11              |
| Tryb skupienia            | F12              |
| Powiększenie + / − / Normalne | Ctrl++ / Ctrl+− / Ctrl+0 |
| Pomoc                     | F1               |

> **Ctrl+Shift+K** robi dwie rzeczy zależnie od miejsca: w edytorze wizualnym
> stosuje **blok kodu**, a w widoku kodu **usuwa wiersz**. Nie kolidują, bo
> działania formatowania są wyłączone, dopóki panel kodu ma fokus.
