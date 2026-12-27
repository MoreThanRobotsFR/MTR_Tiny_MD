# Protection de l'entrée (Q1) : constat et proposition

> **NON TESTÉ SUR CARTE.** Étude faite à partir des fichiers KiCad, des Gerber et des fiches techniques. Aucun fichier de production n'est modifié, rien n'est commandé. La carte ne doit pas être vendue avant correction et essai.

## En bref

- Q1 voit toute la tension d'entrée entre grille et source. Maximum absolu : 12 V. **Limite retenue pour la révision 1.2.2 : 9 V.**
- Solution recommandée pour 24 V : **remplacer Q1 par un DMP4015SPS (40 V), avec une Zener de 9,1 V et une résistance de grille de 10 kΩ.**
- **Changer Q1 ne suffit pas.** Le DRV8316 n'est alimenté que par une piste interne de 0,2 mm, prévue pour environ 0,5 A. Elle doit être refaite dans la même révision.
- XT30 et USB-C ne doivent pas être branchés ensemble : aucune des solutions ci-dessous ne les isole l'un de l'autre.

## 1. Constat

Liaisons lues dans `MTR_Tiny_MD.kicad_pcb` :

- drain (3) sur `/VM`, soit le + du XT30 (J6) ;
- source (2) sur `ALIM`, qui alimente U5 (DRV8316R), U7 (MAX15462A) et le pont JP8 venant de l'USB-C ;
- grille (1) directement sur `GND`.

Le sens du transistor est correct pour une protection contre l'inversion. Le défaut est la grille : `VGS = 0 - ALIM`.

| ALIM | \|VGS\| | Part du maximum (12 V) |
|---|---|---|
| 8,4 V (2S pleine) | 8,4 V | 70 % |
| **9 V** | **9 V** | **75 %** |
| 12 V | 12 V | 100 %, aucune marge |
| 12,6 V (3S pleine) | 12,6 V | dépassé |
| 20 V (USB-C, VbusMax1 fermé, JP8 fermé) | 20 V | 167 % |
| 24 V | 24 V | 200 % |

Au-delà du maximum, l'oxyde de grille peut claquer, tout de suite ou plus tard. Si la grille se met en court-circuit avec la source, `ALIM` est reliée à la masse sans résistance pour limiter le courant.

### Pourquoi 9 V dans le firmware

- 25 % de marge sous le maximum de Q1. 12 V n'en laisse aucune, et une batterie 3S pleine le dépasse.
- Compatible avec une batterie 2S et au-dessus du minimum du DRV8316 (4,5 V).
- **Le firmware ne protège pas Q1.** Aucune entrée ne mesure `ALIM`. La valeur déclarée sert au calcul du rapport cyclique ; c'est l'alimentation réelle qui doit rester à 9 V ou moins.
- **Le moteur reçoit plus qu'avant à alimentation égale.** SimpleFOC calcule `rapport cyclique = tension demandée / tension déclarée`. Avec 24 V déclarés et 9 V réels, une demande de 6 V donnait 2,25 V. Avec 9 V déclarés, elle donne bien 6 V.

## 2. Le courant réel

### La piste vers le DRV8316 limite avant Q1

Le seul chemin entre Q1 et les broches VM de U5 passe par une piste de **0,2 mm sur la couche interne In4.Cu**, longue de 16,6 mm, de (100,65 ; 82,375) à (90,95 ; 91,9). Vérifié en retirant ces segments : U5 n'est plus relié à Q1. Les Gerber publiés contiennent la même piste. Il n'y a pas de plan `ALIM`.

Estimation IPC-2221, `I = k × ΔT^0,44 × S^0,725`, S en mil², k = 0,024 à l'intérieur et 0,048 à l'extérieur, cuivre de 35 µm d'après l'empilage du PCB :

| Piste | +10 °C | +20 °C | +30 °C |
|---|---|---|---|
| 0,2 mm interne, 35 µm | 0,37 A | **0,51 A** | 0,60 A |
| 0,2 mm interne, 17,5 µm | 0,23 A | 0,31 A | 0,37 A |
| 1 mm externe, 35 µm | 2,4 A | 3,2 A | 3,9 A |

L'épaisseur réelle des couches internes est à confirmer avec le fabricant du PCB.

### Courant d'entrée et courant moteur

`I_entrée ≈ 1,5 × Uq × Iq / ALIM`, pertes négligées.

- Réglage actuel (Uq = 6 V au maximum, ALIM = 9 V) : `I_entrée ≈ Iq` à pleine tension.
- Cas extrême du DRV8316 (8 A en pointe, `Uq = ALIM / √3`) : environ 6,9 A.

Le courant réel n'a jamais été mesuré, et la résistance du moteur n'est pas connue. Le firmware n'utilise pas les mesures de courant du DRV8316.

### Échauffement de Q1

