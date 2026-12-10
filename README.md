# Outrun the Blaze

Simulator interactiv de dispecerat aerian pentru intervenții la incendii de pădure.
Utilizatorul coordonează o flotă de aeronave pe o hartă hexagonală: le trimite la lac
pentru alimentare, lansează apă sau retardant peste focare și le aduce înapoi la bază
înainte să rămână fără combustibil sau să le prindă vântul. Focul se extinde în funcție
de vânt, de umiditate și de tipul terenului.

### Misiunile

Datele misiunilor (harta, flota, focurile, vântul și schimbările lui) se citesc din
`assets/missions.json`.

| # | Misiune | Dificultate | Flota | Ce o face grea |
|---|---|---|---|---|
| 1 | Lacul Liniștit | ușor | 2 hidroavioane | un singur foc, lacul aproape de bază |
| 2 | Valea Vântului | mediu | 3 hidroavioane, 1 elicopter | două focuri la capete opuse, un șir de munți |
| 3 | Seceta pe Vale | greu | 2 hidroavioane, 1 avion greu, 1 avion cu retardant | pădure mai uscată, vânt mai puternic, munții despart lacul de focul din nord |

### Flota

| Tip (`type` în JSON) | Clasă | Ce face deasupra țintei | De unde ia încărcătura |
|---|---|---|---|
| hidroavion (`scooper`) | `WaterScooper` | aruncă apă pe sectorul care arde | din lac |
| elicopter (`helicopter`) | `BucketHelicopter` | aruncă apă și udă sectorul, care nu mai ia foc 3 pași | din lac |
| avion cu retardant (`retardant`) | `RetardantTanker` | protejează o pădure încă neatinsă, ca focul să se oprească acolo | doar de la bază |
| avion greu (`heavy`) | `HeavyTanker` | aruncă apă pe ținta care arde și câte jumătate din cantitate pe fiecare vecin care arde | doar de la bază |

Fiecare aeronavă are capacitate, limită de vânt, viteză (1–3 sectoare pe pas) și
combustibil proprii, toate din JSON. Indicativul primește automat un număr (`Dipper-1`, `Cabbie-2`, ...).

### Comenzi

| Comandă | Ce face | Trece timpul? |
|---|---|---|
| `send <avion> <rând> <coloană>` | trimite aeronava pe un sector; avertizează dacă nu are combustibil dus-întors | nu |
| `recall <avion>` | o întoarce la bază | nu |
| `wait <pași>` | rulează simularea pas cu pas | **da** |
| `info <avion>` | combustibilul rămas și cât de departe ajunge cu el, pe ruta reală | nu |
| `forecast` | toate schimbările de vânt care urmează și ce aeronave vor fi oprite de ele | nu |
| `map` | harta cu fiecare aeronavă desenată prin numărul ei | nu |
| `status` | limitele de vânt, bazele, rezervoarele și combustibilul întregii flote | nu |
| `help` | toate comenzile, simbolurile, stările și regulile | nu |
| `exit` | abandonează misiunea, fără scor, și te întoarce la meniul de misiuni | nu |

`send` și `recall` doar dau ordine: aeronavele se mișcă abia la următorul `wait`.
Numărul aeronavei e cel din lista flotei (`0`, `1`, ...), iar rândul și coloana se citesc
de pe marginile hărții.

### Harta

```
     0   1   2   3   4 ...
 0   S   S   P   M   P
 1     S   ~   ~   M   P
 2   P   P   P   M   D
```

| Simbol | Teren | Comportament |
|---|---|---|
| `P` | pădure | arde normal |
| `D` | pădure deasă | arde de două ori mai mult |
| `I` | iarbă | ia foc ușor și arde repede |
| `S` | stâncă | nu arde |
| `M` | munte | nu arde și **nicio aeronavă nu zboară peste el** |
| `~` | lac | aici se alimentează hidroavioanele și elicopterele |
| `C` | cabană | dacă arde, misiunea e pierdută |
| `W` / `R` | pădure udă / cu retardant | lăsate de elicopter / de avionul cu retardant |
| `*` / `#` | arde / ars complet | |

Rândurile impare sunt decalate pentru că sectoarele sunt hexagoane: fiecare are 6 vecini.

### Reguli

- **Mișcare:** fiecare aeronavă parcurge pe pas atâtea sectoare cât îi e viteza, pe cel mai
  scurt drum care ocolește munții (căutare în lățime, BFS). Dacă ținta e un munte sau e
  închisă de munți, comanda e refuzată.
