# STM32 MIDI Synth – Real-Time Audio DSP on the STM32F746 Discovery

*[Version française](README.fr.md)*

A monophonic subtractive synthesizer that runs on the **STM32F746G-DISCO** board. A USB MIDI keyboard plays the notes, a sawtooth oscillator goes through an **ADSR envelope** and a **4th-order IIR low-pass filter**, and the result comes out of the on-board WM8994 audio codec at **44.1 kHz**. Built during the digital signal processing module (TSI) at ENIB, spring 2024.

![Synth signal chain](docs/img/synth_chain.png)

## How it works

Everything happens in the audio interrupt (`BSP_AUDIO_SAI_Interrupt_CallBack`), once per sample:

1. **Oscillator**: a phase accumulator generates a sawtooth at the frequency of the last MIDI note.
2. **ADSR envelope**: a state machine with attack 0.1 s, decay 0.1 s, sustain 0.8 and release 0.5 s. A note-on message starts the attack and a note-off message starts the release.
3. **Filter**: a 4th-order Butterworth low-pass, implemented as two cascaded biquads (`IIR_filter.c`). The coefficients are **computed on the board** with frequency pre-warping and the bilinear transform each time a note is played. The cutoff is the MIDI CC knob value × the note frequency, so the filter follows the keyboard.
4. The sample is scaled to 16 bits and sent to the codec.

The USB host stack (STM32 USB Host Library, MIDI class) receives the keyboard messages: note on (`0x90`), note off (`0x80`) and control change (`0xB0`).

## Repository layout

```
firmware/stm32f746_disco/   STM32 System Workbench / CubeIDE project (final synth version)
  src/main.c                oscillator, ADSR, MIDI handling, audio callback
  src/IIR_filter.c          on-board Butterworth coefficient computation and biquad filter
  src/FIR_filter.c          FIR filter (direct form)
firmware_variants/          earlier main.c versions from the lab:
  main_sine_table.c         sine wave from a lookup table
  main_fir_line_in.c        CMSIS-DSP FIR filter on the line input
  main_fir_sawtooth.c       sawtooth oscillator through the FIR filter
python/                     filter design and table generation scripts
  FIR.py                    windowed FIR design (Hamming), magnitude and phase plots
  synthese_iir_ordre4.py    4th-order Butterworth design by bilinear transform
  gene_coeffs_IIR.py        same filter with scipy.signal.iirfilter, for comparison
  gene_dent_scie.py, square.py, triangle.py   waveform tables (python/tables/)
  plot_synth.py             reproduces the board's signal chain (figure above)
```

## Build and run

1. Import `firmware/stm32f746_disco` into STM32CubeIDE (*File > Import > Existing Projects into Workspace*).
2. Build and flash the STM32F746G-DISCO.
3. Plug a USB MIDI keyboard into the USB OTG FS port and headphones into the audio output. The green LED lights up when the keyboard is recognised.
4. Play. The CC knob of the keyboard sets the filter cutoff.

To regenerate the figure:
```bash
pip install numpy scipy matplotlib
python python/plot_synth.py docs/img/synth_chain.png
```

## Credits

ENIB TSI module, 2024. The board support package (codec initialisation, USB host MIDI class, project template) was provided by the ENIB teaching staff. The oscillator, ADSR, MIDI handling, filter design scripts and on-board IIR coefficient computation are my work. The STM32 HAL, CMSIS-DSP and the USB Host Library keep their own licences.
