# esp32_speeldgoed-keuken
Speelgoed keuken met LED-Ring kookplaat, aangestuurd door ESP32

Vier kookplaten met elk zes WS2812B-ringen (93 LEDs) en een eigen draaiknop: een
potmeter met schakelaar, net als bij een echt fornuis. Draai je de knop uit de
nulstand, dan klikt de schakelaar en gaat de plaat aan op de laagste stand. Verder
draaien zet hem hoger, en de ringen lichten één voor één op, van binnen naar buiten.
Elke ring heeft zijn eigen kleur: bij de start geel in het midden via oranje, rood
en roze naar paars en blauw aan de buitenkant. Alle kleuren draaien samen heel
langzaam het regenboogwiel rond (in 10 minuten een heel rondje). Zolang de plaat
aan is, loopt er steeds een zachte rimpeling van kleur en licht van het midden naar
buiten, en de LEDs flakkeren zachtjes, als kaarsjes.
Er zijn 12 standen: twee per ring. Dichtdraaien tot de klik zet de plaat uit: dan doven de ringen van binnen naar buiten. Een
plaat die 30 minuten niet is aangeraakt gaat vanzelf uit, en weer aan zodra iemand
aan de knop draait. De firmware is ESPHome en werkt ook zonder wifi.

Staan er meerdere platen op vol, dan spelen die een animatie af:

| Platen op vol | Animatie op die platen |
|---|---|
| 2 | Spiraal: een lichtpuntje draait rond, ring voor ring van buiten naar binnen, en daarna loopt de plaat vol |
| 3 | Golf: één ring tegelijk van binnen naar buiten; zodra hij buiten is, start de volgende in het midden |
| 4 | Feestshow in alle regenboogkleuren, op alle vier de platen samen: draaikolk, regenboogringen, discoplaten, confetti en vuurwerk, elk 8 seconden, met zachte overgangen. De show gebruikt niet meer stroom dan vier platen in oranje |

## Onderdelen

| Aantal | Onderdeel | Waarvoor |
|---|---|---|
| 1 | ESP32-WROOM-32 devboard (38 pins) | De besturing |
| 4 | LED-ringsets WS2812B, 93 LEDs | De kookplaten |
| 4 | Potmeter B10K met schakelaar (lineair, mono, 5 pootjes: 3 voor de potmeter, 2 voor de schakelaar) | De knoppen |
| 4 | Condensator 100 nF (keramisch) | Tussen loper en GND van elke potmeter, tegen ruis |
| 4 | Weerstand 330 Ω | In elke datalijn |
| 1 | Elco 470 µF, minstens 10 V | Vangt stroompieken op bij de ESP32; aangeraden |
| 1 | AGM-accu 12 V, 5-7 Ah | Voedt alles |
| 1 | Zekering 5 A met houder | Direct op de pluspool van de accu |
| 1 | Aan/uit-schakelaar, minstens 3 A | Hoofdschakelaar, echt nodig (zie Voeding) |
| 1 | Low voltage cut-off XH-M609 (met display, 12-36 V) | Beschermt de accu tegen te diep ontladen |
| 1 | Omvormer RCNUN 12V/24V naar 5V, 5 A (vaste uitgang, ingegoten) | Maakt 5 V voor de ringen en de ESP32 |
| 1 | Slimme lader voor AGM-accu's, 2 A of minder, met onderhoudsstand | Opladen |
| 0 of 1 | 74AHCT125 of 74HCT125 (DIP-14) | Alleen als de LEDs haperen (zie Datasignaal) |

## Aansluiten

![Aansluitschema](aansluitschema.svg)

```
 Accu + ──[zekering 5A]──[schakelaar]── IN+  cut-off  OUT+ ── rood   omvormer geel  ──┬──► 5V van ring 1, 2, 3 en 4 (elk een eigen draad)
 Accu − ─────────────────────────────── IN−  cut-off  OUT− ── zwart  omvormer zwart ─┤──► 5V-pin van de ESP32
                                                                                  │
                                                                     [470µF] tussen 5V en GND (min aan GND)
                                                                     GND ──► GND van ring 1, 2, 3 en 4 én GND-pin van de ESP32

 ESP32 GPIO ──[330Ω]──► DIN van de ring

 Potmeter, 3 pootjes:   buiten ──► 3V3     loper (midden) ──► GPIO (ADC)     buiten ──► GND
                        [100nF] tussen loper en GND, zo dicht mogelijk bij de potmeter
 Schakelaar, 2 pootjes: het ene pootje ──► GND, het andere ──► GPIO
```

