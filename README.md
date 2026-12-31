# Täkäntä 0.3.0

Kahdeksanääninen stereosyntetisaattori. Kuvio ohjaa loimen ja kuteen sekoitusta erikseen jokaiselle 16 osasävelelle. Soita pitkä sointu ja muuta lähdettä kesken äänen. Aloitusääni on **Jousisto + Hengitys**. Kello on valittavissa erikseen.

## Soittaminen

Valitse loimi ja kude itsenäisesti. Molemmissa valikoissa on 15 vaihtoehtoa, yhteensä 225 järjestettyä paria. Okra painottaa loimea ja turkoosi kudetta kaksivärisissä kuvioissa. Kontrasti nollassa molempien osuus on yhtä suuri. Kontrasti täysillä seuraa kuviota. Yhteinen kello etenee vapaasti 32 rivin kierroksia. Nopeudella 4 kierros kestää kahdeksan sekuntia. Häntä säätää vapautuksen kestoa, Taso ohjaa pehmeälle rajoittimelle tulevaa ääntä. Aktiivisen äänen generaattorinvaihdossa on 12 ms:n ristihäivytys.

| Loimi ja kude | Kokeile | Mitä kuunnella |
|---|---|---|
| Jousisto ja Hengitys | Aallot, 1,5 riviä/s, häntä 4 s | Hitaasti nousevat, aavistuksen epävireiset osasävelet ja kohiseva ilmavirta |
| Saha ja Kantti | Toimikas, 8 riviä/s | Parilliset osasävelet ilmestyvät ja katoavat |
| Urut ja Vaski | Salmiakki, 3 riviä/s | Urkupillien rekisterit ja pehmeä vaskien aluke |
| Säröbasso ja Puu | Solut 110, 12 riviä/s | Lyhyt kopautus ja täyteläinen basso |
| Vokaali ja Kuiskaus | Medaljonki, siemen 5, 2 riviä/s | Samoilla formanteilla soiva ääni ja huokaus |
| Ontto ja Prisma | Solumatto 90, 5 riviä/s | Kaksi erilaista harmonista spektriä |
| Kielipilli ja Kello | Salmiakki, 3 riviä/s | Alkuperäisen version pari |

### Omat aallot

Kummankin lähteen **Tuo WAV** lukee yhden kokonaisen aaltojakson vasemmasta kanavasta (34–65 536 näytettä). Tee esimerkiksi 2 048 näytteen pituinen yksijaksoinen WAV. Ohjelma laskee siitä 16 ensimmäisen harmonisen osasävelen suhteelliset voimakkuudet ja valitsee Oma WAV -lähteen. Vaihe, tasakomponentti ja loppuspektri jäävät pois. Pitkien PCM-äänitteiden toisto tai perustaajuuden tunnistus ei kuulu tähän tuontiin. Ennen ensimmäistä tuontia Oma WAV on sini.

Molemmat spektrit, lähdevalinnat ja säätimet tallentuvat isännän projektiin. Alkuperäisiä WAV-tiedostoja ei tarvita projektin avaamisessa. Spektrin voi valita uudelleen Oma WAV -kohdasta.

## Mattogeneraattori

Valitse Kuvio-valikosta jokin seitsemästä mattokuviosta. Aloita Kukkakentästä, värinä Pellava, siemen 5 ja haarat 3. Vaihda sitten Medaljonkiin. Molemmissa on sama peruskenttä. Valkoinen kehys näyttää ääneen vaikuttavan rivin.

| Kuvio | Rakenne |
|---|---|
| Medaljonki | Pitkänomainen, 12-sakarainen keskusta, riippukoristeet ja kaartuvat kukkakulmat. |
| Kukkakenttä | Toisiaan yhdistävät kukat ja lehtiköynnökset ilman keskustaa tai kulmapaloja. |
| Köynnös | Spiraaleja, pieneneviä versohaaroja ja saniaisia. |
| Herati | Vinoneliöverkko, lehtiparit ja ruusukkeet. |
| Puutarha | Kehystetyt kukka- ja puuruudut. |
| Tähtiruutu | Geometrinen toisto, ristit ja sakarat. |
| Elämänpuu | Keskivarresta ulospäin haarautuva fraktaali. Pisimmillä oksilla on enimmillään seitsemän haarautumistasoa. |

