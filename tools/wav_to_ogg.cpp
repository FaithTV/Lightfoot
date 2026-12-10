// Turns a WAV (or FLAC/OGG) file into Ogg Vorbis using SFML's own encoder, so
// music ships at about a tenth of the size without installing anything else.
// SFML 2.6 plays OGG but not MP3, so for an MP3 run tools/mp3_to_wav first.
//
// CMake builds it as the optional target `wav_to_ogg` (not part of a normal build):
//   cmake --build out/build/x64-debug --target wav_to_ogg
// Run it from the bin folder, next to the SFML DLLs:
//   wav_to_ogg <in.wav> <out.ogg>
#include <SFML/Audio.hpp>
#include <cstdio>
#include <vector>

int main(int argc, char **argv) {
  if (argc != 3) {
    std::fprintf(stderr, "usage: wav_to_ogg <in.wav> <out.ogg>\n");
    return 2;
  }
  sf::InputSoundFile in;
  if (!in.openFromFile(argv[1]))
    return 1;
  sf::OutputSoundFile out;
  if (!out.openFromFile(argv[2], in.getSampleRate(), in.getChannelCount()))
    return 1;
  std::vector<sf::Int16> buffer(65536);
  sf::Uint64 total = 0;
  while (sf::Uint64 count = in.read(buffer.data(), buffer.size())) {
    out.write(buffer.data(), count);
    total += count;
  }
  std::printf("%s: %llu samples, %u Hz, %u channels\n", argv[2], static_cast<unsigned long long>(total),
              in.getSampleRate(), in.getChannelCount());
  return 0;
}