### Per kookplaat

| Kookplaat | Potmeter, loper | Schakelaar | LED-data, via 330 Ω naar DIN |
|---|---|---|---|
| 1 | GPIO36 (VP) | GPIO32 (IO32) | GPIO16 (IO16) |
| 2 | GPIO39 (VN) | GPIO33 (IO33) | GPIO17 (IO17) |
| 3 | GPIO34 (IO34) | GPIO25 (IO25) | GPIO18 (IO18) |
| 4 | GPIO35 (IO35) | GPIO26 (IO26) | GPIO19 (IO19) |

Bij elke potmeter gaat het ene buitenste pootje naar 3V3 en het andere naar GND, en één pootje van de schakelaar naar GND.

### Waar je op moet letten

- **Eerst de omvormer meten.** De uitgang staat vast op 5 V. Meet toch met de multimeter tussen de gele en de zwarte uitgangsdraad dat hij 4,9 tot 5,1 V geeft, **voordat** je de ESP32 en de ringen aansluit. Rood en zwart aan de ingang, geel en zwart aan de uitgang: verwissel ze niet.
- **Voed de LEDs niet via de ESP32.** De 5V-stroom gaat rechtstreeks van de omvormer naar de ringen.
- **Alle GND's moeten verbonden zijn**: omvormer, ESP32, ringen en potmeters.
- **Nooit 5V op een potmeter.** De potmeters krijgen 3V3 van de ESP32. Meer dan 3,3 V op een pin kan de ESP32 beschadigen.
- **Potmeter-pootjes:** de loper is het middelste van de 3 pootjes. Twijfel je, meet dan met de multimeter: tussen de twee buitenste pootjes blijft de weerstand altijd 10 kΩ, en naar de loper verandert hij als je draait. Bij de schakelaar maakt het niet uit welk pootje naar GND gaat.
- **Ring-ingang:** de datadraad gaat naar **DI/DIN**, nooit naar DO/DOUT. Binnen een plaat gaat de DO van een ring naar de DI van de volgende ring. De DO van de laatste ring blijft los; isoleer hem. Controleer de opdruk op de print, want de draadkleuren verschillen per partij.
- **Draaddikte:** 0,75 mm² vanaf de accu en de omvormer, minstens 0,5 mm² naar elke ring.
- **Datadraden:** zo kort mogelijk, liefst onder de 50 cm, en het liefst naast een GND-draad.
- **Draait een knop de verkeerde kant op?** Staat de plaat op vol net na de klik, en op stand 1 als je hem helemaal opendraait? Wissel dan de twee buitenste pootjes van die potmeter (3V3 en GND).
- **Haal je vol niet, of staat hij al ver voor het eind op vol?** Pas dan `POT_FULL_V` aan in [hob_effect.h](esphome/hob_effect.h).
- **Elco:** plaats hem zo dicht mogelijk bij de 5V- en GND-pin van de ESP32, of bij het punt waar de 5V-draden naar de ringen splitsen. Laat je hem weg, doe dan de starttest extra goed. Valt de ESP32 uit, of knipperen er LEDs, dan moet hij er alsnog in.
- **USB en omvormer:** zet de hoofdschakelaar uit voordat je de USB-kabel insteekt. Wil je testen met USB, verbind dan alleen de GND van de omvormer met de ESP32, niet de 5V.

### Waarom deze pins

