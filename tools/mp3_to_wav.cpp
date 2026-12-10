// Decodes anything Windows Media Foundation can read (MP3, say) to a 16-bit PCM WAV.
// Usage: mp3_to_wav <input> <output.wav>
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")

#define CHECK(x) do { HRESULT hr_ = (x); if (FAILED(hr_)) { std::fprintf(stderr, "%s failed: 0x%08lx\n", #x, (unsigned long)hr_); return 1; } } while (0)

int wmain(int argc, wchar_t **argv) {
  if (argc != 3) { std::fprintf(stderr, "usage: mp3_to_wav <in> <out.wav>\n"); return 2; }
  CHECK(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
  CHECK(MFStartup(MF_VERSION));

  IMFSourceReader *reader = nullptr;
  CHECK(MFCreateSourceReaderFromURL(argv[1], nullptr, &reader));
  CHECK(reader->SetStreamSelection((DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE));
  CHECK(reader->SetStreamSelection((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE));

  IMFMediaType *want = nullptr;
  CHECK(MFCreateMediaType(&want));
  CHECK(want->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio));
  CHECK(want->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM));
  CHECK(want->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16));
  CHECK(reader->SetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, want));

  IMFMediaType *got = nullptr;
  CHECK(reader->GetCurrentMediaType((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, &got));
  UINT32 channels = 0, rate = 0;
  CHECK(got->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &channels));
  CHECK(got->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate));

  std::vector<uint8_t> pcm;
  while (true) {
    DWORD flags = 0;
    IMFSample *sample = nullptr;
    CHECK(reader->ReadSample((DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, nullptr, &flags, nullptr, &sample));
    if (flags & MF_SOURCE_READERF_ENDOFSTREAM) { if (sample) sample->Release(); break; }
    if (!sample) continue;
    IMFMediaBuffer *buf = nullptr;
    CHECK(sample->ConvertToContiguousBuffer(&buf));
    BYTE *data = nullptr; DWORD len = 0;
    CHECK(buf->Lock(&data, nullptr, &len));
    pcm.insert(pcm.end(), data, data + len);
    buf->Unlock(); buf->Release(); sample->Release();
  }

  FILE *f = _wfopen(argv[2], L"wb");
  if (!f) { std::fprintf(stderr, "cannot open output\n"); return 1; }
  auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
  auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
  std::fwrite("RIFF", 1, 4, f); u32(36 + (uint32_t)pcm.size()); std::fwrite("WAVE", 1, 4, f);
  std::fwrite("fmt ", 1, 4, f); u32(16); u16(1); u16((uint16_t)channels); u32(rate);
  u32(rate * channels * 2); u16((uint16_t)(channels * 2)); u16(16);
  std::fwrite("data", 1, 4, f); u32((uint32_t)pcm.size()); std::fwrite(pcm.data(), 1, pcm.size(), f);
  std::fclose(f);
  std::printf("ok: %u ch, %u Hz, %.3f s\n", channels, rate, pcm.size() / double(rate * channels * 2));
  reader->Release(); want->Release(); got->Release();
  MFShutdown(); CoUninitialize();
  return 0;
}
