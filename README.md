# MTR_Tiny_MD

> [!WARNING]
> **Warning: do not power this board from 24 V until it is fixed.**
>
> - **Power input:** protection transistor Q1 (AO3401A) is rated for 12 V maximum between gate and source. Its gate is tied directly to ground, so the limit is exceeded above roughly 12 V. Firmware published before December 27, 2026 nevertheless declares 24 V.
> - **Magnetic sensor:** the board carries an AS5600L, at I2C address 0x40 by default. Firmware published before December 27, 2026 queries address 0x36, used by the AS5600, and does not read the on-board sensor.
>
> Based on the schematic, code, and datasheets. Nothing has been verified on a board.

> [!WARNING]
> **Avertissement : n'alimentez pas cette carte en 24 V avant correction.**
>
> - **Entrée d'alimentation :** le transistor de protection Q1 (AO3401A) supporte au maximum 12 V entre grille et source. Sa grille est reliée directement à la masse : la limite est donc dépassée au-delà d'environ 12 V. Le firmware publié avant le 27 décembre 2026 déclare pourtant 24 V.
> - **Capteur magnétique :** la carte porte un AS5600L, à l'adresse I2C 0x40 par défaut. Le firmware publié avant le 27 décembre 2026 interroge l'adresse 0x36, celle de l'AS5600, et ne lit pas le capteur soudé.
>
> Constat établi à partir du schéma, du code et des fiches techniques. Rien n'a été vérifié sur carte.

> [!CAUTION]
> **Not for sale. / Carte à ne pas vendre.**
>
> **EN:** this board must not be sold until the power input is fixed and tested on real hardware. Until then: 9 V maximum, on XT30 or USB-C, never both at once. The motor supply track is only 0.2 mm wide, about 0.5 A by calculation: limit the current of your power supply.
>
> **FR :** cette carte ne doit pas être vendue avant la correction de l'entrée d'alimentation et un essai réel. D'ici là : 9 V au maximum, par XT30 ou par USB-C, jamais les deux ensemble. La piste qui alimente le moteur ne fait que 0,2 mm, soit environ 0,5 A par calcul : limitez le courant de votre alimentation.
>
> The firmware in this repository now reads the sensor at 0x40, keeps the motor off if it does not answer, and declares 9 V. **Not tested on a board.** / Le firmware de ce dépôt lit maintenant le capteur à l'adresse 0x40, laisse le moteur coupé s'il ne répond pas et déclare 9 V. **Non testé sur carte.**
>
> [Input protection study / Étude de la protection d'entrée](Docs/protection-entree-Q1.md) (FR)

<p align="center">

 [![IMAGE ALT TEXT](http://img.youtube.com/vi/xt2y6jAOXSE/0.jpg)](https://www.youtube.com/watch?v=xt2y6jAOXSE "DRV8316 + RP2040 | SimpleFOC | MTR Tiny Motor Driver")

</p>

# Changelog

This changelog provides a summary of the updates and changes made to the Motor Driver - MTR Tiny Motor Driver.

## Revision History:

- Rev: 1.0.3 Date: 20/03/2023
    - Update: Stepper motor controller board
    - Update: Brushless motor controller board

- Rev: 1.1.0 Date: 10/05/2023
    - Update: Overview Board w/ BLDC + Support

- Rev: 1.2.0 Date: 14/09/2023
    - Update: Power Delivery controller
    - Update: Correct SPI wrong connection
    - Update: Update net design (power net)
    - Update: Rx & Tx pinout can be used for CAN

- Rev: 1.2.2 Date: 20/09/2023
    - Update: Add low pass filter for Reset button

# Overview

<p align="center">
    <a>
        <img src="Images/MTR_Tiny_MD.F.png" width="50%" height="50%">
    </a>
    <br>
    <em>Front</em>
</p>

<p align="center">
    <a>
        <img src="Images/MTR_Tiny_MD.B.png" width="50%" height="50%">
    </a>
    <br>
    <em>Back</em>
</p>


**Note:** 
- Please refer to the [schematic](Docs/MTR_Tiny_MD.pdf) for detailed information about the MTR Tiny Motor Driver.
- Please refer to the [presentation](Docs/MTR_MD.pdf) for detailed information about the MTR Tiny Motor Driver.
- Please refer to the [bill of materials](Hardware/MTR_Tiny_MD/bom/bom.html) for detailed information about the MTR Tiny Motor Driver.
