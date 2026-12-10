# Music credits

Shipped with the game, so the attribution travels with every copy.

| File | Original | Author | Licence | Changes |
|---|---|---|---|---|
| `sneaky_quirky_a.ogg` | "Sneaky Quirky" (Pixabay ID 375837, file `leberch-sneaky-quirky-375837.mp3`), https://pixabay.com/users/leberch-42823964/ | Leberch (Pixabay) | Pixabay Content License, https://pixabay.com/service/license-summary/ (free use, no attribution required; credited anyway) | Decoded from MP3 (`tools/mp3_to_wav`), re-encoded as Ogg Vorbis (`wav_to_ogg`), since SFML 2.6 can't play MP3. No edits to the audio. Used for the menu, the tutorials and the Museum |
| `sneaky_quirky_b.ogg` | "Sneaky Quirky" (Pixabay ID 375841, file `leberch-sneaky-quirky-375841.mp3`), https://pixabay.com/users/leberch-42823964/ | Leberch (Pixabay) | Pixabay Content License, https://pixabay.com/service/license-summary/ (free use, no attribution required; credited anyway) | As above. Reserved for the later levels (Bank Vault onwards) |

**Originals:** the unedited MP3s are in `assets_src/music/` (not shipped).

**Loudness:** music isn't run through `tools/loudness.py` (that tool mixes to mono, which is fine for effects but not for stereo music). Both tracks measure about -16 (max momentary, K-weighted), within 1 dB of each other, against -28 for the sound effects. The music level is set with `music_volume` in `game/game_parameters.hpp`.

**Pipeline:** `mp3_to_wav in.mp3 tmp.wav`, then `wav_to_ogg tmp.wav out.ogg` (built with `cmake --build out/build/x64-debug --target wav_to_ogg`, run from the bin folder). OGG is about a tenth of the size of WAV.