Hypothèses : 50 °C ambiants, jonction à 125 °C, `I = √((75 / RθJA) / RDS(on) à chaud)`.

| Transistor | RDS(on) à chaud | RθJA | Courant continu | Perte à 4 A |
|---|---|---|---|---|
| AO3401A | 75 mΩ (max. à 125 °C) | 125 °C/W | 2,8 A | 1,2 W, soit +150 °C |
| DMP4065S | 120 mΩ (estimé, ×1,5) | 90 °C/W | 2,6 A | 1,9 W, soit +173 °C |
| DMP4015SPS | 16,5 mΩ (estimé, ×1,5) | 49 à 96 °C/W | 6,9 à 9,6 A | 0,26 W, soit +13 à +25 °C |
| AO4485 | 23 mΩ (max. à 125 °C) | 75 °C/W | 6,6 A | 0,37 W, soit +28 °C |

Les RθJA de 125, 90 et 49 °C/W supposent 1 pouce carré de cuivre de 2 oz. Q1 n'a ici qu'une piste de 1 mm : le résultat réel sera moins bon. Les « 4 A » de l'AO3401A ne sont donc pas un courant utilisable sur cette carte.

## 3. Solutions

### A. Garder l'AO3401A, ajouter une Zener et une résistance

- Rg = 10 kΩ, boîtier 0603, entre grille et `GND`.
- Dz = BZT52C9V1 (SOD-123), cathode sur la source (`ALIM`), anode sur la grille.

Calculs :

- Zener : 8,5 à 9,6 V à 5 mA. Avec +7 mV/°C et 60 °C d'écart, 10,0 V au plus : 17 % sous les 12 V. Une 10 V donnerait 11,1 V : trop juste.
- À 24 V : `(24 - 9,1) / 10 kΩ = 1,5 mA`, soit 22 mW dans Rg et 14 mW dans Dz.
- À 35 V : 2,6 mA, soit 67 mW dans Rg. Un boîtier 0402 (souvent 63 mW) serait trop juste, d'où le 0603.
- Sous 8,5 V, la Zener ne conduit presque pas : `|VGS| ≈ ALIM`. À 5 V, le RDS(on) reste spécifié (60 mΩ au plus à 4,5 V).
- Coupure : `10 kΩ × 645 pF ≈ 6 µs`.

Limites : VDS de 30 V seulement, donc 20 % de marge pour 24 V inversés, et le courant reste celui de l'AO3401A.

**Usage : modifier une carte existante pour les essais. Pas pour un produit à 24 V.**

### B. DMP4065S dans la même empreinte, sans autre composant

- SOT-23, 40 V, ±20 V. Brochage à vérifier sur la fiche avant tout montage.
- Grille à la masse : 12,6 V donnent 63 % du maximum, 15 V 75 %, **24 V le dépassent**.
- RDS(on) plus élevé que l'AO3401A : 80 mΩ au plus à 10 V.

**Usage : 12 à 15 V à faible courant, sans refaire le routage de Q1. Pour 24 V, il faut aussi la Zener et la résistance de A.**

### C. DMP4015SPS avec Zener et résistance (recommandée)

- PowerDI5060-8, 40 V, ±25 V, 11 mΩ au plus à 10 V, 15 mΩ à 4,5 V.
- Même Rg et même Dz qu'en A. Sans elles, 24 V ne laisseraient que 4 % de marge sous 25 V.
- `|VGS|` limité à 10,0 V : 40 % du maximum de 25 V.
- VDS : 24 V inversés font 60 % des 40 V.
- Coupure : `10 kΩ × 4,2 nF ≈ 42 µs`.

Autre référence possible : AO4485 (SO-8, 40 V, ±20 V, 15 mΩ à 10 V), avec la même Zener.

### Comparaison

| | A | B | C |
|---|---|---|---|
| ALIM conseillée | 20 V | 15 V | 24 V |
| Courant continu estimé de Q1 | 2,8 A | 1,9 à 2,6 A | 6,9 à 9,6 A |
| Composants ajoutés | 2 | 0 | 2 |
| Nouvelle empreinte pour Q1 | non | non | oui |
| Modifiable à la main | oui | oui | non |

Aucune de ces valeurs ne lève la limite d'environ 0,5 A de la piste interne.

## 4. Routage (à faire et à contrôler au DRC)