- **Geen strapping-pins:** GPIO0, 2, 5, 12 en 15 bepalen hoe de ESP32 opstart, dus die blijven vrij.
- **Potmeters op ADC1:** de ESP32 heeft twee analoge ingangen (ADC1 en ADC2), maar ADC2 werkt niet als wifi aan staat. De potmeters zitten daarom op GPIO36 (VP), 39 (VN), 34 en 35: die zijn ADC1 en kunnen alleen lezen, dus ze zijn verder nergens anders voor nodig.
- **Schakelaars:** GPIO32, 33, 25 en 26 hebben een ingebouwde pull-up, dus er zijn geen weerstanden nodig. Ze zitten aan dezelfde kant van het board als de potmeters.
- **Nog vrij voor later:** GPIO4, 13, 14, 21, 22, 23 en 27.
- **Data op GPIO16-19:** zo zitten de datalijnen bij elkaar aan één kant van het board.
- **Vier losse datalijnen:** als één plaat stukgaat, blijven de andere drie werken.

## Datasignaal: is een 74AHCT125 nodig?

WS2812B op 5 V ziet een signaal officieel pas boven 3,5 V (0,7 x 5 V) als "hoog", en de ESP32
geeft maximaal 3,3 V. Dat is buiten de specificatie, maar werkt in de praktijk vaak wel.
De 74AHCT125 lost dit op: hij herkent 3,3 V als "hoog" en geeft 5 V af, en met vier kanalen past
hij precies op vier ringen.

**Begin zonder.** De chip zit niet in de epoxy, dus je kunt hem later alsnog toevoegen.

Test elke ring vóór het gieten met de echte kabellengte. Twijfel je door flikkeren,
verkeerde kleuren of LEDs die willekeurig aangaan, voeg dan de chip toe. Een 74HCT125 is even goed; een
74HC125 (zonder T) werkt niet, en de losse 4-kanaals modules met BSS138 zijn vaak te traag voor dit signaal.

Aansluiting van de chip: pin 14 aan 5V, pin 7 aan GND, pin 1, 4, 10 en 13 aan GND, en 100 nF tussen
pin 14 en 7. De GPIO gaat naar de ingang, de uitgang gaat via 330 Ω naar DIN:

| Kookplaat | Ingang | Uitgang |
|---|---|---|
| 1 | pin 2 | pin 3 |
| 2 | pin 5 | pin 6 |
| 3 | pin 9 | pin 8 |
| 4 | pin 12 | pin 11 |

## Voeding: 12V AGM-accu

De accu gaat via een zekering, de hoofdschakelaar en een low voltage cut-off naar een omvormer, die er
5 V van maakt. De firmware houdt alle LEDs samen onder 1,7 A (`LED_BUDGET_MA`), en `BRIGHTNESS` (nu 60%)
maakt ze nog iets minder fel.

| Situatie | Op 5 V | Aan de 12V-kant | Een AGM van 7 Ah gaat mee |
|---|---|---|---|
| Alle platen uit, ESP32 aan | ongeveer 0,5 A | ongeveer 0,27 A | ongeveer 13 uur |
| Alle platen vol | ongeveer 1,3 A | ongeveer 0,6 A | ongeveer 6 uur |

Dit zijn schattingen. Een AGM-accu gebruik je voor een lange levensduur maar tot ongeveer de helft
leeg, en daar is de tabel op gebaseerd. Aan de 12V-kant is het relais van de cut-off meegerekend.

- **Zekering direct op de pluspool.** Een loodaccu kan bij kortsluiting honderden ampère leveren. De zekering van 5 A zit daarom vóór alles, zo dicht mogelijk bij de accu. Isoleer de polen.
- **Hoofdschakelaar vóór de cut-off.** WS2812B-LEDs en de ESP32 verbruiken ook stroom als alle platen uit staan, en het relais van de cut-off ook. Zonder schakelaar loopt de accu dus leeg.
- **Cut-off (XH-M609) instellen:** het display laat de accuspanning zien. Houd **+** lang ingedrukt en stel de uitschakelspanning in op **11,5 V**. Houd **−** lang ingedrukt en stel het verschil in op **1,3 V**: dan gaat hij pas weer aan op 12,8 V, dus als de accu echt bijgeladen is. Kort drukken laat de ingestelde waarde zien. Klopt het display niet met je multimeter, dan kun je het kalibreren (zie de handleiding van het module). De vertraging bij het aangaan mag op 0 blijven.
- **Ook als de cut-off uit is, verbruikt het display nog een beetje stroom.** Zet dus altijd de hoofdschakelaar uit.
- **Omvormer:** de RCNUN geeft vast 5 V (±2%) en kan 5 A. De ingang mag 8-36 V zijn, dus ook de 14,7 V tijdens het laden kan hij aan. De twee zwarte draden zijn intern verbonden; dat is goed, want de GND moet toch gemeenschappelijk zijn.

