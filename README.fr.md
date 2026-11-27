# Synthé MIDI sur STM32 – traitement audio temps réel sur la STM32F746 Discovery

*[English version](README.md)*

Un synthétiseur soustractif monophonique qui tourne sur la carte **STM32F746G-DISCO**. Un clavier MIDI USB joue les notes, un oscillateur en dents de scie passe par une **enveloppe ADSR** et un **filtre passe-bas IIR d'ordre 4**, et le résultat sort par le codec audio WM8994 de la carte à **44,1 kHz**. Réalisé pendant le module de traitement du signal (TSI) de l'ENIB, au printemps 2024.

![Chaîne du synthé](docs/img/synth_chain.png)

## Fonctionnement

Tout se passe dans l'interruption audio (`BSP_AUDIO_SAI_Interrupt_CallBack`), à chaque échantillon :

1. **Oscillateur** : un accumulateur de phase génère une dent de scie à la fréquence de la dernière note MIDI.
2. **Enveloppe ADSR** : une machine à états avec attaque 0,1 s, déclin 0,1 s, maintien 0,8 et relâchement 0,5 s. Un message note-on lance l'attaque et un message note-off lance le relâchement.
3. **Filtre** : un passe-bas de Butterworth d'ordre 4, réalisé avec deux cellules biquadratiques en cascade (`IIR_filter.c`). Les coefficients sont **calculés sur la carte**, avec pré-distorsion de fréquence et transformée bilinéaire, à chaque nouvelle note. La fréquence de coupure vaut la valeur du bouton CC MIDI × la fréquence de la note : le filtre suit le clavier.
4. L'échantillon est mis à l'échelle sur 16 bits et envoyé au codec.

La pile USB hôte (STM32 USB Host Library, classe MIDI) reçoit les messages du clavier : note-on (`0x90`), note-off (`0x80`) et control change (`0xB0`).

## Organisation du dépôt

```
firmware/stm32f746_disco/   projet STM32 System Workbench / CubeIDE (version finale du synthé)
  src/main.c                oscillateur, ADSR, gestion MIDI, callback audio
  src/IIR_filter.c          calcul des coefficients de Butterworth sur la carte et filtre biquad
  src/FIR_filter.c          filtre RIF (forme directe)
firmware_variants/          versions précédentes de main.c pendant le labo :
  main_sine_table.c         sinus à partir d'une table
  main_fir_line_in.c        filtre RIF CMSIS-DSP sur l'entrée ligne
  main_fir_sawtooth.c       dent de scie à travers le filtre RIF
python/                     scripts de conception des filtres et de génération des tables
  FIR.py                    synthèse d'un RIF par fenêtrage (Hamming), module et phase
  synthese_iir_ordre4.py    Butterworth d'ordre 4 par transformée bilinéaire
  gene_coeffs_IIR.py        même filtre avec scipy.signal.iirfilter, pour comparer
  gene_dent_scie.py, square.py, triangle.py   tables de formes d'onde (python/tables/)
  plot_synth.py             reproduit la chaîne de traitement de la carte (figure ci-dessus)
```

## Compiler et lancer

1. Importer `firmware/stm32f746_disco` dans STM32CubeIDE (*File > Import > Existing Projects into Workspace*).
2. Compiler et flasher la STM32F746G-DISCO.
3. Brancher un clavier MIDI USB sur le port USB OTG FS et un casque sur la sortie audio. La LED verte s'allume quand le clavier est reconnu.
4. Jouer. Le bouton CC du clavier règle la coupure du filtre.

Pour régénérer la figure :
```bash
pip install numpy scipy matplotlib
python python/plot_synth.py docs/img/synth_chain.png
```

## Crédits

Module TSI de l'ENIB, 2024. Le support de carte (initialisation du codec, classe MIDI de l'USB hôte, modèle de projet) a été fourni par l'équipe pédagogique de l'ENIB. L'oscillateur, l'ADSR, la gestion MIDI, les scripts de conception des filtres et le calcul des coefficients IIR sur la carte sont mon travail. La HAL STM32, CMSIS-DSP et l'USB Host Library gardent leurs propres licences.
