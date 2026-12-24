# Third-party notices

Full texts and credits that travel with an Overbar release archive, next to root `LICENSE` and `NOTICE`.

| File | What |
|---|---|
| [../LICENSE](../LICENSE) | Overbar itself: PolyForm Noncommercial 1.0.0. |
| [MIT-PulseMan.txt](MIT-PulseMan.txt) | PulseMan MIT (copied overlay menu / font). Copied sources keep `Copyright (c) 2026 The pulseman authors`. |
| [MIT-MMPX.txt](MIT-MMPX.txt) | The MMPX pixel filter (`src/pixel.c`): MIT, Morgan McGuire and Mara Gagiu. |
| [../third_party/inter/OFL.txt](../third_party/inter/OFL.txt) | Inter, the vector overlay's font (SIL OFL 1.1). stb_truetype (public domain / MIT) is credited in `THIRD_PARTY.md`. |
| [../mister/README.md](../mister/README.md) | MiSTer filter, gamma, shadow mask and preset files: GPL-3.0 data from MiSTer-devel, unchanged, with their authors (Soltan_G42, Tonurics, TrashUncle and those named in each file). Ship that README inside the copied `mister` folder. |

Not shipped in this v1 scaffold (listed so a later unit drops the texts here when the files land):

- Nuked-OPN2 — LGPL-2.1+ (Genesis FM extra; `FM_CORES=ymfm` avoids it)
- ymfm — BSD-3
- Shipped RetroArch allowlist shaders — PD / CC0 / MIT / BSD / ISC / Apache-2.0 header required. GPL, NC, and unlicensed shaders are **not** shipped; users may drop them in `shaders/` for local load only.