**Feller nodig?** De omvormer kan 5 A, dus je kunt `LED_BUDGET_MA` verhogen tot ongeveer 3300, en
`BRIGHTNESS` tot `1.0`. Dan worden de platen tot ongeveer 30%, de bovengrens van de firmware. De accu is
dan wel sneller leeg.

### Veilig omgaan met de accu

Dit zit in speelgoed voor een kind, dus:

- **Dicht type:** gebruik een AGM-accu; die lekt niet, ook niet als hij omvalt.
- **Afsluiten:** zet accu, cut-off en omvormer in een dicht vak dat alleen met een schroevendraaier opengaat. Giet ze nooit in epoxy.
- **Opladen:** gebruik een slimme lader met een AGM-stand en een laadstroom van 2 A of minder, en laad op een plek met wat ventilatie, buiten bereik van je dochter. Een lader voor autoaccu's kan, als hij die standen heeft.
- **Vol houden:** een loodaccu gaat kapot als hij leeg blijft staan. Laad hem na het spelen op, of laat hem aan de lader hangen in de onderhoudsstand.

## Firmware installeren

De configuratie bestaat uit twee lagen:

- **[kookplaten.yaml](esphome/kookplaten.yaml):** het keukendeel, met de LEDs, de knoppen en het effect. Dit gebruik je altijd.
- **Een apparaatbestand:** wifi, api en ota. [keukentje.yaml](esphome/keukentje.yaml) is voor de command line, [home-assistant.yaml](esphome/home-assistant.yaml) is voor de Device Builder.

### Via Home Assistant (ESPHome Device Builder)

