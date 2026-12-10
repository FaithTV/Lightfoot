# Sound credits

Shipped with the game, so the attribution travels with every copy.

| File(s) | Original | Author | Licence | Changes |
|---|---|---|---|---|
| `footsteps/wood_step_01.wav` … `wood_step_06.wav` | "Footstep - Boots (Wood)", https://freesound.org/people/Kyle-Carpio/sounds/415075/ | Kyle-Carpio (Freesound) | CC BY-NC 4.0, https://creativecommons.org/licenses/by-nc/4.0/ | Six single steps cut from the 20 s recording, mixed to mono, short fade in/out, loudness-matched |
| `coins/coin_clink.wav` | "coin-010", https://freesound.org/people/ilyaShevelev/sounds/847340/ | ilyaShevelev (Ilya Shevelev), Freesound | CC0 1.0 (public domain), http://creativecommons.org/publicdomain/zero/1.0/ | Decoded from MP3 to 16-bit WAV, mixed to mono, short fade in/out, loudness-matched. Used for landing, bounces (higher pitch) and picking a coin back up (higher pitch, quiet) |
| `coins/coin_toss.wav` | "tossed coin 4.wav", https://freesound.org/people/rundog/sounds/623078/ | rundog (Freesound) | CC0 1.0 (public domain), http://creativecommons.org/publicdomain/zero/1.0/ | Mixed to mono, cut to the first 0.9 s with a 250 ms fade out, loudness-matched |
| `loot/pickup_treasure.wav`, `guards/guard_alert.wav`, `guards/guard_suspicious.wav`, `player/player_caught.wav`, `player/player_escaped.wav` | `pickupTreasure.wav`, `guardAlert.wav`, `guardSuspicious.wav`, `playerDie.wav`, `playerWin.wav` (8-bit mono WAVs) | Made by the developer with sfxr.me (jsfxr), https://sfxr.me/ | Original sounds made for this game; sfxr.me output is free to use for any purpose | Converted from 8-bit to 16-bit, 3 ms fade in / 8 ms fade out, loudness-matched. Renamed to the game's snake_case naming |
| `doors/door_wood_latch.wav` | "Doors - Wood Door With Latch_1", https://freesound.org/people/PNMCarrieRailfan/sounds/684538/ | PNMCarrieRailfan (Freesound) | CC BY-NC 4.0, https://creativecommons.org/licenses/by-nc/4.0/ | Decoded from MP3 to 16-bit WAV (SFML 2.6 can't play MP3), short fade in/out, loudness-matched |

**Licence note:** the coin sounds are CC0 (no attribution required, credited anyway). The wood footsteps and the door are **NonCommercial**. That's fine for coursework and free distribution, but they would have to be replaced before any commercial release.

**Loudness:** every clip is matched to the same perceived loudness (-28, loudest 400 ms window, K-weighted as in EBU R128) with `python tools/loudness.py normalise resources/sounds -28`. Run `python tools/loudness.py measure resources/sounds` after adding a sound, and normalise it the same way. How loud each sound plays relative to the others is then set by the volume values in `game/game_parameters.hpp`.

**Originals:** the unedited originals are in `assets_src/sounds/`, which is not shipped with the game. That folder also holds a stone footstep ("Footsteps_Stiletto_Stone_Walk04.wav" by marb7e / Patrick-Raul Babinsky, https://freesound.org/people/marb7e/sounds/620346/, CC BY 4.0), which the game no longer uses since every speed now uses the wood steps. MP3s are converted with `tools/mp3_to_wav.cpp`, which uses the Windows Media Foundation decoder built into Windows, so nothing extra needs installing. Build it from a VS developer prompt with `cl /EHsc tools\mp3_to_wav.cpp`, then run `mp3_to_wav in.mp3 out.wav`.
