# Contexte du projet

## Intention

Un objet de bureau autonome, volontairement inutile, au ton humoristique décalé. Le produit doit se prendre au sérieux dans son traitement graphique, sans expliquer les blagues à l'écran. Le bouton et le changement automatique multiplient les occasions de surprise.

## État de référence — v0.5.1

- ESP32 LilyGO TTGO T5 V2.3 2.13", PCB 20190107, écran B72.
- Fonctionnement hors ligne et commande par IO39.
- Noir sur blanc exclusivement, pas de pied de page ni de robot.
- Typographies variables avec dimensionnement et retours à la ligne automatiques.
- Changement automatique chaque minute ou sur appui, deep sleep et hibernation.
- Rafraîchissement partiel expérimental avec image précédente en RTC.
- Rendu de la v0.5.1 signalé satisfaisant sur le prototype ; gain énergétique du partiel non mesuré.
- Mesures de référence de la v0.4.0 : 0,55 mA en veille après retrait de la LED d'alimentation, ~30 mA durant ~3 s d'activité complète.

## Contraintes et décisions à préserver

1. Ne pas introduire de Wi-Fi, Bluetooth ou API pour les fonctionnalités actuelles.
2. Conserver le pilote B72 et le brochage validé, sauf adaptation pour une autre dalle.
3. Garder le tampon matériel 128 × 250 bits et la zone graphique visible de 122 × 250 pixels.
4. Ne pas écrire de bitmap ou de compteur en flash à chaque réveil.
5. Conserver une stratégie de rafraîchissement complet régulièrement et après perte de l'image précédente.
6. Ne pas confondre les LED d'alimentation et IO19.
7. Les statistiques et informations sont fictives ; ne pas en faire un service d'actualités réelles.
8. Garder une solution de repli permettant de désactiver le rafraîchissement rapide.
9. Toute évolution d'affichage doit être vérifiée sur la vraie dalle ; les tests natifs ne simulent pas son comportement électrique.

## Feuille de route, non engagée

- [ ] Mesurer les temps et courants des cycles partiels et complets en v0.5.1.
- [ ] Mesurer le ghosting sur une longue séquence et adapter MAX_PARTIAL_REFRESHES.
- [ ] Relever les versions exactes des packages PlatformIO de la configuration physique fonctionnelle, puis les épingler pour améliorer la reproductibilité.
- [ ] Documenter une photo du prototype et un éventuel boîtier.
- [ ] Étoffer les banques de phrases et affiner la mise en page selon les retours d'usage.
- [ ] Évaluer une éventuelle indication de batterie sans ajouter de mesure permanente.
- [ ] Décider de la licence avant une diffusion destinée à la réutilisation.

## Méthode de contribution

Une évolution = un changement ciblé, une entrée dans CHANGELOG.md, un test natif si la logique est modifiée, puis une compilation et un essai matériel. Mettre à jour VERSION et la chaîne de version du firmware lorsqu'une nouvelle version est validée. Ne pas générer de tag historique pour un état du code qui n'a pas été réellement archivé dans Git.