1. **Secrets:** zet `wifi_ssid`, `wifi_password` en `keukentje__api_key` in de Secrets van de Device Builder. De sleutel maakt de Device Builder meestal zelf aan; is hij leeg, maak hem dan met `openssl rand -base64 32`. Een OTA-wachtwoord is niet nodig: `encryption:` bij `ota` vult ESPHome zelf in.
2. **Apparaat aanmaken:** maak een nieuw apparaat aan, kies **Edit**, en vervang alles door de inhoud van [home-assistant.yaml](esphome/home-assistant.yaml).
3. **Wachtwoord noodnetwerk:** verzin bij `ap:` een eigen wachtwoord van minstens 8 tekens.
4. **Eerste keer flashen:** dat moet via USB. Kies **Install → Manual download** en flash het bestand in Chrome via [web.esphome.io](https://web.esphome.io). Daarna kan elke update via **Install → Wirelessly**.

ESPHome haalt het keukendeel dan bij elke build zelf van GitHub (`refresh: 0d`). Werkt een wijziging toch niet door, kies dan bij het apparaat **Clean Build Files**.

### Bediening vanuit Home Assistant

Home Assistant ziet per plaat een schuifje **Stand Kookplaat N** (0 tot 12). Het laat zien op welke stand de plaat brandt, en je kunt het verzetten. De software kan de potmeter niet verdraaien, dus geldt: **de laatste verandering wint**. Zet je in Home Assistant een stand, dan volgt de plaat die, ook als de knop dicht staat. Draait daarna iemand aan de knop, dan neemt de knop het weer over. Automatisch uit na 30 minuten geldt ook voor een stand uit Home Assistant. De lampen zelf zijn bewust verborgen, zodat niemand vanuit Home Assistant de helderheid of kleur kan instellen en zo de stroomgrens omzeilt.

### Via de command line

Nieuwere Python-versies werken nog niet met ESPHome (3.15 faalt, 3.13 werkt), dus kies expliciet 3.13:

```sh
pipx install --python python3.13 esphome
cd esphome
cp secrets.yaml.example secrets.yaml   # en vul secrets.yaml in
openssl rand -base64 32                # plak dit als keukentje__api_key in secrets.yaml
esphome run keukentje.yaml             # eerste keer: kies de USB-poort
```

Daarna kan elke update via wifi met hetzelfde commando; kies dan `keukentje.local`.
Wordt het board niet herkend, installeer dan de driver voor de USB-chip (CP2102 of CH340).

## Aanpassen

| Wat | Waar |
|---|---|
| Aantal LEDs per kookplaat | `leds_per_hob` in [kookplaten.yaml](esphome/kookplaten.yaml) én `RING_SIZES` in [hob_effect.h](esphome/hob_effect.h) |
| Aantal standen van uit tot vol | `steps_full` in [kookplaten.yaml](esphome/kookplaten.yaml) |
| Draairichting van een knop | Wissel de buitenste pootjes van de potmeter (3V3 en GND) |
| Bereik van de knop | `POT_START_V`, `POT_FULL_V` en `POT_HYSTERESIS` in [hob_effect.h](esphome/hob_effect.h) |
| Helderheid | `BRIGHTNESS` (0.0 - 1.0) in [hob_effect.h](esphome/hob_effect.h) |
| Tempo van de ringen, automatisch uit, stroomgrens | Bovenaan [hob_effect.h](esphome/hob_effect.h) |
| Rimpeling van binnen naar buiten | `RIPPLE_SEC`, `RIPPLE_HUE` en `RIPPLE_BRIGHTNESS` in [hob_effect.h](esphome/hob_effect.h) |
| Kleuren van de ringen, flakkeren | `RING_HUES`, `COLOR_CYCLE_MS` en `FLICKER` in [hob_effect.h](esphome/hob_effect.h) |
| Spiraal (2 platen vol) | `SPIRAL_SPIN_SEC`, `SPIRAL_TAIL_LEDS`, `SPIRAL_FILL_SEC` en `SPIRAL_HOLD_SEC` in [hob_effect.h](esphome/hob_effect.h) |
| Golf (3 platen vol) | `WAVE_RING_SEC` en `WAVE_TAIL_RINGS` in [hob_effect.h](esphome/hob_effect.h) |
| Feestshow (4 platen vol) | `SHOW_SCENE_SEC` en `SHOW_BLEND_SEC` in [hob_effect.h](esphome/hob_effect.h); de onderdelen zelf staan in `show_scene` |
| Begint de plaat aan de buitenkant? | Zet `DATA_ENTERS_AT_CENTER` om in [hob_effect.h](esphome/hob_effect.h) |

## Vóór je de epoxy giet

Epoxy kun je niet meer openmaken, dus test eerst alles:

1. **Ringvolgorde.** Draai een knop net voorbij de klik: de binnenste LED hoort aan te gaan. Begint hij buiten, of lopen de ringen door elkaar, zet dan `DATA_ENTERS_AT_CENTER` om. Bij de huidige bedrading komt de data binnen bij de buitenste ring (`false`).
2. **Alles aangesloten testen.** Controleer bij alle vier de platen de draairichting, of de plaat uitgaat bij de klik, en of hij vol haalt voor het einde van de knop. Zet ook twee, drie en vier platen op vol, en kijk of de juiste animatie start en weer stopt zodra je één knop een stukje terugdraait.
3. **Starttest.** Zet de hoofdschakelaar een paar keer uit en aan, en zet daarna telkens alle platen op vol. De ESP32 mag niet uitvallen of herstarten.
4. **Cut-off testen.** Controleer met de multimeter bij welke accuspanning het ledje op de cut-off uitgaat, en of hij pas weer aangaat als de accu bijgeladen is.
5. **Warmtetest.** Laat alle platen minstens 30 minuten op vol staan, afgedekt zoals ze straks zitten. Voel of ze warm worden en meet het liefst: blijf ruim onder de 50 °C op het oppervlak.
6. **Epoxy-proef.** Giet eerst één LED of restje ring in. Dikke lagen kunnen heet worden tijdens het uitharden, dus giet in dunne lagen en volg de instructies van de epoxy.
7. **Aansluitingen buiten de epoxy.** Houd stekkers bereikbaar, zodat je een plaat kunt loskoppelen.
8. **Trekontlasting.** Zet de kabels vast, zodat er niet aan de soldeerpunten getrokken kan worden.