- **Combustibil:** 1 pe sector zburat și 1 pe fiecare pas petrecut în aer deasupra țintei.
  La bază se realimentează cu un sfert din rezervor pe pas. O aeronavă care rămâne fără
  combustibil în aer se prăbușește; dispeceratul anunță „BINGO FUEL” când combustibilul rămas
  ajunge cât drumul până la bază plus o rezervă de 2.
- **Apă:** un foc proaspăt se stinge dintr-o singură aruncare; unul vechi are nevoie de mai multe.
- **Focul** se întinde la sectoarele vecine, mai repede în direcția în care bate vântul și
  mai încet când umiditatea pădurii e mare.
- **Vântul** se schimbă pe parcursul misiunii; prognoza din antet arată următoarea schimbare,
  iar `forecast` le arată pe toate.
- **Pericol:** fiecare aeronavă are o limită de vânt. La bază e în siguranță (rămâne la sol),
  dar **în aer se prăbușește** dacă vântul trece de limită, iar o aeronavă prăbușită nu mai
  primește comenzi. Dispeceratul te avertizează când vântul ajunge la 80% din limită.
- **Câștigi** dacă stingi toate focurile sau reziști până la limita de timp.
- **Pierzi** dacă arde cabana sau se pierde peste 25% din pădure.

### Scor și statistici

Pornești de la 1000 de puncte: −20 pentru fiecare sector pierdut, −150 pentru fiecare
aeronavă prăbușită, +10 pentru fiecare pas rămas până la limita de timp. O misiune pierdută
are scorul 0. Cel mai bun scor al fiecărei misiuni se salvează în `scores.json`.

La final, raportul afișează și un tabel cu statisticile fiecărei aeronave (sectoare zburate,
curse, litri aruncați, combustibil consumat) și aeronava misiunii.

### Organizarea codului

- `app/main.cpp` — meniul, citirea comenzilor și tratarea excepțiilor (`try`/`catch` pe `GameError`)
- `include/` — interfața publică a bibliotecii, `src/` — implementarea ei
- ierarhia de aeronave: baza abstractă `Aircraft` (interfață non-virtuală `describe` →
  `printDetails` virtual, `doWorkOnStation` pur virtual, `clone`) și derivatele
  `WaterScooper`, `BucketHelicopter`, `RetardantTanker` și `HeavyTanker` (derivata nouă de la final)
- `AirOpsDispatcher` ține flota ca `std::vector<std::unique_ptr<Aircraft>>`, are constructor de copiere
  cu `clone` și `operator=` cu copy-and-swap; folosește `dynamic_cast` ca să avertizeze când
  retardantul e trimis peste un foc
- `AircraftFactory::fromJson` (funcție `static`) construiește aeronava potrivită după câmpul `type`;
  contorul `static` din `Aircraft` dă numerele din indicative
- excepțiile: `GameError` (derivată din `std::runtime_error`) cu `DataFileError`, `InvalidSetupError`,
  `CommandError` și `SimulationError`

### Important!

Aveți voie cu agenți care generează cod doar dacă păstrați AGENTS.md și de `.internal/` *pe toată durata semestrului*.
Știm că se poate trișa foarte ușor. Ideea nu este să învățați să trișați mai bine, ci să înțelegeți ce faceți.
Codul generat pus "ca să fie"/pe care nu îl înțelegeți nu se punctează.

Codul din proiect trebuie să poată fi ușor de înțeles și de modificat de către altcineva. Pentru detalii, veniți la ore.

O cerință nu se consideră îndeplinită dacă este realizată doar prin cod generat.

- **Fără cod de umplutură/fără sens!**
- **Fără copy-paste!**
- **Fără variabile globale!**
- **Fără atribute publice!**
- **Fără date în cod!** Datele vor fi citite din fișier, rețea sau bază de date, aveți exemple destule.
- **Obligatoriu** fișiere cu date mai multe din care să citiți, obligatoriu cu biblioteci externe: fișiere (local sau server) sau baze de date
- obligatoriu (TBD) să integrați cel puțin două biblioteci externe pe lângă cele pentru stocare

**NOU!** Livrabile pentru toate temele:
- aplicație
- bibliotecă
- interfața publică pentru bibliotecă

### Tema 0

- [x] Nume proiect (poate fi schimbat ulterior)
- [x] Scurtă descriere a temei alese, ce v-ați propus să implementați

## Tema 1

