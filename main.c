#include <SDL3/SDL.h>
#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_init.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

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

int16_t *convert24_to_16(uint8_t *data, size_t size) {
    int16_t *formatedData = malloc(size / 3 * sizeof(int16_t));
    int outIndex = 0;
    for (int i = 0; i < size; i += 3) {
        formatedData[outIndex] = (data[i + 2] << 8) | data[i + 1];
        outIndex++;
    }

    return formatedData;
}

int main(int argc, char **argv) {
    if (!SDL_Init(SDL_INIT_AUDIO)) {
        printf("SDL initialization failed");
        return 1;
    }

    struct wav_header header = {0};
    char filePath[100] = {0};
    realpath(argv[1], filePath);
    FILE *file = fopen(filePath, "rb");

    if (fread(&header, sizeof(struct wav_header), 1, file) != 1) {
        printf("Failed to read the file");
        return 1;
    }

    printf("riff %.4s\n \
        size: %i\n \
        type: %.4s\n \
        ftmid: %.4s\n \
        ftmsize: %i\n \
        formatTag: %04x\n \
        channels: %i\n \
        samplesPerSec: %i\n \
        avgBytesPerSec: %i\n \
        blockAlign: %i\n \
        bitsPerSample: %i\n \
        dataChunkId: %.4s\n \
        dataSize: %i\n",
           header.riff, header.fileSize, header.fileType, header.ftmChunkId,
           header.ftmSize, header.formatTag, header.channels,
           header.samplesPerSec, header.avgBytesPerSec, header.blockAlign,
           header.bitsPerSample, header.dataChunkId, header.dataChunkSize);

    int format = SDL_AUDIO_S16LE;
    if (header.bitsPerSample == 8) {
        format = SDL_AUDIO_U8;
    }
    
    SDL_AudioSpec spec = {.format = format,
                          .channels = header.channels,
                          .freq = header.samplesPerSec};

    SDL_AudioStream *stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);

    if (!stream) {
        printf("Failed to open an audio device");
    }

    uint8_t *data = malloc(header.dataChunkSize);
    fread(data, 1, header.dataChunkSize, file);

    int16_t *formatedData = NULL;
    if (header.bitsPerSample == 24) {
        // Scale down to 16bit sample
        formatedData = convert24_to_16(data, header.dataChunkSize);
    } else {
        formatedData = (int16_t *)data;
    }

    SDL_PutAudioStreamData(stream, formatedData, header.dataChunkSize);
    SDL_ResumeAudioStreamDevice(stream);

    // Keep program alive
    while (SDL_GetAudioStreamAvailable(stream) > 0) {
        SDL_Delay(100);
    }

    return 0;
}