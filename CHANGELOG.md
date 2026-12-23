# Historique des versions

Les versions ci-dessous retracent le développement local de N'importe Quoi. Les versions antérieures ne sont pas supposées avoir déjà un tag Git ni une release publiée.

## [0.5.1] — 2026-12-23

### Corrigé
- Surface graphique calée sur la largeur visible de 122 pixels, tampon matériel conservé à 128 bits par ligne.
- Entêtes : marge supérieure de 7 pixels et position calculée selon les métriques de la police.
- Texte noir sur fond blanc pour toutes les compositions, suppression des bandeaux inversés.
- Rafraîchissement complet au premier démarrage et au plus après neuf mises à jour différentielles.

### Validation
- Rendu visuel signalé satisfaisant sur la carte de référence.
- La durée et la consommation réelles du cycle partiel restent à confirmer.

## [0.5.0] — 2026-12-23

### Ajouté
- Rafraîchissement différentiel expérimental GDEH0213B72.
- Tampon de l'image précédente (4000 octets), empreinte et compteur de rafraîchissements en mémoire RTC.
- Réécriture de l'ancien et du nouveau plan RAM du contrôleur à chaque réveil partiel.
- Détection d'image identique, hibernation dalle et option de désactivation du partiel.

## [0.4.0] — 2026-12-23

### Ajouté
- Deep sleep ESP32, réveil par minuterie et par EXT1 sur IO39.
- Intervalle de 60 secondes, relancé après un appui.
- Gestion du bouton maintenu par réveil sur relâchement.
- Mode, empreinte du dernier message et état des interactions conservés en RTC.
- Fréquence CPU de 80 MHz, LED GPIO19 éteinte, diagnostics désactivés par défaut.
- Hibernation du contrôleur e-paper et arrêt de la liaison SPI.

### Mesures prototype
- 0,94 mA en veille avant retrait de la LED d'alimentation.
- 0,55 mA après retrait de cette LED (distincte de la LED IO19).
- Environ 30 mA pendant 3 secondes lors des rafraîchissements complets.

## [0.3.0] — 2026-12-23

- Suppression du robot et du pied de page.
- Entêtes neutres et compositions variables utilisant davantage la surface.
- Typographies, encadrements, chiffres en grand et contrastes variés.

## [0.2.0] — 2026-12-23

- Projet PlatformIO structuré en modules.
- Générateur procédural, six catégories, messages secrets et tirages pondérés.
- Appuis simples, doubles, triples et longs, anti-rebond et comportements cachés.
- Polices U8g2, accents, retour à la ligne et taille du texte adaptatifs.
- Tests natifs de génération et de reconnaissance des gestes.

## Prototype initial

- Écran TTGO T5 V2.3 validé avec le pilote GxEPD2_213_B72.
- Premières phrases aléatoires, affichage monochrome et bouton IO39.