#### Cerințe
- [x] definirea a minim **3-4 clase** folosind compunere cu clasele definite de voi; moștenirile nu se iau în considerare aici
- [x] constructori de inițializare cu parametri pentru fiecare clasă
- [x] pentru o aceeași (singură) clasă: constructor de copiere, `operator=` de copiere, destructor
<!-- - [ ] pentru o altă clasă: constructor de mutare, `operator=` de mutare, destructor -->
<!-- - [ ] pentru o altă clasă: toate cele 5 funcții membru speciale -->
- [x] `operator<<` pentru **toate** clasele pentru afișare (`std::ostream`) folosind compunere de apeluri cu `operator<<`
- [x] cât mai multe `const` (unde este cazul) și funcții `private`
- [x] implementarea a minim 3 funcții membru publice pentru funcționalități netriviale specifice temei alese, dintre care cel puțin 1-2 funcții mai complexe
  - nu doar citiri/afișări sau adăugat/șters elemente într-un/dintr-un vector
- [x] scenariu de utilizare **cu sens** a claselor definite:
  - crearea de obiecte și apelarea tuturor funcțiilor membru publice în main
  - vor fi adăugate în fișierul `tastatura.txt` DOAR exemple de date de intrare de la tastatură (dacă există) pentru a acoperi cât mai multe cazuri; dacă aveți nevoie de date din fișiere, creați alte fișiere separat
- [x] minim 52-60% din codul propriu să fie C++, adică să aveți mai mult cod decât ce e inclus în template; testele nu se pun, nu vă luați după procentajul din interfața web; detalii la ore
- [x] `.gitattributes` configurat corect (nu trebuie făcute modificări aici)
- [x] tag de `git`: de exemplu `v0.1`
- [x] serviciu de integrare continuă (CI) cu **toate bifele**; exemplu: GitHub Actions
- [ ] code review #1 2 proiecte

## Tema 2

#### Cerințe
- [x] separarea codului din clase în `.h` (sau `.hpp`) și `.cpp`
- [x] moșteniri:
  - minim o clasă de bază și **3 clase derivate** din aceeași ierarhie; cele 3 derivate moștenesc aceeași clasă de bază
  - ierarhia trebuie să fie cu bază proprie, nu derivată dintr-o clasă predefinită
  - [x] funcții virtuale (pure) apelate prin pointeri de bază din clasa care conține atributul de tip pointer de bază
    - minim o funcție virtuală va fi **specifică temei** (i.e. nu simple citiri/afișări sau preluate din biblioteci i.e. draw/update/render)
    - constructori virtuali (clone): sunt necesari, dar nu se consideră funcții specifice temei
    - afișare virtuală, interfață non-virtuală
  - [x] apelarea constructorului din clasa de bază din constructori din derivate
  - [x] clasă cu atribut de tip pointer la o clasă de bază cu derivate; aici apelați funcțiile virtuale prin pointer de bază, eventual prin interfața non-virtuală din bază
    - [x] suprascris cc/op= pentru copieri/atribuiri corecte, copy and swap
    - [x] `dynamic_cast`/`std::dynamic_pointer_cast` pentru downcast cu sens
    - [x] smart pointers (recomandat, opțional)
- [x] excepții
  - [x] ierarhie proprie cu baza `std::exception` sau derivată din `std::exception`; minim **3** clase pentru erori specifice distincte
    - clasele de excepții trebuie să trateze categorii de erori distincte (exemplu de erori echivalente: citire fișiere cu diverse extensii)
  - [x] utilizare cu sens: de exemplu, `throw` în constructor (sau funcție care întoarce un obiect), `try`/`catch` în `main`
  - această ierarhie va fi complet independentă de ierarhia cu funcții virtuale
- [x] funcții și atribute `static`
- [x] STL
- [x] cât mai multe `const`
- [x] funcții *de nivel înalt*, de eliminat cât mai mulți getters/setters/funcții low-level
- [x] minim 75-78% din codul propriu să fie C++; testele nu se pun, nu vă luați după procentajul din interfața web
- [x] la sfârșit: commit separat cu adăugarea unei noi clase derivate fără a modifica restul codului, **pe lângă cele 3 derivate deja adăugate** din aceeași ierarhie
  - noua derivată nu poate fi una existentă care a fost ștearsă și adăugată din nou
  - noua derivată va fi integrată în codul existent (adică va fi folosită, nu adăugată doar ca să fie)
- [x] tag de `git` pe commit cu **toate bifele**: de exemplu `v0.2`
- [ ] code review #2 2 proiecte

## Tema 3

#### Cerințe
- [ ] 2 șabloane de proiectare (design patterns)
- [ ] o clasă șablon cu sens; minim **2 instanțieri**
  - [ ] preferabil și o funcție șablon (template) cu sens; minim 2 instanțieri
- [ ] minim 80-90% din codul propriu să fie C++; testele nu se pun, nu vă luați după procentajul din interfața web
<!-- - [ ] o specializare pe funcție/clasă șablon -->
- [ ] tag de `git` pe commit cu **toate bifele**: de exemplu `v0.3` sau `v1.0`
- [ ] code review #3 2 proiecte

