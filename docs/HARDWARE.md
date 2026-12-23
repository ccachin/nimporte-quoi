# Matériel et brochage

## Carte de référence

LilyGO TTGO T5 V2.3 2,13 pouces, PCB marqué 20190107 / T5_V2.3_2.13, ESP32, port micro-USB et CP2104. Le pilote B72 a été confirmé en exécutant un test d'affichage (B73 ne convenait pas au prototype). L'écran est monochrome.

| Fonction | GPIO |
|---|---:|
| EPD CS | 5 |
| EPD DC | 17 |
| EPD RESET | 16 |
| EPD BUSY | 4 |
| EPD SPI CLK | 18 |
| EPD SPI MOSI | 23 |
| Bouton utilisateur | 39 |
| LED utilisateur | 19 |
| Mesure batterie (BAT_TEST indiqué sur le PCB, non utilisée) | 35 |

Le GPIO39 est une entrée RTC, sans résistance de tirage interne sur l'ESP32 classique. Le bouton du prototype fonctionne actif bas. Vérifier le niveau au repos et à l'appui sur les autres révisions ; EXT1 nécessite un niveau stable pendant la veille.

## Pixels et orientation

La dalle B72 adresse 128 bits × 250 lignes ; la largeur physiquement visible est 122 pixels. La composition est réalisée en paysage, 250 × 122, avec un canvas dont la largeur native est 122. Les lignes du tampon sont arrondies à l'octet supérieur (16 octets), soit 4000 octets au total.

## Alimentation

Utiliser une batterie rechargeable Li-ion/LiPo **1S, 3,7 V nominal, 4,2 V maximum**, avec une protection adaptée contre les surintensités, la surcharge et la décharge excessive. Identifier le connecteur exact de la carte et vérifier sa polarité au multimètre **avant** connexion. Ne pas utiliser une batterie 2S, LiFePO4 ou une cellule dont la tension maximale de charge est différente. Vérifier les spécifications de charge du matériel réellement utilisé. Ce firmware ne protège pas la batterie contre la décharge excessive.

Le projet utilise le contrôleur d'alimentation d'origine. Aucune commande d'alimentation d'écran sur GPIO12 (présente sur certaines révisions plus récentes) n'est utilisée ici.

## LED d'alimentation

Sur le prototype, la LED bleue d'alimentation est distincte de l'emplacement marqué LED-IO19. Elle a été retirée et le courant de veille est passé d'environ 0,94 mA à 0,55 mA. Cette modification matérielle est **optionnelle** et n'est pas nécessaire au fonctionnement. Aucune désignation de résistance ni procédure spécifique au PCB n'est confirmée. Si tu souhaites effectuer cette modification, identifier électriquement la LED ou sa résistance série dédiée et débrancher USB et batterie avant toute intervention. Ne pas retirer un composant sur la seule base de sa proximité avec la LED.

## Références

- [Dépôt LilyGO T5 E-paper Series](https://github.com/Xinyuan-LilyGO/LilyGo-T5-Epaper-Series)
- [Schéma V2.3 publié par LilyGO](https://github.com/Xinyuan-LilyGO/LilyGo-T5-Epaper-Series/blob/master/schematic/T5_2.3.pdf) — vérifier la correspondance avec la révision réelle.
- [Signalement au sujet de la LED bleue](https://github.com/Xinyuan-LilyGO/LilyGo-T5-Epaper-Series/issues/3)
- [Documentation ESP32 des modes de veille](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/sleep_modes.html)
