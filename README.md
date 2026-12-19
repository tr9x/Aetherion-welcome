# Aetherion Welcome

Centrum powitalne dla **Aetherion Linux** (KDE Plasma, Qt 6, C++20). Autor: `Z3r[0x30]`.

## Budowanie na Archu

    sudo pacman -S --needed base-devel cmake ninja qt6-base
    makepkg -si

## Budowanie na GitHubie

Po wysłaniu tego katalogu jako repozytorium zakładka **Actions** sama zbuduje paczkę w kontenerze
Arch Linuxa, uruchomi testy, sprawdzi nazwy pakietów i na chwilę włączy program. Gotową paczkę
pobierzesz z sekcji **Artifacts** udanego przebiegu.

## Ustawienia dla dystrybucji

**Lista programów:** `/usr/share/aetherion-welcome/apps.json`. Własną wersję umieść w
`/etc/aetherion-welcome/apps.json`; ma pierwszeństwo i aktualizacja paczki jej nie nadpisze.
Uszkodzony plik jest pomijany, a program wraca do listy domyślnej.

**Instalator w trybie Live:** domyślnie `calamares`, a gdy go brak, `archinstall` w Konsole.
Inne polecenie ustawisz w `/etc/aetherion-welcome/welcome.conf`:

    [Live]
    Installer=pkexec calamares

Tryb Live można obejrzeć na zainstalowanym systemie: `AETHERION_LIVE=1 aetherion-welcome`.

**Uprawnienia:** dwa skrypty i dwie reguły polkit. `aetherion-helper` (pakiety i naprawy) pamięta hasło
na kilka minut. `aetherion-helper-system` (pacman.conf, multilib, zapora, zegar sprzętowy, usuwanie
pakietów) pyta o hasło za każdym razem. Dlatego „Wykonaj wszystkie zalecane” może poprosić o hasło
kilka razy.

**Zestawy i programy z Flathub:** w `apps.json` sekcja `"bundles"` wymienia nazwy programów z katalogu,
a wpis z polem `"flatpak": "id.aplikacji"` zamiast `"packages"` instaluje program z Flathub (wymaga
kroku „Flatpak i Flathub”). Nieznane nazwy w zestawie są pomijane.

**Wyróżnianie opcji (pulsowanie):** jeden efekt w całym programie (`attention` w `app/widgets.cpp`): miękka
ramka „oddycha” cztery razy i znika. Kolor akcentu prowadzi do opcji (kafelki z Powitania, przyciski na
„Zdrowiu systemu”, wyszukiwarka), kolor ostrzegawczy oznacza coś zepsutego (usługi z błędem, problemy na
„Zdrowiu systemu”). Cele przejść są w `app/targets.hpp`, a `--check-help` sprawdza, że nadal istnieją.

**Zdrowie systemu:** każdy wiersz ma przycisk (klik w wiersz robi to samo). „Usługi systemowe” otwierają okno
z listą usług, gdzie te z błędem pulsują; można zobaczyć ich dziennik i uruchomić je ponownie (akcja roota
`restart-unit` działa tylko na usługach ze stanem „failed”). Błędy dziennika otwierają podgląd, restart
systemu pyta o potwierdzenie, a dysk, aktualizacja, `.pacnew` i osierocone pakiety przenoszą do właściwej
naprawy i podświetlają ją.

**Przycisk „?” przy każdej opcji:** kliknięcie pokazuje opis prostym językiem dla początkujących. Teksty
leżą w `app/help.cpp` (kroki, naprawy, narzędzia, zdrowie systemu), a opisy programów i zestawów w polu
`"help"` w `data/apps.json` (bez niego pokazuje się zwykły opis). Test `help_texts` (`aetherion-welcome
--check-help`) zawodzi, gdy któraś opcja nie ma opisu, więc nowa opcja bez „?” nie przejdzie CI.

**Kreator pierwszego uruchomienia:** przy pierwszym starcie (nie w trybie Live) pyta o język, jasny lub ciemny
motyw, przeglądarkę i zestawy programów. Nic się nie zmienia bez „Zakończ”, a pominięty kreator sam już nie
wraca. Uruchomisz go ponownie w „Narzędziach”.

**Wiadomości o dystrybucji:** w `/etc/aetherion-welcome/welcome.conf` wpisz adres HTTPS pliku JSON, a pojawi się
sekcja w „Narzędziach”:

    [News]
    Url=https://twoja-domena.example/aetherion/news.json

Plik to lista: `[{"title": "Wersja 2026.12", "link": "https://...", "date": "2026-12-01"}]`. Linki inne niż HTTPS
są pomijane.

## Własne repozytorium pakietów

Dzięki niemu `sudo pacman -Syu` aktualizuje też Centrum Powitalne. Potrzebny jest dowolny serwer HTTPS
(np. GitHub Pages, własny VPS).

1. Zbuduj pakiet (`makepkg -si` lub `makepkg`), a potem:
   `tools/make-repo.sh repo aetherion-welcome-*.pkg.tar.zst`
   (z `AETHERION_GPG_KEY=<id klucza>` pakiety i baza zostaną podpisane).
