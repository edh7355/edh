# Hoofdtracker voor de VR-bril

Code voor de RP2040-Zero met de BNO085-sensor. Hij meet hoe je hoofd draait en stuurt dat via de USB-kabel naar Chrome (Web Serial).

## Testen in Wokwi (zonder onderdelen)

Wokwi heeft geen BNO085 en geen RP2040-Zero. Daarom gebruikt de test een Raspberry Pi Pico (zelfde chip, zelfde pinnummers) en twee draaiknoppen die je hoofd nadoen.

1. Ga naar **wokwi.com/projects/new/pi-pico** (een account is niet nodig om te testen).
2. Klik op het tabblad **sketch.ino**, wis alles en plak de inhoud van `hoofdtracker.ino`.
3. Klik op het tabblad **diagram.json**, wis alles en plak de inhoud van `diagram.json`.
4. Klik op de groene **Start**-knop.
5. Onderaan verschijnt de Serial Monitor met regels die beginnen met `Q,`.
6. Draai aan de knop **links/rechts**: het 6e getal (yaw) verandert, van -180 tot 180 graden.
7. Draai aan de knop **op/neer**: het 7e getal (pitch) verandert, van -60 tot 60 graden.
8. Druk op de groene knop **recenter**: er komt één regel `R`, en links/rechts springt naar 0. Op/neer blijft staan, zodat de horizon niet scheef komt.
9. Je kan ook `r` typen in de Serial Monitor en op Enter drukken: dat doet hetzelfde als de knop.

Het 8e getal (roll) wiebelt een beetje uit zichzelf, zodat je ziet dat er iets gebeurt.

## Op de echte bril

1. Zet bovenaan `#define SIMULATIE 1` op `#define SIMULATIE 0`.
2. Installeer in de Arduino IDE het bordpakket **Raspberry Pi Pico/RP2040** van Earle Philhower. Kies het bord **Waveshare RP2040 Zero**.
3. Installeer de bibliotheek **Adafruit BNO08x** (de IDE vraagt om de extra bibliotheken mee te installeren: zeg ja).
4. Bedrading: 3V3 → VCC, GND → GND, GP4 → SDA, GP5 → SCL. Nooit op 5 V.
5. Recenter-knop: het ene pootje op GP6, het andere op GND. Geen weerstand nodig.
6. Upload. Open de Serial Monitor op 115200: je ziet `I,BNO085 gevonden` en daarna de `Q,`-regels.

## Wat de code stuurt (voor de trainer)

Eén regel per keer, 100 keer per seconde, 115200 baud:

| Regel | Betekenis |
|---|---|
| `Q,w,x,y,z,yaw,pitch,roll` | de stand van je hoofd: kwaternion en hoeken in graden, al gecentreerd |
| `R` | er is net opnieuw gecentreerd (knop of `r`) |
| `I,tekst` | info bij het opstarten |

De trainer kan `r` sturen om te recenteren, bijvoorbeeld met een toets.

De sensor gebruikt de *game rotation vector*: zonder kompas, dus geen sprongen naast metaal of je MacBook. Links/rechts kan na lange tijd wat verlopen; daarvoor is de recenter-knop.

Welke richting plus is, hangt af van hoe het bordje in de bril zit. Kijk dat na zodra het erin zit; omdraaien is één minteken.
