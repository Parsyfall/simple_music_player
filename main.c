#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_oldnames.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL.h>

struct wav_header {
  char riff[4]; // RIFF
  uint32_t fileSize;
  char fileType[4];   // WAVE
  char ftmChunkId[4]; // "ftm "
  uint32_t ftmSize;
  uint16_t formatTag;
  uint16_t channels;
  uint32_t samplesPerSec;
  uint32_t avgBytesPerSec;
  uint16_t blockAlign;
  uint16_t bitsPerSample;
  // uint16_t bSize; // Size of the extension (0 or 22)
  // uint16_t validBitsPerSample;
  // uint32_t channelMask; // Speaker position mask
  // char subFormat[16];
  char dataChunkId[4];
  uint32_t dataChunkSize;
};

int main(void) {
    if (!SDL_Init(SDL_INIT_AUDIO)) {
        printf("SDL initialization failed");
        return 1;
    }

    struct wav_header header = {0};
    FILE *file = fopen("file.wav", "rb");

    if (fread(&header, sizeof(struct wav_header), 1, file) != 1) {
        printf("Failed to read the file");
        return 1;
    }

    printf("%.4s|%i|%.4s|%.4s|%i|%04x|%i|%i|%i|%i|%i|%.4s|%i\n", header.riff,
            header.fileSize, header.fileType, header.ftmChunkId, header.ftmSize,
            header.formatTag, header.channels, header.samplesPerSec,
            header.avgBytesPerSec, header.blockAlign, header.bitsPerSample, header.dataChunkId, header.dataChunkSize);

    SDL_AudioSpec spec = {
        .format = SDL_AUDIO_S16LE,
        .channels = header.channels,
        .freq = 48000
    };

    SDL_AudioStream *stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
        &spec,
        NULL,
        NULL
    );

    if (!stream) {
        printf("Failed to open an audio device");
    }

    uint8_t *data = malloc(header.dataChunkSize);
    fread(data, 1, header.dataChunkSize, file);

    // Scale down to 16bit sample
    int16_t *formatedData = malloc(header.dataChunkSize / 3 * sizeof(int16_t));
    int outIndex = 0;
    for(int i = 0; i < header.dataChunkSize; i += 3) {
        formatedData[outIndex] = (data[i + 2] << 8) | data[i + 1];
        outIndex++;
    }

    SDL_PutAudioStreamData(stream, formatedData, header.dataChunkSize);
    SDL_ResumeAudioStreamDevice(stream);

    // Keep program alive
    while (SDL_GetAudioStreamAvailable(stream) > 0) {
        SDL_Delay(100);
    }
    
    return 0;
}