## Instrucțiuni de compilare

Proiectul este configurat cu CMake.

Instrucțiuni pentru terminal:

1. Pasul de configurare
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
# sau ./scripts/cmake.sh configure
```

Sau pe Windows cu GCC folosind Git Bash:
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -G Ninja
# sau ./scripts/cmake.sh configure -g Ninja
```

Pentru a configura cu ASan, avem opțiunea `-DUSE_ASAN=ON` (nu merge pe Windows cu GCC):
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DUSE_ASAN=ON
# sau ./scripts/cmake.sh configure -e "-DUSE_ASAN=ON"
```


La acest pas putem cere să generăm fișiere de proiect pentru diverse medii de lucru.


2. Pasul de compilare
```sh
cmake --build build --config Debug --parallel 6
# sau ./scripts/cmake.sh build
```

Cu opțiunea `parallel` specificăm numărul de fișiere compilate în paralel.

3. Pasul de testare
```sh
ctest --test-dir build -C Debug --output-on-failure
# sau ./scripts/cmake.sh test
```

Testele sunt **condiție, nu punctaj**: CI verde include și testele. Nu se punctează nici numărul
lor, nici acoperirea (coverage). Testați logica de domeniu din `src/`, prin interfața publică din
`include/`, fără `std::cin` și fără căi absolute. Ce e greu de testat — UI complex, evenimente
aleatoare, un server real — rămâne în `app/` și se verifică prin smoke tests și la demo.

4. Pasul de instalare (opțional)
```sh
cmake --install build --config Debug --prefix install_dir
# sau ./scripts/cmake.sh install
```

Vezi și [`scripts/cmake.sh`](scripts/cmake.sh).

Observație: folderele `build/` și `install_dir/` sunt adăugate în fișierul `.gitignore` deoarece
conțin fișiere generate și nu ne ajută să le versionăm.

## Instrucțiuni pentru a rula executabilul

Există mai multe variante:

1. Din directorul de build (implicit `build`). Executabilul se află la locația `./build/oop_main` după ce a fost rulat pasul de compilare al proiectului (`./scripts/cmake.sh build` - pasul 2 de mai sus).

```sh
./build/oop_main
```

2. Din directorul `install_dir`. Executabilul se află la locația `./install_dir/bin/oop_main` după ce a fost rulat pasul de instalare (`./scripts/cmake.sh install` - pasul 4 de mai sus).

```sh
./install_dir/bin/oop_main
```

3. Rularea programului folosind Valgrind se poate face executând script-ul `./scripts/run_valgrind.sh` din rădăcina proiectului. Pe Windows acest script se poate rula folosind WSL (Windows Subsystem for Linux). Valgrind se poate rula în modul interactiv folosind: `RUN_INTERACTIVE=true ./scripts/run_valgrind.sh`

Implicit, nu se rulează interactiv, iar datele pentru `std::cin` sunt preluate din fișierul `tastatura.txt`.

```sh
RUN_INTERACTIVE=true ./scripts/run_valgrind.sh
# sau
./scripts/run_valgrind.sh
```

Valgrind rulează și testele.

4. Pentru a rula executabilul folosind ASan, este nevoie ca la pasul de configurare (vezi mai sus) să fie activat acest sanitizer. Ar trebui să meargă pe macOS și Linux. Pentru Windows, ar merge doar cu MSVC (nerecomandat).

Comanda este aceeași ca la pasul 1 sau 2. Nu merge combinat cu Valgrind.

```sh
./build/oop_main
./build/oop_test
# sau
./install_dir/bin/oop_main
./install_dir/bin/oop_test
```

## License

The project is licensed under [AGPLv3](LICENSE).

The [template repository](https://github.com/mcmarius/oop-template) itself is licensed under [Unlicense](LICENSE.template).

## Resurse
- [Hexagonal Grids — Red Blob Games](https://www.redblobgames.com/grids/hexagons/), secțiunile „Offset coordinates" și „Distances": tabelele de vecini și calculul distanței din `src/HexCoord.cpp`
- [Introduction to the A* Algorithm — Red Blob Games](https://www.redblobgames.com/pathfinding/a-star/introduction.html), secțiunea „Breadth First Search": căutarea rutei care ocolește munții din `ForestMap::findRoute` (`src/ForestMap.cpp`)
- [nlohmann/json](https://github.com/nlohmann/json) v3.12.0 (licență MIT, în `ext/include/json/`): citirea datelor misiunii din `assets/missions.json`