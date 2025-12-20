# Programowanie Sieciowe - MyHttp

Zespół 57:  
Natalia Dudzińska  
Mateusz Guliński  
Marta Piraszewska  

## Serwer HTTP

Celem zadania jest implementacja serwera HTTP, który będzie posiadał następujące funkcjonalności:

* Konfiguracja za pomocą pliku konfiguracyjnego (np. YAML lub TOML).
* Możliwość zamontowania wybranego katalogu pod zadaną ścieżką i nazwą hosta.
* Obsługa nagłówka Host.
* Obsługa nagłówka Authorization (Basic oraz Bearer).
* Obsługa przynajmniej żądań GET, POST oraz DELETE.
* Funkcjonalność widoku indeksu katalogu (GET /katalog powinien zwrócić odnośniki do plików i podkatalogów, poprawnie renderowane w przeglądarce).
* Dla chętnych: obsługa nagłówka Range.

## Założenia funkcjonalne i niefunkcjonalne

### Funkcjonalne

1. Uruchomienie serwera w określonym folderze.
2. Możliwość pobrania i usunięcia pliku w serwerze.
3. Możliwość przejrzenia zawartości katalogów z poprawnym renderowaniem w przeglądarce.
4. Uwierzytelnienie za pomocą nagłówka Authorization (Basic i Bearer).
5. Konfiguracja serwera za pomocą pliku TOML.
6. Serwer będzie obsługiwał żądania GET, POST, DELETE.
7. Serwer będzie obsługiwał nagłówek Host.

### Niefunkcjonalne

1. Serwer będzie obsługiwał każde zapytanie w osobnym wątku.
2. Serwer będzie działał na adresach IPv4.

## Podstawowe przypadki użycia

### Założenia

1. Użytkownik zna adres IP serwera z którym się komunikuje, w przypadkach poniżej zostanie użyty localhost.
2. Serwer jest uruchomiony w folderze z plikiem `test.txt` i folderem `test_directory` i nasłuchuje na porcie 8080\.

### Przeglądanie zawartości

1. Użytkownik wchodzi na adres `localhost:8080/` w przeglądarce.
2. Na stronie wyświetlona jest zawartość katalogu `test.txt` i `test_directory`.
3. Użytkownik klika w katalog `test_directory` i przegląda jego zawartość w tym przypadku katalog jest pusty.

### Pobranie pliku

1. Użytkownik wywołuje w terminalu `wget localhost:8080/test.txt`
2. Plik jest pobrany z serwera do obecnego katalogu.

### Usunięcie pliku

1. Użytkownik wywołuje w terminalu `curl -X DELETE localhost:8080/test.txt`
2. Plik zostaje usunięty z serwera

### Dodanie pliku

1. Użytkownik uruchamia serwer z domyślnymi ustawieniami
2. Użytkownik wywołuje w terminalu `curl -X POST -F "file=@test1.txt" http://127.0.0.1:8080/test1.txt`
3. Plik pojawia się na serwerze

## Obsługa sytuacji błędnych

1. Brak nagłówka host w żądaniu - wysłanie odpowiedzi 400 Bad Request
2. Brak nagłówka authorization dla hosta z włączoną autoryzacją - wysłanie odpowiedzi 401 Unauthorized
3. Niepoprawne dane w nagłówku authorization - wysłanie odpowiedzi 401 Unauthorized
4. Użycie innej metody niż GET, POST, DELETE - wysłanie odpowiedzi 405 Method Not Allowed
5. Żądany plik nie istnieje w katalogu hosta - wysłanie odpowiedzi 404 Not Found
6. Brak nagłówka “content-length” w metodzie POST - wysłanie odpowiedzi 411 Length Required
7. Przekroczenie rozmiaru wysyłanego pliku - wysłanie odpowiedzi 413 Content Too Large

Dodatkowo serwer będzie logować wszystkie napotkane błędy z poziomem logu ERROR. W logu, poza poziomem błędu, serwer będzie zapisywał czas zdarzenia, kod i opis błędu oraz metodę i ścieżkę żądania.

## Wybrane środowisko sprzętowo-programowe i narzędziowe

| System operacyjny | Linux |
| :---- | :---- |
| Język | C++23 |
| Kompilator | clang, g++ |
| Budowanie | cmake, make |
| Testowanie | [**Catch2**](https://github.com/catchorg/Catch2) biblioteka do testowania, [**cpp-httplib**](https://github.com/yhirose/cpp-httplib) klient HTTP |
| Biblioteki | [**spdlog**](https://github.com/gabime/spdlog) logger [**tomlplusplus**](https://github.com/marzer/tomlplusplus) parser TOML |
| Dokumentacja | MkDocs/Doxygen |

Projekt będzie działał wyłącznie na systemie Linux z powodu używania specyficznych dla systemu wywołań systemowych do obsługi gniazd. Tam gdzie będzie to możliwe kod będzie pisany w sposób niezależny od platformy na przykład obsługa ścieżek do plików.

## Architektura rozwiązania

| Element | Opis |
| :---- | :---- |
| HTTPServer | Przyjmuje połączenia i dla każdego uruchamia osobny wątek. Po skompletowaniu zapytania przekazuje je klasie “handler”, i po przetworzeniu, przesyła odpowiedź do serwera. |
| HTTPHandler | Przetwarza otrzymane zapytanie i zwraca odpowiedź. |
| RequestReader | Dekoduje otrzymane zapytanie waliduje ich poprawność. |
| ResponseWriter | Przyjmuje obiekt “Response” i przekształca go do postaci gotowej do przesłania. HTTP. |
| HTTPStatusCode | Pomocnicza klasa “enum” trzymająca kody HTTP. |
| Request, Response | Struktury pomocnicze reprezentujące zapytania i odpowiedzi. |
| ConfigReader | Odczytuje plik konfiguracyjny i waliduje jego poprawność. |

![](architecture.png)

## Sposób testowania

Projekt będzie realizowany poprzez test driven development, zaimplementowane w nim będą testy jednostkowe oraz testy integracyjne.

## Podział prac w zespole

Każdy z członków ma wkład we wszystkie funkcjonalności.
Każdy członek zespołu ma przypisaną główną funkcjonalność za którą jest odpowiedzialny.

1. Natalia Dudzińska - Konfiguracje serwera w pliku i przetwarzanie zapytań i odpowiedzi
2. Marta Piraszewska - Napisanie serwera, przekazującego zadania innym wątkom
3. Mateusz Guliński - Ustawienie środowiska i obsługa z poziomu przeglądarki

Mniejsze zadania będą przydzielane podczas pisania projektu.

## Przewidywane funkcje do zademonstrowania w ramach odbioru częściowego

Podstawowa konfiguracja serwera za pomocą pliku TOML.
Obsługa GET/POST/DELETE umożliwiających:

- Pobranie pliku
- Dodanie pliku
- Usunięcie pliku

## Plan pracy z podziałem na tygodnie

| Tydzień | Data | Planowany zakres prac |
| :---- | :---- | :---- |
| 1 | 17.12 | Projekt wstępny i przygotowanie środowiska i narzędzi. |
| 2 | 24.12 | Obsługa czytania zapytań i pisania odpowiedzi HTTP. Konfiguracja serwera za pomocą pliku TOML. |
| 3 | 31.12 | Napisanie serwera HTTP przekazującego zapytania innym wątkom i ich podstawowa obsługa. |
| 4 | 7.01 | Dopracowanie obsługi serwera z przeglądarki. |
| 5 | 14.01 | Poprawki, kompletowanie testów i dokumentacji. |