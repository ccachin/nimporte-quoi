# Architecture du firmware

## Modules

- **main.cpp** : initialisation minimale, fréquence CPU 80 MHz, GPIO, préservation des sorties pendant la veille, sélection des messages, gestion des réveils minuterie/EXT1 et délai de 60 s.
- **content.cpp / content.h** : modèle de message, banques de phrases, combinaisons procédurales et générateur pseudorandom xorshift.
- **button.h** : anti-rebond, simple/double/triple appui et appui long. Un réveil EXT1 mémorise le premier appui, même si IO39 est déjà relâché quand le CPU démarre.
- **renderer.cpp / renderer.h** : calcul de la mise en page, typographies U8g2, rendu dans un canvas monochrome, gestion de l'ancienne image et du rafraîchissement rapide.

## Cycle d'un message

```mermaid
flowchart TD
    S[Deep sleep] -->|Minuterie ou IO39| R[Réveil ESP32]
    R --> Q{Réveil de relâchement sans échéance?}
    Q -->|Oui| S
    Q -->|Non| G[Générer le message et son image]
    G --> C{Ancien tampon RTC valide et quota partiel disponible?}
    C -->|Oui| P[Écrire ancien plan RAM 0x26 et nouveau plan 0x24]
    C -->|Non| F[Rafraîchissement complet]
    P --> D[Rafraîchissement différentiel]
    F --> H[Hibernation du contrôleur]
    D --> H
    H --> M[Conserver la bitmap en RTC]
    M --> S
```

Une image parfaitement identique peut être ignorée. Le premier affichage, un tampon inconnu ou invalide et le cycle suivant neuf partiels forcent une mise à jour complète. La bitmap est vérifiée par une empreinte FNV-1a et invalidée avant transfert, puis validée après le retour du pilote ; ce retour ne constitue pas une vérification optique de l'écran.

## Génération et rendu

| Catégorie | Poids en mode automatique |
|---|---:|
| Proverbes | 40 % |
| Philosophie | 20 % |
| Actualités imaginaires | 15 % |
| Conseils | 10 % |
| Statistiques inventées | 9 % |
| Erreurs système | 5 % |
| Secrets | 1 % |

Les messages et proportions sont définis dans content.cpp. La sélection évite autant que possible les répétitions immédiates en utilisant l'empreinte de la dernière phrase au réveil.

Le moteur adapte la taille des polices au texte, calcule les lignes à partir de la largeur des glyphes, centre ou aligne le texte, et varie la disposition selon le message. Les polices _tf couvrent les accents français usuels. Ne pas supposer que tous les caractères Unicode sont disponibles.

## Sources et dépendances

- [LilyGO T5 E-paper Series](https://github.com/Xinyuan-LilyGO/LilyGo-T5-Epaper-Series)
- [GxEPD2](https://github.com/ZinggJM/GxEPD2) et [pilote B72](https://github.com/ZinggJM/GxEPD2/blob/master/src/epd/GxEPD2_213_B72.h)
- [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library)
- [U8g2 pour Adafruit GFX](https://github.com/olikraus/U8g2_for_Adafruit_GFX)
- [PlatformIO](https://docs.platformio.org/)
- [ESP32 System Time](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/system_time.html)

Les versions exactes des bibliothèques installées sur le poste de développement n'ont pas été relevées. La configuration d'origine utilise les noms des packages sans version imposée. Pour figer une version fonctionnelle, exécuter `pio pkg list -e ttgo_t5` sur le poste validé, puis épingler les versions dans platformio.ini et vérifier une compilation propre.