Sommitelmat ovat omia kokeiluja. Vaikutteita on saatu persialaisista matoista. Esimerkiksi [Metin kokoelmassa](https://www.metmuseum.org/art/collection/search/452187) näkyy medaljonki ja kulma-aiheita.

**Uusi kuvio** arpoo toisen siemenen väliltä 1–12. Voit myös valita saman numeron myöhemmin. **Haarat** 1–3 muuttaa yksityiskohtien määrää. Väripaletit Matara, Pellava, Indigo, Petrooli ja Kanerva vaihtavat lankojen sävyjä. Sävyn rooli sekoituksessa säilyy, joten pelkkä paletin vaihto ei vaikuta ääneen. Isäntä tallentaa kuvion, siemenen, haarat ja paletin.

Seitsemän sommittelua, 12 siementä ja kolme haaratasoa antavat 252 erilaista modulaatiokarttaa. Kullekin voi valita viisi väritystä. Ääniketju käyttää valmiiksi laskettua 16 × 32 karttaa. Jokaisessa solussa on vastaavan alueen 96 × 76 väripisteen keskiarvosta laskettu loimen paino. Yksittäiset pienet oksat voivat näkyä selvästi ja vaikuttaa ääneen vain vähän.

Aiemmat peruskuviot Toimikas, Salmiakki ja Aallot sekä soluautomaatit Solut ja Solumatto toimivat edelleen. Soluautomaattien sääntö on 30, 90, 110 tai 150. Version 0.2 Medaljonki on korvattu uudella mallilla, joten sen vanhat soinnit muuttuvat.

## Kuvien vienti

Valitse 1536 × 2432 tai 3072 × 4864 ja paina PNG tai CSV. Isompi kuva piirretään uudelleen kahdeksalla pisteellä kumpaakin alkuperäistä koordinaattiyksikköä kohti. Piirto ja tiedostoon tallennus voivat pysäyttää käyttöliittymän hetkeksi. Äänisäie ei piirrä kuvia. Vientikoko ei muuta ääntä.

PNG on kartta ilman soittorivin merkintää. CSV sisältää vastaavan ruudukon #RRGGBB-väreinä ylhäältä alas ja vasemmalta oikealle. Isompi CSV vie noin 120 Mt. Kuvat on mitoitettu tarkkaan katseluun. Jos käytät niitä solmimiseen, sovita ruututiheys ensin maton fyysiseen kokoon ja tee koepala. Tiedostot eivät sisällä kudontakoneen ohjaustietoja.

## Asennus ja testit

Pura Windows x64 -paketti. Kopioi koko Takanta.vst3-kansio VST3-hakemistoon tai käynnistä Takanta.exe ja valitse MIDI-koskettimisto sekä äänilaite. Windows-koonti sisältää esimerkkikartan, kuvakaappauksen ja molemmat soitinmuodot.

Tarvitset CMake 3.22:n tai uudemman, C++17-kääntäjän ja Gitin. Tavallinen koonti noutaa JUCE:n.

```sh
cmake -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Moottoritesti onnistuu myös ilman JUCE:a komennolla `g++ -std=c++17 -O2 Test.cpp -o test && ./test`. Testi käy läpi 12 kuviota kolmella näytetaajuudella, tarkistaa näytekarttojen symmetrian ja vertaa piirrosten vaikutusta äänen ohjaustaulukkoon. Se tarkistaa myös WAV-spektrin ja 225 lähdeparia pidetyllä nuotilla. Windowsin Snapshot testaa projektitilan palautuksen sekä PNG- ja CSV-viennin.

Jos muutat Rug.h-tiedoston geometriaa tai painoja, päivitä myös RugMix.inc ja aja testit ennen julkaisua. Generaattori tarkistaa kaikkien 252 ohjauskartan yksilöllisyyden.

```sh
g++ -std=c++17 -O3 Generate.cpp -o generate
./generate RugMix.inc
```