1. **Grille (A et C).** La pastille 1 est en (113,35 ; 81,5), au bout d'une piste `GND` de 0,9 mm qui vient de J6. Couper cette piste, placer Rg entre elle et la grille, et Dz entre la grille et la piste `ALIM` de 1 mm située en y = 82,85, au plus près de Q1.
2. **Q1 (C).** Le PowerDI5060-8 mesure environ 5 × 6 mm. Il faut déplacer les vias `ALIM` en x = 117 à 117,7, et garder l'écart avec le trou de fixation H3 et les vias `3V3_BUCK` vers (113 ; 85). Prévoir du cuivre côté drain (`/VM`), qui évacue la chaleur.
3. **Alimentation de U5 (indispensable).** Remplacer la piste de 0,2 mm par une zone `ALIM`. Largeur pour +20 °C, cuivre de 35 µm :
   - 4 A : 1,3 mm en externe, 3,5 mm en interne ;
   - 6 A : 2,3 mm en externe, 6,1 mm en interne.
   Multiplier aussi les vias : leur perçage n'est que de 0,2 mm.
4. **Condensateur de réserve.** `ALIM` ne porte que 1,2 µF environ (C25, C28, C38). TI demande un condensateur de réserve sur VM, et des condensateurs prévus pour deux fois la tension normale, donc 50 V pour 24 V. La nomenclature ne donne pas la tension de C25, C26 et C28.

## 5. Inversion de polarité

Même comportement pour A, B et C, XT30 seul branché à l'envers :

- `/VM` = -24 V, `ALIM` ≈ 0 V, grille à 0 V : `VGS ≈ 0`, le transistor est bloqué ;
- la diode interne (anode au drain) est bloquée elle aussi ;
- Q1 supporte 24 V entre drain et source ;
- la Zener ne conduit pas.

Deux cas où la protection ne suffit pas :

- **Inversion juste après une coupure.** Si `ALIM` est encore chargée à +24 V, Q1 voit jusqu'à 48 V, plus que les 40 V de B et C. Avec 100 µF et 15 mA de consommation, la décharge prend environ 160 ms. Attendre l'extinction de la LED avant de rebrancher.
- **USB-C présent (JP8 fermé).** `ALIM` est alimentée, donc `VGS` est négatif et Q1 conduit. Le XT30 est alors sous tension, et une batterie inversée est mise en court-circuit à travers Q1. **Ne jamais utiliser les deux entrées ensemble.** Laisser JP8 ouvert avec le XT30. La bonne correction est une séparation des deux sources, à étudier à part.

## 6. Essais avant toute vente

Alimentation de laboratoire limitée en courant, moteur débranché au début.

1. Révision 1.2.2 non modifiée : 5 V puis 9 V, limite à 0,3 A. Ne pas dépasser 9 V.
2. Capteur : réponse à 0x40, puis refus de démarrer sans aimant et avec SDA débranché.
3. Capteur perdu en marche : coupure du moteur, et reset si SDA est tenu à la masse.
4. Carte corrigée : mesurer `|VGS|` à 5, 9, 12, 20 et 24 V. Il doit rester sous 10,5 V.
5. Inversion à 5, 12 puis 24 V, limite à 0,1 A : `ALIM` doit rester proche de 0 V.
6. Courant par paliers avec caméra thermique : Q1, piste ou zone `ALIM`, U5.
7. Freinage du moteur : mesurer la remontée de tension sur `ALIM`.

## Sources

- AO3401A, AOS, rév. 3.1 (décembre 2023) : p. 1, VDS -30 V, VGS ±12 V, RθJA ; p. 2, RDS(on), Ciss. <https://www.aosmd.com/sites/default/files/res/datasheets/AO3401A.pdf>
- DMP4065S, Diodes Inc., DS37646 rév. 3 : p. 2, tensions, courants, RθJA ; p. 3, RDS(on). <https://www.diodes.com/assets/Datasheets/DMP4065S.pdf>
- DMP4015SPS, Diodes Inc., DS35518 rév. 13 : p. 2. <https://www.diodes.com/assets/Datasheets/DMP4015SPS.pdf>
- AO4485, AOS, rév. 1.1 : p. 1 et 2. <https://www.aosmd.com/sites/default/files/res/datasheets/AO4485.pdf>
- BZT52C9V1 et BZT52C10, Diodes Inc., DS18004 : p. 2. <https://www.diodes.com/assets/Datasheets/ds18004.pdf>
- DRV8316-Q1, TI, SLVSGK9 : p. 4 (DRVOFF), p. 5 (VM), p. 6 (4,5 à 35 V, 8 A en pointe), p. 81 (condensateur de réserve). <https://www.ti.com/lit/ds/symlink/drv8316-q1.pdf>
- CYPD3177, Infineon, 002-25383 rév. C : p. 5 (I2C 0x08), p. 10 (tensions demandées). <https://www.infineon.com/assets/row/public/documents/24/49/infineon-cypd3177-24lqxq-datasheet-en.pdf>
- AS5600L, Infineon (ex ams OSRAM), V1.0 : p. 13 et 25 (adresse 0x40), p. 20 et 21 (STATUS). <https://www.infineon.com/assets/row/public/documents/24/49/infineon-as5600l-datasheet-en.pdf>
- Largeur des pistes : formule IPC-2221, estimation prudente et non mesure.
