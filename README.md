# Nixieklok 4x IN-14

**LEVENSGEVAAR / schokgevaar: 170 V DC.** Werk spanningsloos, wacht 10 s en meet HV (<30 V) voor je iets aanraakt.
Meet met één hand. De behuizing moet tijdens gebruik dicht zijn.

## Status
- Printen: gerouteerd, DRC zonder elektrische fouten (HV-afstand 0,6 mm). Alleen silkscreen- en bibliotheekmeldingen.
- Firmware: compilercontrole (syntax en types) geslaagd; niet gelinkt of op hardware getest.
- Module-penbezetting tegen hoofdprint geverifieerd (`hardware/verify.py`).
- Er is geen getekend schema: `hardware/make_pcb.py` is de netlijst.
- **Nog niet fysiek gebouwd.** Controleer vóór het bestellen (print 1:1 in KiCad):
  IN-14 pinpatroon (buismodule), R-78E en PTC op de stuurprint, ESP32-rijafstand (25,4 mm, veel klonen hebben 22,86).

## Printen (v2)
| Bestand | Maat | Aantal nodig |
|---|---|---|
| `gerber_hoofdprint.zip` | 122 x 56 mm | 1 |
| `gerber_buismodule.zip` | 22 x 29 mm | 4 (bestel 5, dan heb je een reserve) |
| `gerber_stuurprint.zip` | 122 x 56 mm | 1 |

2 lagen, 1,6 mm, FR4. Boutgaten M3 op 3,5 mm van elke hoek, gelijk op beide grote printen.

## Buismodules
- Bovenzijde module: eerst de LED (plat op de print), dan de IN-14. Aders kort afknippen na solderen.
- Onderzijde module: twee gedraaide male strips 1x7. Hoofdprint: female strips X1A t/m X4B.
- De onderste rij staat 1,27 mm verschoven, dus een module past niet 180 graden gedraaid.
- Soldeer de strips met een module in de sockets, dan staan ze recht.
- Trek of steek een module alleen spanningsloos en ontladen.

## Stapelen
Gebruik afstandsbussen van 35 mm tussen de printen. Beide lintkabelconnectoren zitten in het midden.
De ESP32-antenne steekt links, de DC-jack rechts. Flash de ESP32 via USB voor je de printen stapelt.
De NCH8200HV zit los aan J5: isoleer hem met krimpkous en zet hem vast.

## Verbindingen
| Van | Naar |
|---|---|
| Stuurprint J7 | Hoofdprint J1: lintkabel 1-op-1 (onderzijde) |
| Stuurprint J6 (HV UIT) | Buisprint J2: HV op pin 1, GND op pin 2 |
| Stuurprint J5 | NCH8200HV: 12V, GND (in), GND, HV (uit) |
| Stuurprint J4 | DS3231: 3V3, GND, SDA, SCL (let op volgorde op de module) |

ESP32: SER 23, SCK 18, RCK 17, OE 16, dubbele punt 32, LED 25/26/27/33, I2C 21/22.
Gebruik je een ZS-042 RTC met CR2032: verwijder de laaddiode of -weerstand.

## Opbouw en test
1. Stuurprint zonder ESP32 en HV-module: 12 V aansluiten, meet 5,0 V.
2. ESP32 flashen via USB: `cd firmware && pio run -t upload`.
3. Lintkabel en hoofdprint, nog zonder HV en zonder buismodules. Controleer 5 V op de K155ID1 (pin 5).
4. HV-module aansluiten, meet 170 V. Spanning uit, plaats eerst één module.
5. Meet de spanning over R1 en deel door 15000. Richtwaarde 2 tot 2,5 mA (30 tot 37 V).
   Veel hoger: grotere weerstand. Veel lager: kleinere (bijvoorbeeld 12k).
6. Verkeerde cijfers? Pas "Cijfercorrectie" aan: op positie 0 t/m 9 zet je de code die dat cijfer laat zien.

## Eerste gebruik
Verbind met wifi `NixieKlok` (wachtwoord `nixie1234`), open http://192.168.4.1,
log in als `admin` / `nixie1234` en vul je wifi en MQTT-broker in. **Wijzig het beheerwachtwoord.**
Daarna: http://nixie.local. BOOT 3 s indrukken opent het toegangspunt opnieuw.
Updates via OTA gebruiken het beheerwachtwoord.

## Home Assistant
Met de Mosquitto-broker en MQTT-integratie verschijnt "Nixieklok" vanzelf: Nachtstand, Nachtschema,
Buisverlichting, Helderheid en Slotmachine. Handbediening geldt tot het volgende schemamoment.
Wil je dat alleen HA de nachtstand stuurt, zet dan Nachtschema uit.

## Herkomst
Idee: github.com/oskar2517/nixie-clock (CC BY-NC-SA; geen code overgenomen).
IN-14 pinposities: github.com/judge2005/Eagle-and-KiCAD-Nixie-Libs.
