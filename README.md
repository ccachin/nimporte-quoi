# N'importe Quoi

Un petit objet connecté qui ne sert absolument à rien, et qui le fait très sérieusement.

N'importe Quoi est un afficheur e-paper autonome qui génère des proverbes improbables, des pensées philosophiques douteuses et des actualités imaginaires. Développé sur une carte ESP32 LilyGO TTGO T5 V2.3, il change de message chaque minute ou à la demande via le bouton intégré. Aucun Wi-Fi, aucune API, aucun service externe.

**Version actuelle : 0.5.1**

> Il ne faut pas pousser mémé dans le Wi-Fi.
>
> Qui sème le doute récolte des navets.

## Fonctionnalités

- Générateur procédural hors ligne, six catégories et messages secrets.
- Typographies et compositions variables, texte noir sur fond blanc.
- Ajustement automatique du texte à la surface visible de 250 × 122 pixels.
- Rafraîchissement à la minute, bouton physique et interactions cachées.
- ESP32 en deep sleep entre les affichages et contrôleur e-paper en hibernation.
- Rafraîchissement différentiel expérimental : jusqu'à neuf partiels avant un complet, image précédente conservée en mémoire RTC.
- Aucun stockage de la bitmap en flash, aucune donnée personnelle.

## Matériel

| Élément | Configuration de référence |
|---|---|
| Carte | LilyGO TTGO T5 V2.3 2.13", PCB marqué 20190107 |
| Microcontrôleur | ESP32 |
| Dalle | GDEH0213B72, pilote GxEPD2_213_B72 |
| Résolution affichée | 250 × 122 pixels en paysage |
| Bouton | IO39, actif à l'état bas |
| Alimentation | USB ou batterie rechargeable Li-ion/LiPo 1S compatible |

Le projet a été développé pour cette ancienne révision : les TTGO T5 de générations plus récentes ne sont pas forcément compatibles sans adaptation. Voir [le brochage et les précautions matérielles](docs/HARDWARE.md).

## Démarrage

### Prérequis

- Visual Studio Code avec l'extension PlatformIO IDE.
- Câble USB de données, driver USB-série CP210x si nécessaire.

Ouvrir le dossier contenant `platformio.ini` dans VS Code, puis lancer dans le terminal PlatformIO :

```sh
pio run
pio run -t upload
```

PlatformIO installe les dépendances nécessaires : GxEPD2, Adafruit GFX et U8g2_for_Adafruit_GFX. Le port série est généralement détecté automatiquement. En cas de besoin, ajouter `--upload-port COMx` à la commande d'envoi sous Windows.

Le firmware v0.5.1 est configuré pour la dalle B72. Ne pas sélectionner automatiquement un pilote B73 en se basant uniquement sur la taille de l'écran.

### Commandes du bouton

| Action | Résultat |
|---|---|
| Appui simple | Nouvelle phrase |
| Double appui | Proverbe |
| Triple appui | Message secret |
| Appui long (~850 ms après démarrage du CPU) | Catégorie suivante, jusqu'au retour en mode automatique |
| 8 appuis simples en 45 s | Réaction spéciale |
| 2 h sans interaction | Message surprise lors d'un réveil périodique |
| Aucun appui | Nouveau message chaque minute |

Un appui relance l'intervalle de 60 secondes. Les clics très rapides ou effectués pendant le démarrage/rafraîchissement peuvent ne pas être comptés. En cas de bouton maintenu, la veille attend le relâchement sans réagir en boucle.

### Configuration

| Fichier | Paramètre | Valeur par défaut |
|---|---|---|
| src/main.cpp | REFRESH_SECONDS | 60 |
| src/main.cpp | ACTIVE_LEVEL | LOW |
| src/main.cpp | LED_OFF_LEVEL | LOW |
| src/main.cpp | DEBUG_LOGS | false |
| src/renderer.cpp | ENABLE_FAST_REFRESH | true |
| src/renderer.cpp | MAX_PARTIAL_REFRESHES | 9 |
| src/renderer.cpp | DEBUG_REFRESH | false |

Activer les deux options de diagnostic pour observer les réveils et le type de mise à jour au moniteur série (`pio device monitor`, 115200 baud).

## Consommation

Mesures indicatives sur le prototype de référence, **avant la mise en place du rafraîchissement partiel** :

| État | Courant / durée |
|---|---:|
| Deep sleep, LED d'alimentation présente | 0,94 mA |
| Deep sleep, LED retirée | 0,55 mA |
| Cycle actif complet | ~30 mA pendant ~3 s |
| Courant moyen estimé à 60 s, cycle complet | ~2,02 mA |

Le courant dépend de la révision du PCB, de la batterie et de l'instrument de mesure. L'autonomie réelle et le gain du mode partiel restent à mesurer. [Détails, calculs et protocole de test](docs/POWER.md).

## Organisation du code

```text
.
├── platformio.ini
├── src/
│   ├── main.cpp           # Deep sleep, réveils, bouton et orchestration
│   ├── content.cpp        # Génération des messages
│   └── renderer.cpp       # Typographies, layout, affichage différentiel
├── include/
│   ├── button.h           # Anti-rebond et gestes
│   ├── content.h          # Modèles et API du générateur
│   └── renderer.h         # API de rendu
├── tests/native.cpp       # Tests C++ du générateur et du bouton
├── docs/                 # Documentation technique
├── PROJECT_CONTEXT.md     # État du projet et contraintes
├── CHANGELOG.md           # Historique
└── VERSION                # Version de référence
```

## Tests

```sh
g++ -std=c++11 -Wall -Wextra -Iinclude src/content.cpp tests/native.cpp -o /tmp/nq-test
/tmp/nq-test
```

Ces tests natifs ne remplacent pas la compilation ESP32 ni les essais sur une vraie dalle. Un workflow GitHub Actions compile le firmware et exécute les tests à chaque push et pull request ; il ne programme aucun matériel. Voir [le protocole de validation](docs/TESTING.md).

## Documentation et développement

- [Architecture du firmware](docs/ARCHITECTURE.md)
- [Matériel et sécurité](docs/HARDWARE.md)
- [Autonomie, calculs et mesures](docs/POWER.md)
- [Tests et dépannage](docs/TESTING.md)
- [Historique des versions](CHANGELOG.md)
- [Contexte et feuille de route](PROJECT_CONTEXT.md)

## Dépendances et licence

Les bibliothèques tierces sont installées par PlatformIO, pas copiées dans ce dépôt. Elles conservent leurs licences respectives. Voir [les liens du projet et des dépendances](docs/ARCHITECTURE.md#sources-et-dépendances).

La licence du code propre à N'importe Quoi n'a pas encore été choisie.
