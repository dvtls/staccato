# Staccato (3D-Printed Piano)

This repo contains the firmware + PCB files for a 3D-printed piano. CAD files are not included.

## Notes for reviewers

- <ins>Version Control:</ins> the commit history here is sparse, because I was learning how to properly use Git during this project. In many cases, I made frequent "WIP [date]" commits, squashed them, then committed them with messages like "Working final version 7/4" (commit `cdd342e` on the `key-code` branch). Other times, I went a long time without making any commits.
- <ins>AI Use:</ins> the Python test/plotting scripts in `piano_firmware/python/` were written with AI assistance, since they were primarily for debugging and weren't the focus of this project. The core C++ code in `piano_firmware/` was written by me, with the limited AI assistance described in question #7, Sources & Citations.
- <ins>Working Demo:</ins> This is mainly a 3D-printing/PCB design project. If a code demo is needed, refer to attachments #7 and #8 in the portfolio.
- <ins>Quick Read:</ins> check out `piano_firmware/key.cpp` (keypress/velocity logic), `piano_firmware/piano.cpp` (basic calibration), and `docs/architecture.md` (detailed code explanation, which was written concurrently with the project code).

## Project Overview

Staccato is an experimental 3D-printed piano that uses a compliant-mechanism-based key action. It relies on a custom modular PCB design and firmware that runs on a Raspberry Pi Pico 2W. A connected Raspberry Pi 4B running [FluidSynth](https://www.fluidsynth.org/) with an appropriate soundfont and external speakers is also needed.

If interested in this project, you can also watch the accompanying [YouTube video](https://youtu.be/BAQskCuPaeY).

![Piano PCB Top View](docs/images/image-1.png)
![Piano Top View](docs/images/image-2.png)
![Piano Side View](docs/images/image-3.png)
