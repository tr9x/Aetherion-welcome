#include "help.hpp"

#include <cstring>

namespace {

struct Entry {
    const char *key;
    Text text;
};

// Written for someone who has never used Linux: no jargon without a short explanation.
constexpr Entry entries[] = {
    // ---- First steps
    {"Przyspieszenie pacmana",
     {"Pacman to program, który w Arch Linuxie instaluje i aktualizuje wszystkie programy (coś jak sklep z "
      "aplikacjami, tylko bez okienek).\n\nTen krok sprawia, że pobiera kilka plików naraz, pokazuje kolory w "
      "terminalu i wybiera najszybsze serwery. Dzięki temu instalacje i aktualizacje idą szybciej. To "
      "bezpieczne, możesz to zrobić zawsze.",
      "Pacman is the program that installs and updates everything in Arch Linux (think of an app store without "
      "windows).\n\nThis step makes it download several files at once, show colours in the terminal and pick the "
      "fastest servers, so installs and updates are quicker. It is safe and you can do it any time."}},
    {"Pełna aktualizacja systemu",
     {"Arch jest systemem „płynącym”: programy są stale ulepszane i wychodzą ich nowsze wersje. Obraz ISO, z "
      "którego instalowałeś, mógł się już zestarzeć.\n\nTen krok pobiera i instaluje wszystkie nowsze wersje oraz "
      "odświeża klucze, czyli cyfrowe pieczątki pakietów. Trwa od kilku do kilkunastu minut. Nie wyłączaj "
      "komputera w trakcie, a po dużej aktualizacji uruchom go ponownie. Warto robić to regularnie.",
      "Arch is a “rolling” system: programs keep getting newer versions, and the ISO you installed from may "
      "already be out of date.\n\nThis step downloads and installs every newer version and refreshes the keys, "
      "the digital stamps of the packages. It takes a few minutes. Do not switch the computer off meanwhile and "
      "restart it after a big update. Doing it regularly is a good habit."}},
    {"Repozytorium multilib (32-bit)",
     {"Wiele gier (Steam) i program Wine, który uruchamia programy z Windows, to starsze, 32-bitowe aplikacje. "
      "Nowoczesny system jest 64-bitowy, więc potrzebuje dodatkowego źródła programów o nazwie multilib.\n\nWłącz "
      "to, jeśli chcesz grać albo uruchamiać programy z Windows. Jeśli nie, możesz to bezpiecznie pominąć.",
      "Many games (Steam) and Wine, which runs Windows programs, are older 32-bit applications. A modern system "
      "is 64-bit, so it needs an extra source of programs called multilib.\n\nTurn it on if you want to play "
      "games or run Windows programs. Otherwise you can safely skip it."}},
    {"Pomocnik AUR (yay)",
     {"AUR to zbiór programów przygotowanych przez społeczność, których nie ma w oficjalnych repozytoriach (np. "
      "mniej popularne programy). Yay to narzędzie, które je instaluje.\n\nUwaga: nikt oficjalnie nie sprawdza "
      "tych pakietów, więc instaluj tylko to, czemu ufasz. Jako początkujący zwykle tego nie potrzebujesz.",
      "The AUR is a collection of programs made by the community that are not in the official repositories (for "
      "example less popular software). Yay is the tool that installs them.\n\nNote: nobody officially checks "
      "these packages, so install only what you trust. As a beginner you usually do not need this."}},
    {"Zapora sieciowa (ufw)",
     {"Zapora to strażnik Twojej sieci: blokuje próby połączenia z zewnątrz z Twoim komputerem. Przeglądanie "
      "internetu nie jest przez nią utrudnione.\n\nZalecana zwłaszcza na laptopie w publicznych sieciach "
      "(kawiarnia, hotel). Jeśli łączysz się z tym komputerem zdalnie (SSH), najpierw dodaj dla tego wyjątek, "
      "inaczej się odetniesz.",
      "A firewall is a guard for your network: it blocks attempts from outside to connect to your computer. It "
      "does not get in the way of browsing the web.\n\nRecommended especially on a laptop in public networks "
      "(café, hotel). If you connect to this computer remotely (SSH), add an exception for that first, or you "
      "will lock yourself out."}},
    {"Migawki systemu (Timeshift)",
     {"Migawka to „zdjęcie” stanu systemu. Jeśli po aktualizacji coś przestanie działać, możesz wrócić do "
      "wcześniejszego, działającego stanu.\n\nPo instalacji uruchom Timeshift i utwórz pierwszą migawkę, bo sama "
      "instalacja niczego nie zapisuje. Migawki nie zastępują kopii Twoich zdjęć i dokumentów.",
      "A snapshot is a “photo” of the state of the system. If something stops working after an update you can go "
      "back to the earlier working state.\n\nAfter installing, open Timeshift and create the first snapshot, "
      "because installing alone saves nothing. Snapshots do not replace a backup of your photos and documents."}},
    {"Czcionki i kodeki",
     {"Czcionki to kroje liter: bez dobrych czcionek strony i dokumenty wyglądają krzywo albo brakuje znaków. "
      "Kodeki to „tłumacze” formatów: bez nich część filmów i muzyki (np. MP3, MP4) może się nie odtwarzać.\n\n"
      "Zalecane dla każdego.",
      "Fonts are the shapes of letters: without good ones pages and documents look odd or characters are "
      "missing. Codecs are “translators” of formats: without them some videos and music (such as MP3 and MP4) "
      "may not play.\n\nRecommended for everyone."}},
    {"Sterowniki karty graficznej",
     {"Sterownik to program, dzięki któremu system dobrze współpracuje ze sprzętem, tu z kartą graficzną. "
      "Program sprawdza, jaką masz kartę (NVIDIA, AMD albo Intel), i instaluje pasujące sterowniki.\n\nWażne dla "
      "gier i płynnego obrazu. Jeśli wszystko działa dobrze, możesz to pominąć. Po instalacji uruchom komputer "
      "ponownie.",
      "A driver is a program that lets the system work well with hardware, here the graphics card. The program "
      "checks which card you have (NVIDIA, AMD or Intel) and installs the matching drivers.\n\nImportant for "
      "games and smooth graphics. If everything works well you can skip it. Restart the computer afterwards."}},
    {"Flatpak i Flathub",
     {"Flatpak to drugi sposób instalowania programów: każdy działa w osobnej „piaskownicy”, więc jest odizolowany "
      "od reszty systemu. Flathub to największy sklep z takimi programami.\n\nDzięki temu dostaniesz programy, "
      "których nie ma w repozytoriach (np. Spotify). Po włączeniu możesz je przeglądać w aplikacji Discover albo "
      "wybierać w „Instalatorze programów”.",
      "Flatpak is a second way to install programs: each one runs in its own “sandbox”, isolated from the rest of "
      "the system. Flathub is the biggest store of such programs.\n\nIt gives you programs missing from the "
      "repositories (such as Spotify). Once enabled, browse them in Discover or pick them in the Software "
      "Installer."}},
    {"Wykonaj wszystkie zalecane",
     {"Uruchamia po kolei wszystkie kroki oznaczone jako zalecane, których jeszcze nie wykonałeś. Kroki "
      "opcjonalne (multilib, yay, sterowniki, Flatpak) są pomijane.\n\nProgram najpierw pokaże podsumowanie "
      "tego, co zrobi, i poprosi o hasło administratora. Możesz to przerwać przyciskiem stop w dolnym panelu.",
      "Runs, one after another, every step marked as recommended that you have not done yet. Optional steps "
      "(multilib, yay, drivers, Flatpak) are skipped.\n\nThe program first shows a summary of what it will do and "
      "asks for the administrator password. You can interrupt it with the stop button in the bottom panel."}},

    // ---- Troubleshooting
    {"Błędy kluczy PGP",
     {"Pakiety są podpisane cyfrowo, jak pieczątką autentyczności. Gdy klucze na komputerze są stare (zwykle po "
      "instalacji ze starego ISO), system odmawia instalacji i pisze o „uszkodzonym pakiecie”.\n\nTa naprawa "
      "odświeża klucze. Potem wykonaj pełną aktualizację systemu.",
      "Packages are digitally signed, like a stamp of authenticity. When the keys on the computer are old "
      "(usually after installing from an old ISO) the system refuses to install and talks about a “corrupted "
      "package”.\n\nThis fix refreshes the keys. Run a full system upgrade afterwards."}},
    {"Zablokowana baza pacmana",
     {"Gdy pacman zostanie przerwany (np. zabraknie prądu), zostawia „kłódkę” i kolejne instalacje kończą się "
      "błędem „unable to lock database”.\n\nNaprawa zdejmuje kłódkę, ale tylko wtedy, gdy żaden menedżer "
      "pakietów (pacman, Discover) już nie działa, żeby niczego nie uszkodzić.",
      "When pacman is interrupted (for example by a power cut) it leaves a “padlock” behind and the next "
      "installs fail with “unable to lock database”.\n\nThe fix removes the padlock, but only if no package "
      "manager (pacman, Discover) is running any more, so nothing gets damaged."}},
    {"Błędy 404 i wolne serwery",
     {"Programy są pobierane z wielu serwerów na świecie. Czasem któryś jest wolny albo nie ma na nim "
      "potrzebnego pliku (błąd 404, „file not found”).\n\nNaprawa wybiera nowe, najszybsze serwery i odświeża "
      "listę programów.",
      "Programs are downloaded from many servers around the world. Sometimes one is slow or lacks a needed file "
      "(error 404, “file not found”).\n\nThe fix picks new, fastest servers and refreshes the list of "
      "programs."}},
    {"Brak dźwięku (PipeWire)",
     {"PipeWire to program zarządzający dźwiękiem w systemie. Gdy się nie uruchomi albo zawiesi, nie słychać "
      "niczego.\n\nNaprawa włącza go i restartuje. Zanim jej użyjesz, sprawdź, czy głośniki lub słuchawki nie "
      "są wyciszone.",
      "PipeWire is the program that manages sound in the system. When it does not start or hangs, you hear "
      "nothing.\n\nThe fix turns it on and restarts it. Before using it, check that your speakers or "
      "headphones are not muted."}},
    {"Brak sieci, Wi-Fi lub Bluetooth",
     {"Włącza usługi odpowiedzialne za internet (Wi-Fi i kabel) oraz Bluetooth, jeśli z jakiegoś powodu są "
      "wyłączone. Pomaga, gdy po instalacji nie widać żadnych sieci.\n\nJeśli to nie pomoże, sprawdź „Diagnozę "
      "Wi-Fi” w Narzędziach.",
      "Turns on the services in charge of the internet (Wi-Fi and cable) and Bluetooth if they were switched "
      "off for some reason. Helps when no networks show up after installing.\n\nIf it does not help, try the "
      "Wi-Fi diagnosis in Tools."}},
    {"Zegar przy dual-boot z Windows",
     {"Dual-boot to dwa systemy na jednym komputerze. Windows trzyma czas komputera w czasie lokalnym, a Linux "
      "w uniwersalnym (UTC), więc po przełączaniu godzina różni się o 1–2 godziny.\n\nPrzycisk ustawia Linuksa "
      "tak jak Windows. Gdybyś później usunął Windows, wróć do UTC.",
      "Dual boot means two systems on one computer. Windows keeps the computer's time as local time while Linux "
      "uses universal time (UTC), so after switching the time is 1–2 hours off.\n\nThe button makes Linux behave "
      "like Windows. If you remove Windows later, switch back to UTC."}},
    {"Pliki .pacnew po aktualizacji",
     {"Gdy aktualizacja przynosi nową wersję pliku ustawień, który kiedyś zmieniłeś, pacman nie nadpisuje "
      "Twojej wersji. Zapisuje nową obok, z końcówką .pacnew.\n\nPrzycisk otwiera terminal z narzędziem pacdiff, "
      "w którym porównasz obie wersje. Jeśli nic nie zmieniałeś ręcznie, zwykle można przyjąć nową.",
      "When an update brings a new version of a settings file you once changed, pacman does not overwrite your "
      "version. It saves the new one next to it with a .pacnew ending.\n\nThe button opens a terminal with the "
      "pacdiff tool where you compare both. If you never edited anything by hand, accepting the new one is "
      "usually fine."}},
    {"Brak miejsca na dysku",
     {"Czyści pamięć podręczną, czyli stare kopie pobranych programów, które zajmują dużo miejsca. Zostawia "
      "po jednej, najnowszej wersji.\n\nJeśli się zgodzisz, usunie też pakiety, których nic już nie potrzebuje. "
      "Twoje zdjęcia i dokumenty nie są ruszane.",
      "Cleans the cache, that is old copies of downloaded programs that take a lot of space. It keeps the one "
      "newest version.\n\nIf you agree it also removes packages nothing needs any more. Your photos and "
      "documents are not touched."}},
    {"Odświeżenie pulpitu i ikon",
     {"Pomaga, gdy z menu zniknęły programy lub ikony albo panel na dole przestał reagować. Odbudowuje listę "
      "programów i uruchamia pulpit od nowa.\n\nOtwarte programy zostają, ale pulpit na chwilę zniknie.",
      "Helps when programs or icons vanished from the menu or the bottom panel stopped responding. It rebuilds "
      "the list of programs and restarts the desktop.\n\nOpen programs stay, but the desktop disappears for a "
      "moment."}},

    // ---- System health
    {"Usługi systemowe",
     {"Usługi to programy działające w tle, np. internet czy dźwięk. Tu zobaczysz, czy któraś z nich nie "
      "uruchomiła się poprawnie. Zielone znaczy, że wszystko jest w porządku.",
      "Services are programs that run in the background, such as the internet or sound. Here you see whether one "
      "of them failed to start. Green means everything is fine."}},
    {"Błędy w dzienniku od startu",
     {"System zapisuje wszystko, co się dzieje, w dzienniku. Kilka błędów to normalne, bo wiele z nich jest "
      "nieszkodliwych. Dużo powtarzających się może wskazywać problem. Wtedy zrób raport diagnostyczny w "
      "Narzędziach i poproś kogoś o pomoc.",
      "The system writes down everything that happens in a journal. A few errors are normal because many are "
      "harmless. Many repeating ones may point to a problem; then make a diagnostic report in Tools and ask "
      "someone for help."}},
    {"Restart systemu",
     {"Po aktualizacji jądra (głównego rdzenia systemu) nowa wersja zaczyna działać dopiero po ponownym "
      "uruchomieniu komputera. Tu zobaczysz, czy warto go zrestartować.",
      "After the kernel (the core of the system) is updated, the new version only starts working after the "
      "computer is restarted. Here you see whether a restart is worthwhile."}},
    {"Miejsce na dysku",
     {"Pokazuje, ile wolnego miejsca zostało. Gdy jest go mniej niż kilka GB, aktualizacje mogą się nie "
      "udać. Pomoże „Brak miejsca na dysku” w Rozwiązywaniu problemów.",
      "Shows how much free space is left. With less than a few GB, updates may fail. “Disk is full” in "
      "Troubleshooting helps."}},
    {"Ostatnia aktualizacja",
     {"Pokazuje, kiedy ostatnio aktualizowałeś system. W Arch Linuxie warto robić to co kilka tygodni, bo "
      "poprawki zabezpieczeń wychodzą stale.",
      "Shows when you last updated the system. In Arch Linux it is worth doing every few weeks because security "
      "fixes keep coming."}},
    {"Pliki .pacnew",
     {"To nowe wersje plików ustawień, które pacman zostawił po aktualizacji, nie nadpisując Twoich. Liczba "
      "większa od zera oznacza, że jest coś do przejrzenia, co zrobisz w Rozwiązywaniu problemów.",
      "These are new versions of settings files that pacman left after an update without overwriting yours. A "
      "number above zero means there is something to review, which you do in Troubleshooting."}},
    {"Osierocone pakiety",
     {"To programy zainstalowane tylko jako dodatek do czegoś, czego już nie ma, więc nic ich nie potrzebuje. "
      "Zajmują miejsce, więc można je usunąć w Rozwiązywaniu problemów, w „Brak miejsca na dysku”.",
      "These are programs installed only as an add-on to something that is gone, so nothing needs them. They "
      "take up space and can be removed in Troubleshooting under “Disk is full”."}},
    {"Migawki (Timeshift)",
     {"Migawka to „zdjęcie” systemu, do którego możesz wrócić po nieudanej aktualizacji. Utwórz ją przed "
      "większą zmianą. Przywracanie robisz w oknie Timeshift: wymaga restartu i wyboru migawki.",
      "A snapshot is a “photo” of the system you can return to after a bad update. Create one before a big "
      "change. Restoring is done in the Timeshift window: it needs a restart and a choice of snapshot."}},
    {"Powiadomienia o aktualizacjach",
     {"Mała ikonka przy zegarze co 6 godzin sprawdza, czy są nowe aktualizacje, i daje Ci znać. Nic nie "
      "instaluje samo, tylko informuje. Zamknięcie okna programu chowa go do tej ikonki.",
      "A small icon next to the clock checks every 6 hours whether updates are available and lets you know. It "
      "never installs anything by itself. Closing the program window hides it to that icon."}},
    {"Historia zmian pakietów",
     {"Lista tego, co ostatnio instalowałeś, aktualizowałeś i usuwałeś, najnowsze na górze. Przydaje się, gdy "
      "zastanawiasz się, po czym coś przestało działać. Program niczego tu nie cofa, do tego służą migawki.",
      "A list of what you recently installed, updated and removed, newest first. Handy when you wonder what "
      "broke something. The program does not undo anything here; snapshots are for that."}},

    // ---- Tools
    {"Kreator pierwszego uruchomienia",
     {"Prowadzi przez kilka prostych pytań: język, jasny lub ciemny wygląd, przeglądarka i gotowe zestawy "
      "programów. Nic się nie zmieni, dopóki nie klikniesz „Zakończ”. Możesz go uruchomić ponownie, kiedy "
      "chcesz.",
      "Walks you through a few simple questions: language, light or dark look, browser and ready-made software "
      "bundles. Nothing changes until you press Finish. You can start it again whenever you like."}},
    {"Drukarka",
     {"CUPS to system drukowania w Linuksie. Ten przycisk instaluje go i włącza, także drukowanie do plików "
      "PDF. Samą drukarkę dodasz potem w ustawieniach KDE (przycisk obok). Wiele drukarek USB i sieciowych "
      "znajdzie się tam samo.",
      "CUPS is the printing system of Linux. This button installs and enables it, including printing to PDF "
      "files. You add the printer itself afterwards in KDE settings (the button next to it). Many USB and "
      "network printers are found there automatically."}},
    {"Bluetooth",
     {"Instaluje obsługę Bluetooth i ją uruchamia. Potem w ustawieniach KDE (przycisk obok) sparujesz "
      "słuchawki, myszkę albo telefon. Przydatne, gdy ikony Bluetooth w ogóle nie ma.",
      "Installs Bluetooth support and starts it. Afterwards, in KDE settings (the button next to it), you pair "
      "headphones, a mouse or a phone. Useful when there is no Bluetooth icon at all."}},
    {"Diagnoza Wi-Fi",
     {"Niczego nie zmienia, tylko sprawdza i wypisuje w dolnym panelu: czy Wi-Fi nie jest zablokowane (np. "
      "przełącznikiem w laptopie), jaką masz kartę sieciową i jaki jest stan połączeń. Nazwę karty możesz "
      "wyszukać w Arch Wiki albo pokazać komuś, kto pomaga.",
      "Changes nothing, it only checks and prints in the bottom panel: whether Wi-Fi is blocked (for example "
      "by a switch on the laptop), which network card you have and the state of the connections. You can look "
      "the card name up in the Arch Wiki or show it to someone who is helping."}},
    {"Laptop: zasilanie",
     {"Dodaje profile zasilania: oszczędny (dłuższa praca na baterii), zrównoważony i wydajny. Przełączasz je "
      "w menu baterii przy zegarze. Limit ładowania baterii ustawisz w ustawieniach KDE.",
      "Adds power profiles: power saver (longer battery life), balanced and performance. You switch them in "
      "the battery menu next to the clock. You set the battery charge limit in KDE settings."}},
    {"Wiadomości o Aetherion Linux",
     {"Ogłoszenia twórców dystrybucji: nowe wersje, ważne zmiany i porady.",
      "Announcements from the distribution's authors: new versions, important changes and tips."}},
    {"Wiadomości Arch Linuxa",
     {"Arch czasem wymaga ręcznej czynności po aktualizacji i informuje o tym w wiadomościach (po angielsku). "
      "Przeczytaj je przed większą aktualizacją, żeby nic Cię nie zaskoczyło.",
      "Arch sometimes needs a manual step after an update and announces it in its news (in English). Read it "
      "before a big update so nothing catches you by surprise."}},
    {"Raport diagnostyczny",
     {"Zbiera w jeden tekst informacje o Twoim komputerze i systemie. Wkleisz go, gdy prosisz o pomoc na "
      "forum. Nic nie jest nigdzie wysyłane. Nazwę użytkownika i komputera program stara się ukryć, ale "
      "przeczytaj raport, zanim go opublikujesz.",
      "Collects information about your computer and system into one text. You paste it when asking for help "
      "on a forum. Nothing is sent anywhere. The program tries to hide your user and computer name, but read "
      "the report before you publish it."}},
    {"Wygląd pulpitu",
     {"Przełącza całe środowisko między jasnymi a ciemnymi kolorami i pozwala wybrać własną tapetę. Wszystko "
      "można w każdej chwili zmienić z powrotem.",
      "Switches the whole desktop between light and dark colours and lets you choose your own wallpaper. "
      "Everything can be changed back at any time."}},

    // ---- Wizard and status bar
    {"Jasny motyw",
     {"Jasne tło okien i menu. Dobre w dzień i w jasnym pokoju.",
      "A light background for windows and menus. Good by day and in a bright room."}},
    {"Ciemny motyw",
     {"Ciemne tło okien i menu. Mniej męczy oczy wieczorem i oszczędza baterię na ekranach OLED.",
      "A dark background for windows and menus. Easier on the eyes in the evening and saves battery on OLED "
      "screens."}},
    {"Zostaw bez zmian",
     {"Wygląd pulpitu zostaje taki, jaki jest teraz. Zmienisz go później w Narzędziach.",
      "The desktop look stays as it is now. You can change it later in Tools."}},
    {"Nie instaluj przeglądarki",
     {"Wybierz to, jeśli przeglądarkę już masz albo wolisz wybrać ją później w Instalatorze programów.",
      "Pick this if you already have a browser or prefer to choose one later in the Software Installer."}},
    {"Uruchamiaj Centrum Powitalne przy starcie systemu",
     {"Gdy to zaznaczone, to okno pojawia się samo po każdym zalogowaniu. Odznacz, gdy już wszystko "
      "skonfigurowałeś. Program zawsze znajdziesz w menu aplikacji.",
      "When ticked, this window opens by itself after every login. Untick it once everything is set up. You "
      "can always find the program in the application menu."}},
};

} // namespace

Text helpFor(const Text &title)
{
    for (const Entry &entry : entries)
        if (std::strcmp(entry.key, title.pl) == 0)
            return entry.text;
    return {};
}