2. Wgraj katalog `repo/` na serwer, np. pod `https://twoja-domena.example/aetherion/x86_64`.
3. Na systemie dopisz do `/etc/pacman.conf` (na ISO: w `airootfs`):

       [aetherion]
       SigLevel = Required DatabaseOptional
       Server = https://twoja-domena.example/aetherion/$arch

4. Zaufaj kluczowi: `sudo pacman-key --recv-keys <id> && sudo pacman-key --lsign-key <id>`.
   Bez podpisów (tylko do testów) użyj `SigLevel = Optional TrustAll`.

Każde nowe wydanie: podnieś `pkgver`, zbuduj, uruchom skrypt ponownie. Stare wersje są usuwane z bazy.

**Powiadomienia:** włączasz je w „Zdrowiu systemu”. Powstaje wtedy plik
`~/.config/autostart/aetherion-welcome-tray.desktop`, a program uruchamia się po zalogowaniu w zasobniku
(`aetherion-welcome --tray`). Co 6 godzin wywołuje `checkupdates`, które nie wymaga uprawnień.

**Logi:** `~/.local/state/aetherion-welcome/welcome.log`.

## Test w maszynie wirtualnej przed wydaniem ISO

Zrób migawkę maszyny, potem sprawdź po kolei:

- [ ] na ISO widać tryb Live, a przycisk instalacji uruchamia instalator
- [ ] przy zadaniu z konfiguracją (np. zapora) okno hasła pojawia się za każdym razem
- [ ] instalacja yay pokazuje PKGBUILD i kończy się powodzeniem
- [ ] „Pliki .pacnew” wykrywa plik, który sam utworzysz: `sudo touch /etc/test.pacnew`
- [ ] „Zdrowie systemu” pokazuje usługi, restart, dysk i historię; po aktualizacji jądra wskazuje restart
- [ ] po włączeniu powiadomień ikona pojawia się w zasobniku po ponownym zalogowaniu, a zamknięcie okna chowa je
- [ ] kliknięcie ikony lub wpisu w menu otwiera to samo okno, bez drugiego procesu
- [ ] „Utwórz migawkę” i „Pokaż listę” działają przy skonfigurowanym Timeshift
- [ ] kliknięcie zestawu zaznacza jego programy, drugie kliknięcie je odznacza
- [ ] zainstalowany program ma kosz; odinstalowanie pyta o hasło i znika z listy zainstalowanych
- [ ] program z Flathub instaluje się po włączeniu Flatpak; Polkit Flatpaka może poprosić o hasło
- [ ] kreatory drukarki, Bluetooth i zasilania (na laptopie) kończą się powodzeniem
- [ ] kafelki z Powitania (Aktualizacje, Dysk, Zapora, Migawki) otwierają właściwą stronę i podświetlają opcję
- [ ] „Zdrowie systemu” → „Pokaż usługi”: usługi z błędem pulsują, „Uruchom ponownie” działa po podaniu hasła
- [ ] „?” przy opcjach otwiera opis, który zamyka się kliknięciem poza nim, także po zmianie języka
- [ ] kreator pojawia się raz przy pierwszym starcie; przełączenie języka w kroku 1 zmienia cały program
- [ ] kreator: motyw, przeglądarka i zestaw instalują się dopiero po „Zakończ”, zainstalowane programy są pomijane
- [ ] `tools/make-repo.sh` tworzy repozytorium, a `pacman -Sy aetherion-welcome` je widzi
- [ ] program startuje sam po zalogowaniu, a po odznaczeniu przełącznika już nie
- [ ] jasny i ciemny motyw są czytelne, przełącznik PL/EN działa
- [ ] okno hasła pojawia się przy zadaniu administratora, a „Anuluj” przerywa je bez szkód
- [ ] „Wykonaj wszystkie zalecane” przechodzi do końca
- [ ] instalacja jednego programu kończy się plakietką „Zainstalowano”
- [ ] wiadomości Arch pojawiają się w „Narzędziach”
- [ ] po włączeniu Timeshift i utworzeniu konfiguracji podgląd proponuje migawkę
- [ ] sterowniki graficzne: po restarcie pulpit działa
- [ ] naprawy dźwięku, sieci i zegara działają


## 1.0.13 – naprawianie błędów
- Okno „Usługi systemowe” pokazuje te same jednostki, które liczy „Zdrowie systemu” (usługi, sockety, timery, ścieżki, montowania, swap) – koniec z „4 błędy, a w oknie 1”.
- „Napraw wszystkie z błędem” naprawia wszystkie naraz, z jednym pytaniem o hasło (`restart-unit` przyjmuje do 20 jednostek, najpierw sockety, potem usługi).
- Wspólny styl okien (`app/dialogs.*`): podgląd przed wykonaniem, dziennik, usługi, „Zwolnij miejsce”, „.pacnew”, pytania i komunikaty; pasek wyniku pod stroną po każdym zadaniu.
