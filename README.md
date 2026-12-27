# MTR_Tiny_MD

> [!WARNING]
> **Warning: do not power this board from 24 V until it is fixed.**
>
> - **Power input:** protection transistor Q1 (AO3401A) is rated for 12 V maximum between gate and source. Its gate is tied directly to ground, so the limit is exceeded above roughly 12 V. The published firmware nevertheless declares 24 V.
> - **Magnetic sensor:** the board carries an AS5600L, at I2C address 0x40 by default. The published firmware queries address 0x36, used by the AS5600. As is, it does not read the on-board sensor.
>
> Based on the schematic, code, and datasheets. Nothing has been verified on a board.

> [!WARNING]
> **Avertissement : n'alimentez pas cette carte en 24 V avant correction.**
>
> - **Entrée d'alimentation :** le transistor de protection Q1 (AO3401A) supporte au maximum 12 V entre grille et source. Sa grille est reliée directement à la masse : la limite est donc dépassée au-delà d'environ 12 V. Le firmware publié déclare pourtant 24 V.
> - **Capteur magnétique :** la carte porte un AS5600L, à l'adresse I2C 0x40 par défaut. Le firmware publié interroge l'adresse 0x36, celle de l'AS5600. Tel quel, il ne lit pas le capteur soudé.
>
> Constat établi à partir du schéma, du code et des fiches techniques. Rien n'a été vérifié sur carte.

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
