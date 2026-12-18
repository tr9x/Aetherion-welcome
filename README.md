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
- [ ] program startuje sam po zalogowaniu, a po odznaczeniu przełącznika już nie
- [ ] jasny i ciemny motyw są czytelne, przełącznik PL/EN działa
- [ ] okno hasła pojawia się przy zadaniu administratora, a „Anuluj” przerywa je bez szkód
- [ ] „Wykonaj wszystkie zalecane” przechodzi do końca
- [ ] instalacja jednego programu kończy się plakietką „Zainstalowano”
- [ ] wiadomości Arch pojawiają się w „Narzędziach”
- [ ] po włączeniu Timeshift i utworzeniu konfiguracji podgląd proponuje migawkę
- [ ] sterowniki graficzne: po restarcie pulpit działa
- [ ] naprawy dźwięku, sieci i zegara działają
