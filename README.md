# Täkäntä 0.2.0

Kahdeksanääninen stereosyntetisaattori. Kuvio ohjaa loimen ja kuteen sekoitusta erikseen jokaiselle 16 osasävelelle. Soita pitkä sointu ja muuta lähdettä kesken äänen. Aloitusääni on **Jousisto + Hengitys**. Kello on valittavissa erikseen.

## Soittaminen

Valitse loimi ja kude itsenäisesti. Molemmissa valikoissa on 15 vaihtoehtoa, yhteensä 225 järjestettyä paria. Okra painottaa loimea ja turkoosi kudetta kaksivärisissä kuvioissa. Kontrasti nollassa molempien osuus on yhtä suuri. Kontrasti täysillä seuraa kuviota. Yhteinen kello etenee vapaasti 32 rivin kierroksia. Nopeudella 4 kierros kestää kahdeksan sekuntia. Häntä säätää vapautuksen kestoa, Taso ohjaa pehmeälle rajoittimelle tulevaa ääntä. Aktiivisen äänen generaattorinvaihdossa on 12 ms:n ristihäivytys.

| Loimi ja kude | Kokeile | Mitä kuunnella |
|---|---|---|
| Jousisto ja Hengitys | Aallot, 1,5 riviä/s, häntä 4 s | Hitaasti nousevat, aavistuksen epävireiset osasävelet ja kohiseva ilmavirta |
| Saha ja Kantti | Toimikas, 8 riviä/s | Parilliset osasävelet ilmestyvät ja katoavat |
| Urut ja Vaski | Salmiakki, 3 riviä/s | Urkupillien rekisterit ja pehmeä vaskien aluke |
| Säröbasso ja Puu | Solut 110, 12 riviä/s | Lyhyt kopautus ja täyteläinen basso |
| Vokaali ja Kuiskaus | Medaljonki 30, 2 riviä/s | Samoilla formanteilla soiva ääni ja huokaus |
| Ontto ja Prisma | Matto 90, 5 riviä/s | Kaksi erilaista harmonista spektriä |
| Kielipilli ja Kello | Salmiakki, 3 riviä/s | Alkuperäisen version pari |

### Omat aallot

Kummankin lähteen **Tuo WAV** lukee yhden kokonaisen aaltojakson vasemmasta kanavasta (34–65 536 näytettä). Tee esimerkiksi 2 048 näytteen pituinen yksijaksoinen WAV. Ohjelma laskee siitä 16 ensimmäisen harmonisen osasävelen suhteelliset voimakkuudet ja valitsee Oma WAV -lähteen. Vaihe, tasakomponentti ja loppuspektri jäävät pois. Pitkien PCM-äänitteiden toisto tai perustaajuuden tunnistus ei kuulu tähän tuontiin. Ennen ensimmäistä tuontia Oma WAV on sini.

Molemmat spektrit, lähdevalinnat ja säätimet tallentuvat isännän projektiin. Alkuperäisiä WAV-tiedostoja ei tarvita projektin avaamisessa. Spektrin voi valita uudelleen Oma WAV -kohdasta.

## Kuviot ja solmukartat

Toimikas, Salmiakki ja Aallot ovat laskennallisia peruskuvioita. Solut käyttää yksiulotteista soluautomaattia (30, 90, 110 tai 150). Matto peilaa automaatin tuloksen ja lisää raidat.

Medaljonki tuottaa neljä omaa persialaisista medaljonkimatoista inspiroitua sommitelmaa. Muunnelman numero 30, 90, 110 tai 150 valitsee taustavärin, koristeiden muodon ja köynnösten asennon. Nämä ovat kiinteitä kuvioversioita. Tässä tilassa ei käytetä soluautomaattia. Keskellä on sakarainen medaljonki riipuksineen, kulmissa neljänneskuviot ja ympärillä kukkareunus. Katso [Metin esimerkki](https://www.metmuseum.org/art/collection/search/452187) ja [Encyclopaedia Iranican kuvaus ruutupiirroksista](https://www.iranicaonline.org/articles/carpets-iv/).

* Yksi kartta on 384 × 608 solmua ja siinä on yhdeksän lankaväriä. Kukin 24 × 19 solmun alue ohjaa yhden osasävelen sekoitusta yhdellä aikarivillä. Värien painot ovat Rug.h-tiedostossa. Vaaleat ja siniset värit suosivat kudetta, punaiset loimea. Näytön valkoinen kehys kertoo soitettavan rivin.
* PNG vie puhtaan kuvion ilman kehystä. Yksi pikseli on yksi solmu. CSV sisältää saman kartan ylhäältä alaspäin ja vasemmalta oikealle. Yksi rivi vastaa 384 pilkuilla erotettua #RRGGBB-väriä. Vientipainikkeet toimivat Medaljonki-tilassa.
* Fyysistä mattoa varten sovita värit saatavilla oleviin lankoihin. Valitse pohjarakenne, solmutapa ja tiheys sekä tarkista mittasuhteet koepalalla. Esimerkiksi neljä solmua sentillä kumpaankin suuntaan tuottaisi laskennallisesti 96 × 152 cm:n kuvion. Kartta ei sisällä kudontakoneen ohjaustietoja.

## Asennus ja testit

Pura Windows x64 -paketti. Kopioi koko Takanta.vst3-kansio VST3-hakemistoon tai käynnistä Takanta.exe ja valitse MIDI-koskettimisto sekä äänilaite. Windows-koonti sisältää esimerkkikartan, kuvakaappauksen ja molemmat soitinmuodot.

Tarvitset CMake 3.22:n tai uudemman, C++17-kääntäjän ja Gitin. Tavallinen koonti noutaa JUCE:n.

```sh
cmake -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Moottoritesti onnistuu myös ilman JUCE:a komennolla `g++ -std=c++17 -O2 Test.cpp -o test && ./test`. Mukana ovat kuusi kuviota kolmella näytetaajuudella, neljän kartan symmetria ja värit, WAV-spektrin analyysi ja kaikki 225 paria pidetyllä nuotilla. Windowsin Snapshot testaa myös projektitilan palautuksen, kuvan ja karttojen viennin.
