# Validation et dépannage

## Tests automatiques

Dans un environnement Linux ou WSL doté de g++ :

```sh
g++ -std=c++11 -Wall -Wextra -Iinclude src/content.cpp tests/native.cpp -o /tmp/nq-test
/tmp/nq-test
```

Le test vérifie notamment 12 000 tirages, l'absence de répétition immédiate dans cette séquence, la présence de toutes les catégories et les séquences d'appuis, y compris le cas où le bouton est relâché avant la fin du réveil. Ces tests sont déterministes et ne couvrent ni le SPI ni la dalle.

La CI compile également `pio run -e ttgo_t5` sous Ubuntu. Aucun test matériel n'est exécuté par GitHub Actions.

## Checklist matérielle après modification

- [ ] Compilation locale et transfert sans erreur.
- [ ] Démarrage : phrase entière visible, accents et entêtes non coupés.
- [ ] Noir sur blanc pour toutes les compositions, sauf le clignotement transitoire du rafraîchissement complet.
- [ ] Réveil automatique après ~60 secondes.
- [ ] Appui simple, double, triple et long.
- [ ] Bouton maintenu : pas de boucle de réveils ; relâchement sans mise à jour superflue.
- [ ] Conservation du mode lors des réveils.
- [ ] Au moins dix transitions : alternance de partiels et d'un complet.
- [ ] Observation du ghosting après plusieurs dizaines de transitions.
- [ ] USB débranché : mesure du courant de veille et des cycles actifs.

## Dépannage

| Symptôme | Vérification |
|---|---|
| Installation PlatformIO bloquée | Utiliser `pio run -e ttgo_t5` dans le terminal pour voir les téléchargements et les erreurs. |
| Port USB absent | Câble USB de données, driver CP210x, `pio device list`. |
| Aucun affichage | Vérifier l'alimentation, le pilote B72 et le brochage. |
| Images fantômes | Diminuer MAX_PARTIAL_REFRESHES. En cas de doute, mettre ENABLE_FAST_REFRESH à false et téléverser. |
| Réveils permanents | Contrôler le niveau au repos du bouton IO39 et sa résistance de tirage externe. |
| Courant de veille élevé | Débrancher USB, vérifier séparément les LED, le circuit de charge et le vrai état de veille. |
| Diagnostic du type de rafraîchissement | Activer DEBUG_LOGS dans main.cpp et DEBUG_REFRESH dans renderer.cpp. |
| Dépannage de l'envoi | Relancer l'upload puis appuyer sur RESET si nécessaire pendant l'attente de connexion. Ne pas effacer la flash systématiquement. |

Ne pas modifier simultanément plusieurs éléments si un défaut matériel doit être isolé.
