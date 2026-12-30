# Täkäntä 0.1.0

Täkäntä kutoo yhdestä MIDI-sävelestä kaksi sointiväriä. Okra tuo esiin parittomia osasäveliä suosivan kielipillin, turkoosi kevyesti venytetyn kellospektrin. Sarakkeet vastaavat osasäveliä 1–16 vasemmalta oikealle. Valkoinen kehys kertoo, mikä 32 aikarivistä parhaillaan ohjaa kaikkia soivia ääniä. Kummankin osasävelpankin painot muuttuvat pehmeästi solujen mukaan.

## Kokeile

1. Pura Windows x64 -paketti. Kopioi koko Takanta.vst3-kansio VST3-hakemistoon tai avaa Takanta.exe ja valitse MIDI-koskettimisto sekä äänilaite.
2. Soita pitkä sointu Salmiakilla. Vedä Kontrasti nollaan kuullaksesi pankit yhtä vahvoina, nosta se sitten takaisin ylös.
3. Vertaa Toimikasta ja Aaltoja. Nopeus tarkoittaa rivejä sekunnissa. Nopeudella 4 kuvio kiertää kahdeksassa sekunnissa.
4. Solut luo kuvion säännöllä 30, 90, 110 tai 150 yhdestä siemenestä. Matto peilaa kuvion ja kutoo reunoihin raidat. Vertaa erityisesti sääntöjä 90 ja 110.
5. Häntä säätää vapautuksen kestoa noin 60 dB:n vaimennukseen asti. Taso ohjaa lähtöä ennen pehmeää huippurajoitusta.

Kahdeksan ääntä, stereo, vapaa yhteinen kello. Sama kosketin samalla MIDI-kanavalla käynnistää äänensä uudelleen. Parametrit tallentuvat isännän projektiin. Tämä kokeiluversio ei vielä tue kuvatiedostoja, omaa ruutueditoria, sustain-pedaalia, säveltaivutusta tai isännän temposynkronointia.

## Kääntäminen

CMake 3.22+, C++17 ja Git. Tavallinen koonti noutaa JUCE:n. GitHub Actions tuottaa Windowsin x64-paketin ja suorittaa DSP-testin.

```sh
cmake -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Pelkän moottorin testin voi ajaa ilman JUCE:a komennolla `g++ -std=c++17 -O2 Test.cpp -o test && ./test`. Testi tarkistaa kuviot, äänten vapautuksen, nopeuden ja ulostulorajat kolmella näytetaajuudella.
