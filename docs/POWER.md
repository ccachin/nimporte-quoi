# Consommation et autonomie

## Mesures de référence

Mesures communiquées lors des essais du prototype en décembre 2026. Le montage de mesure exact, la tension batterie et l'incertitude de l'instrument n'ont pas été consignés.

| Firmware / matériel | Observation |
|---|---:|
| v0.4.0, LED d'alimentation présente | 0,94 mA en veille |
| v0.4.0, LED d'alimentation retirée | 0,55 mA en veille |
| Différence | 0,39 mA, soit environ 41,5 % du courant de veille initial |
| v0.4.0, cycle complet | ~30 mA pendant ~3 s |
| v0.5.1, cycle partiel | À mesurer |
| Autonomie réelle | À mesurer |

## Calcul théorique

Pour une période de 60 s, avec 3 s à 30 mA et 57 s à 0,55 mA :

```text
I_moy = (30 × 3 + 0,55 × 57) / 60 = 2,0225 mA
Autonomie théorique (1000 mAh) = 1000 / 2,0225 / 24 ≈ 20,6 jours
```

À titre de scénario, si neuf cycles partiels durent 1 s et un cycle complet dure 3 s à 30 mA, la durée active moyenne vaut 1,2 s par minute. Le courant moyen estimé vaut alors 1,139 mA et l'autonomie théorique d'une batterie de 1000 mAh atteint ~36,6 jours. Ce scénario n'est pas une mesure : l'autonomie réelle dépend de la tension, de la capacité utile, de l'autodécharge, des pertes et des interventions manuelles.

Le pilote B72 donne un rafraîchissement du panneau d'environ 200 ms en mode partiel et 1700 ms en mode complet. Ces chiffres ne comprennent pas la totalité du démarrage, des transferts ni de la mise hors tension.

## Répéter les mesures

1. Utiliser une alimentation adaptée ou une batterie compatible, USB débranché.
2. Placer l'ampèremètre en série, dans un calibre approprié au courant actif ; ne jamais le brancher en parallèle sur la batterie.
3. Relever le courant stable en deep sleep.
4. Mesurer plusieurs cycles complets et partiels ; idéalement intégrer le courant sur toute la période à l'aide d'un enregistreur de courant et relever la tension.
5. Noter le firmware, la capacité et la tension batterie, l'intervalle, le nombre de partiels et l'état de la LED d'alimentation.
6. Après plusieurs dizaines de cycles, vérifier l'absence de dérive et de ghosting.

## Options d'optimisation

- Ajuster REFRESH_SECONDS : la durée d'activité par heure diminue lorsque l'intervalle augmente.
- Réduire MAX_PARTIAL_REFRESHES si des traces se forment ; augmenter seulement après validation visuelle prolongée.
- Conserver DEBUG_LOGS et DEBUG_REFRESH désactivés en usage normal.
- Mesurer les pertes résiduelles avant toute intervention sur le régulateur ou l'USB-série. Aucun objectif de courant de veille minimal sur cette révision n'est garanti.

La minuterie du deep sleep s'appuie sur l'horloge RTC interne; un intervalle d'une minute n'est pas une référence horaire de précision.
