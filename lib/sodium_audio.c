#include "sodium_audio.h"

#include "sodium_common.h"

#include <SDL3/SDL.h>

#include <vorbis/vorbisfile.h>

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#if !defined(_WIN32)
#include <strings.h>
#endif

#define SODIUM_AUDIO_MAX_SOUNDS 32
#define SODIUM_AUDIO_VOICES 64
#define SODIUM_AUDIO_MAX_CHANNELS 32
#define SODIUM_AUDIO_MAX_MIX_CHANNELS 8
#define SODIUM_AUDIO_RATE 48000
#define SODIUM_AUDIO_DEFAULT_CHANNELS 2
#define SODIUM_AUDIO_MIX_FRAMES 4096
#define SODIUM_AUDIO_MUSIC_CHUNK 4096
#define SODIUM_AUDIO_STREAM_RING_SECONDS 2
#define SODIUM_AUDIO_MAX_RATE 192000
#define SODIUM_AUDIO_MUSIC_TRACKS 8
#define SODIUM_AUDIO_STREAM_SOUNDS 32
#define SODIUM_AUDIO_STREAM_VOICES 8
#define SODIUM_AUDIO_TWO_PI 6.283185307179586f
#define SODIUM_AUDIO_REVERB_COMBS 4
#define SODIUM_AUDIO_REVERB_ALLPASSES 2
#define SODIUM_AUDIO_REVERB_CHANNELS 2
#define SODIUM_AUDIO_REVERB_STEREO_SPREAD 23
#define SODIUM_AUDIO_REVERB_FEEDBACK_BASE 0.70f
#define SODIUM_AUDIO_REVERB_FEEDBACK_SCALE 0.28f
#define SODIUM_AUDIO_REVERB_FEEDBACK_MAX 0.98f
#define SODIUM_AUDIO_REVERB_DAMPING_SCALE 0.4f
#define SODIUM_AUDIO_REVERB_COMB_MIX 0.25f
#define SODIUM_AUDIO_REVERB_ALLPASS_FEEDBACK 0.5f
#define SODIUM_AUDIO_MIN_PITCH 0.01f
#define SODIUM_AUDIO_MAX_PITCH 16.0f

static const float sodium_audio_comb_seconds[SODIUM_AUDIO_REVERB_COMBS] = {
    0.0253f, 0.0269f, 0.0290f, 0.0307f};
static const float sodium_audio_allpass_seconds[SODIUM_AUDIO_REVERB_ALLPASSES] = {0.0126f,
                                                                                  0.0100f};

typedef struct SodiumSoundData {
    float* samples;
    uint32_t floatCount;
    float volume;
    float pan;
    float cutoff;
    float pitch;
    float x;
    float y;
    float maxDistance;
    int spatial;
    int looping;
    int used;
} SodiumSoundData;

typedef struct SodiumVoice {
    int soundId;
    double position;
    int active;
    float filterState[SODIUM_AUDIO_MAX_MIX_CHANNELS];
} SodiumVoice;

typedef struct SodiumMusicDecoder {
    int ogg;
    OggVorbis_File vorbis;
    SDL_IOStream* io;
    Sint64 dataStart;
    Uint64 dataLength;
    Uint64 dataRemaining;
    Uint64 bytesPerSecond;
    Uint32 frameBytes;
    int channels;
    int sourceBits;
    double duration;
    SDL_AudioStream* converter;
} SodiumMusicDecoder;

typedef struct SodiumStreamSoundData {
    char* path;
    double duration;
    float volume;
    float pan;
    float cutoff;
    float x;
    float y;
    float maxDistance;
    float fadeIn;
    int spatial;
    int used;
} SodiumStreamSoundData;

typedef struct SodiumStreamData {
    char* path;
    unsigned char* memoryData;
    int memorySize;
    float* ring;
    uint32_t capacity;
    uint32_t readFrame;
    uint32_t writeFrame;
    uint32_t available;
    float volume;
    float pan;
    float cutoff;
    float filterState[SODIUM_AUDIO_MAX_MIX_CHANNELS];
    float x;
    float y;
    float maxDistance;
    int spatial;
    float fade;
    float fadeFrom;
    float fadeTo;
    double fadeElapsed;
    double fadeDuration;
    double startSeconds;
    double duration;
    double positionSeconds;
    uint64_t totalFrames;
    SDL_Thread* thread;
    int ownsPath;
    int used;
    int soundIndex;
    int playing;
    int paused;
    int looping;
    int finished;
    int quit;
    int fading;
    int fadeStop;
} SodiumStreamData;

typedef struct SodiumReverbChannel {
    float* storage;
    float* comb[SODIUM_AUDIO_REVERB_COMBS];
    uint32_t combLength[SODIUM_AUDIO_REVERB_COMBS];
    uint32_t combIndex[SODIUM_AUDIO_REVERB_COMBS];
    float combStore[SODIUM_AUDIO_REVERB_COMBS];
    float* allpass[SODIUM_AUDIO_REVERB_ALLPASSES];
    uint32_t allpassLength[SODIUM_AUDIO_REVERB_ALLPASSES];
    uint32_t allpassIndex[SODIUM_AUDIO_REVERB_ALLPASSES];
} SodiumReverbChannel;

typedef struct SodiumReverb {
    SodiumReverbChannel channels[SODIUM_AUDIO_REVERB_CHANNELS];
    int channelCount;
    int initialized;
    float wet;
    float room;
    float damping;
} SodiumReverb;

static SodiumReverb g_reverb = {.room = 0.5f, .damping = 0.5f};
static SDL_AudioStream* g_stream;
static SDL_Mutex* g_lock;
static SDL_AudioSpec g_mixSpec;
static SDL_AudioSpec g_outputSpec;
static SodiumAudioFormat g_configuredFormat = SODIUM_AUDIO_F32;
static int g_configuredRate = SODIUM_AUDIO_RATE;
static int g_configuredChannels = SODIUM_AUDIO_DEFAULT_CHANNELS;
static int g_outputBytesPerSample;
static SodiumSoundData g_sounds[SODIUM_AUDIO_MAX_SOUNDS];
static SodiumVoice g_voices[SODIUM_AUDIO_VOICES];
static float g_mixBuffer[SODIUM_AUDIO_MIX_FRAMES * SODIUM_AUDIO_MAX_MIX_CHANNELS];
static float g_reverbDry[SODIUM_AUDIO_MIX_FRAMES * SODIUM_AUDIO_MAX_MIX_CHANNELS];
static Sint32 g_outputBuffer[SODIUM_AUDIO_MIX_FRAMES * SODIUM_AUDIO_MAX_MIX_CHANNELS];
static float g_masterVolume = 1.0f;
static SodiumAudioCallback g_mixCallback;
static void* g_mixCallbackUser;
static float g_effectBusVolume = 1.0f;
static float g_musicBusVolume = 1.0f;
static float g_listenerX;
static float g_listenerY;
static SodiumStreamData g_music[SODIUM_AUDIO_MUSIC_TRACKS];
static SodiumStreamData g_streamVoices[SODIUM_AUDIO_STREAM_VOICES];
static SodiumStreamSoundData g_streamSounds[SODIUM_AUDIO_STREAM_SOUNDS];
static int g_voiceCursor;
static int g_initialized;
static char g_error[512];

static int sodium_audio_is_ogg(const char* fileName);
static int sodium_audio_load_ogg(const char* fileName, Uint8** data, int* length,
                                 SDL_AudioSpec* spec);
static int sodium_audio_load_ogg_io(SDL_IOStream* io, Uint8** data, int* length,
                                    SDL_AudioSpec* spec);
static SodiumSound sodium_audio_store_sound(Uint8* converted, int convertedLength);
static void sodium_audio_stream_mix(int frames);
static void sodium_audio_stream_stop(SodiumStreamData* stream);
static int sodium_audio_reverb_init(void);
static void sodium_audio_reverb_free(void);
static void sodium_audio_reverb_process(int frames);

static void sodium_audio_error(const char* message) {
    snprintf(g_error, sizeof g_error, "%s", message);
    fprintf(stderr, "sodium_audio: %s\n", message);
}

static void sodium_audio_sdl_error(const char* function) {
    snprintf(g_error, sizeof g_error, "%s: %s", function, SDL_GetError());
    fprintf(stderr, "sodium_audio: %s\n", g_error);
}

static int sodium_audio_mix_frame_bytes(void) {
    return (int)(sizeof(float) * (size_t)g_mixSpec.channels);
}

static int sodium_audio_ring_frames(void) {
    const int rate = g_mixSpec.freq > 0 ? g_mixSpec.freq : SODIUM_AUDIO_RATE;
    return rate * SODIUM_AUDIO_STREAM_RING_SECONDS;
}

static SDL_AudioFormat sodium_audio_sdl_format(SodiumAudioFormat format) {
    switch (format) {
        case SODIUM_AUDIO_S16:
            return SDL_AUDIO_S16;
        case SODIUM_AUDIO_S32:
            return SDL_AUDIO_S32;
        case SODIUM_AUDIO_U8:
            return SDL_AUDIO_U8;
        case SODIUM_AUDIO_F32:
        default:
            return SDL_AUDIO_F32;
    }
}

static int sodium_audio_format_from_sdl(SDL_AudioFormat format, SodiumAudioFormat* out) {
    switch (format) {
        case SDL_AUDIO_U8:
            *out = SODIUM_AUDIO_U8;
            return 1;
        case SDL_AUDIO_S16:
            *out = SODIUM_AUDIO_S16;
            return 1;
        case SDL_AUDIO_S32:
            *out = SODIUM_AUDIO_S32;
            return 1;
        case SDL_AUDIO_F32:
            *out = SODIUM_AUDIO_F32;
            return 1;
        default:
            return 0;
    }
}

static void sodium_audio_mix(int frames) {
    const int channels = g_mixSpec.channels;
    const size_t sampleCount = (size_t)frames * (size_t)channels;
    memset(g_mixBuffer, 0, sizeof(float) * sampleCount);

    SDL_LockMutex(g_lock);
    for (int index = 0; index < SODIUM_AUDIO_VOICES; index++) {
        SodiumVoice* voice = &g_voices[index];
        if (!voice->active) {
            continue;
        }
        SodiumSoundData* sound = &g_sounds[voice->soundId];
        float pan = sound->pan;
        float spatial = 1.0f;
        if (sound->spatial && sound->maxDistance > 0.0f) {
            const float dx = sound->x - g_listenerX;
            const float dy = sound->y - g_listenerY;
            const float distance = sqrtf(dx * dx + dy * dy);
            spatial = 1.0f - distance / sound->maxDistance;
            if (spatial < 0.0f) {
                spatial = 0.0f;
            }
            pan += dx / sound->maxDistance;
            if (pan < -1.0f) {
                pan = -1.0f;
            } else if (pan > 1.0f) {
                pan = 1.0f;
            }
        }
        const float base = sound->volume * g_masterVolume * g_effectBusVolume * spatial;
        float gains[SODIUM_AUDIO_MAX_MIX_CHANNELS];
        if (channels == 2) {
            gains[0] = base * sqrtf(0.5f * (1.0f - pan));
            gains[1] = base * sqrtf(0.5f * (1.0f + pan));
        } else {
            for (int channel = 0; channel < channels; channel++) {
                gains[channel] = base;
            }
        }
        float filterAlpha = 0.0f;
        int filtered = 0;
        if (sound->cutoff > 0.0f && g_mixSpec.freq > 0) {
            const float nyquist = (float)g_mixSpec.freq * 0.5f;
            if (sound->cutoff < nyquist) {
                filterAlpha = 1.0f - expf(-SODIUM_AUDIO_TWO_PI * sound->cutoff /
                                          (float)g_mixSpec.freq);
                filtered = 1;
            }
        }
        const double frameCount = (double)sound->floatCount / (double)channels;
        if (frameCount <= 0.0) {
            voice->active = 0;
            continue;
        }
        for (int frame = 0; frame < frames; frame++) {
            if (voice->position >= frameCount) {
                if (!sound->looping) {
                    voice->active = 0;
                    break;
                }
                voice->position = fmod(voice->position, frameCount);
            }
            const uint32_t frameIndex = (uint32_t)voice->position;
            const double fraction = voice->position - (double)frameIndex;
            uint32_t nextIndex = frameIndex + 1;
            if (nextIndex >= (uint32_t)frameCount) {
                nextIndex = sound->looping ? 0 : frameIndex;
            }
            const uint32_t currentOffset = frameIndex * (uint32_t)channels;
            const uint32_t nextOffset = nextIndex * (uint32_t)channels;
            for (int channel = 0; channel < channels; channel++) {
                float sample = sound->samples[currentOffset + (uint32_t)channel];
                if (fraction > 0.0) {
                    const float next = sound->samples[nextOffset + (uint32_t)channel];
                    sample += (next - sample) * (float)fraction;
                }
                if (filtered) {
                    voice->filterState[channel] +=
                        filterAlpha * (sample - voice->filterState[channel]);
                    sample = voice->filterState[channel];
                }
                g_mixBuffer[(size_t)frame * (size_t)channels + (size_t)channel] +=
                    sample * gains[channel];
            }
            voice->position += (double)sound->pitch;
        }
    }
    sodium_audio_stream_mix(frames);
    sodium_audio_reverb_process(frames);
    SDL_UnlockMutex(g_lock);

    for (size_t index = 0; index < sampleCount; index++) {
        if (g_mixBuffer[index] > 1.0f) {
            g_mixBuffer[index] = 1.0f;
        } else if (g_mixBuffer[index] < -1.0f) {
            g_mixBuffer[index] = -1.0f;
        }
    }
}

static const void* sodium_audio_output_samples(int frames) {
    const int samples = frames * g_mixSpec.channels;
    switch (g_outputSpec.format) {
        case SDL_AUDIO_S16: {
            Sint16* output = (Sint16*)g_outputBuffer;
            for (int index = 0; index < samples; index++) {
                output[index] = (Sint16)((double)g_mixBuffer[index] * 32767.0);
            }
            return output;
        }
        case SDL_AUDIO_S32: {
            Sint32* output = g_outputBuffer;
            for (int index = 0; index < samples; index++) {
                output[index] = (Sint32)((double)g_mixBuffer[index] * 2147483647.0);
            }
            return output;
        }
        case SDL_AUDIO_U8: {
            Uint8* output = (Uint8*)g_outputBuffer;
            for (int index = 0; index < samples; index++) {
                output[index] =
                    (Uint8)(((double)g_mixBuffer[index] * 0.5 + 0.5) * 255.0 + 0.5);
            }
            return output;
        }
        case SDL_AUDIO_F32:
        default:
            return g_mixBuffer;
    }
}

static void SDLCALL sodium_audio_callback(void* userdata, SDL_AudioStream* stream,
                                          int additional, int total) {
    (void)userdata;
    (void)total;
    const int outputFrameBytes = g_outputBytesPerSample * g_outputSpec.channels;
    int remainingBytes = additional;
    while (remainingBytes > 0) {
        int frames = remainingBytes / outputFrameBytes;
        if (frames > SODIUM_AUDIO_MIX_FRAMES) {
            frames = SODIUM_AUDIO_MIX_FRAMES;
        }
        if (frames <= 0) {
            break;
        }
        sodium_audio_mix(frames);
        SDL_LockMutex(g_lock);
        SodiumAudioCallback callback = g_mixCallback;
        void* callbackUser = g_mixCallbackUser;
        SDL_UnlockMutex(g_lock);
        if (callback != NULL) {
            callback(g_mixBuffer, frames, g_mixSpec.channels, callbackUser);
        }
        const void* data = sodium_audio_output_samples(frames);
        const int bytes = frames * outputFrameBytes;
        SDL_PutAudioStreamData(stream, data, bytes);
        remainingBytes -= bytes;
    }
}

int SodiumSetAudioFormat(SodiumAudioFormat format, int sampleRate, int channels) {
    if (g_initialized) {
        sodium_audio_error("set the audio format before SodiumAudioInit");
        return 0;
    }
    if (format < SODIUM_AUDIO_F32 || format > SODIUM_AUDIO_U8 || sampleRate <= 0 ||
        sampleRate > SODIUM_AUDIO_MAX_RATE || channels <= 0 ||
        channels > SODIUM_AUDIO_MAX_MIX_CHANNELS) {
        sodium_audio_error("invalid audio format");
        return 0;
    }
    g_configuredFormat = format;
    g_configuredRate = sampleRate;
    g_configuredChannels = channels;
    return 1;
}

int SodiumAudioInit(void) {
    if (g_initialized) {
        return 1;
    }
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        sodium_audio_sdl_error("SDL_InitSubSystem");
        return 0;
    }

    SDL_zero(g_mixSpec);
    g_mixSpec.format = SDL_AUDIO_F32;
    g_mixSpec.channels = g_configuredChannels;
    g_mixSpec.freq = g_configuredRate;

    SDL_zero(g_outputSpec);
    g_outputSpec.format = sodium_audio_sdl_format(g_configuredFormat);
    g_outputSpec.channels = g_configuredChannels;
    g_outputSpec.freq = g_configuredRate;
    g_outputBytesPerSample = SDL_AUDIO_BITSIZE(g_outputSpec.format) / 8;

    g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &g_outputSpec,
                                         sodium_audio_callback, NULL);
    if (g_stream == NULL) {
        sodium_audio_sdl_error("SDL_OpenAudioDeviceStream");
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return 0;
    }

    g_lock = SDL_CreateMutex();
    if (g_lock == NULL) {
        sodium_audio_sdl_error("SDL_CreateMutex");
        SDL_DestroyAudioStream(g_stream);
        g_stream = NULL;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return 0;
    }

    memset(g_sounds, 0, sizeof g_sounds);
    memset(g_voices, 0, sizeof g_voices);
    memset(g_music, 0, sizeof g_music);
    memset(g_streamVoices, 0, sizeof g_streamVoices);
    memset(g_streamSounds, 0, sizeof g_streamSounds);
    g_voiceCursor = 0;
    g_masterVolume = 1.0f;
    g_effectBusVolume = 1.0f;
    g_musicBusVolume = 1.0f;
    g_mixCallback = NULL;
    g_mixCallbackUser = NULL;
    g_listenerX = 0.0f;
    g_listenerY = 0.0f;
    if (!sodium_audio_reverb_init()) {
        sodium_audio_error("cannot allocate reverb buffers");
    }

    if (!SDL_ResumeAudioStreamDevice(g_stream)) {
        sodium_audio_sdl_error("SDL_ResumeAudioStreamDevice");
        sodium_audio_reverb_free();
        SDL_DestroyMutex(g_lock);
        g_lock = NULL;
        SDL_DestroyAudioStream(g_stream);
        g_stream = NULL;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return 0;
    }

    g_initialized = 1;
    return 1;
}

void SodiumAudioShutdown(void) {
    if (!g_initialized) {
        return;
    }
    SDL_DestroyAudioStream(g_stream);
    g_stream = NULL;
    sodium_audio_reverb_free();
    for (int index = 0; index < SODIUM_AUDIO_MUSIC_TRACKS; index++) {
        SodiumStreamData* data = &g_music[index];
        if (data->used) {
            sodium_audio_stream_stop(data);
            SDL_free(data->path);
            SDL_free(data->memoryData);
            SDL_free(data->ring);
        }
    }
    for (int index = 0; index < SODIUM_AUDIO_STREAM_VOICES; index++) {
        SodiumStreamData* data = &g_streamVoices[index];
        sodium_audio_stream_stop(data);
        SDL_free(data->ring);
    }
    for (int index = 0; index < SODIUM_AUDIO_STREAM_SOUNDS; index++) {
        SDL_free(g_streamSounds[index].path);
    }
    memset(g_music, 0, sizeof g_music);
    memset(g_streamVoices, 0, sizeof g_streamVoices);
    memset(g_streamSounds, 0, sizeof g_streamSounds);
    g_mixCallback = NULL;
    g_mixCallbackUser = NULL;
    SDL_DestroyMutex(g_lock);
    g_lock = NULL;
    for (int index = 0; index < SODIUM_AUDIO_MAX_SOUNDS; index++) {
        if (g_sounds[index].used) {
            SDL_free(g_sounds[index].samples);
            g_sounds[index].samples = NULL;
            g_sounds[index].used = 0;
        }
    }
    memset(g_voices, 0, sizeof g_voices);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    g_initialized = 0;
}

const char* SodiumAudioGetLastError(void) {
    return g_error;
}

void SodiumSetAudioCallback(SodiumAudioCallback callback, void* userData) {
    if (!g_initialized || g_lock == NULL) {
        return;
    }
    SDL_LockMutex(g_lock);
    g_mixCallback = callback;
    g_mixCallbackUser = userData;
    SDL_UnlockMutex(g_lock);
}

static SodiumWave sodium_audio_wave_from_raw(Uint8* raw, Uint32 rawLength, SDL_AudioSpec spec) {
    SodiumWave wave;
    memset(&wave, 0, sizeof wave);
    SodiumAudioFormat format = SODIUM_AUDIO_F32;
    const int bytesPerSample = SDL_AUDIO_BITSIZE(spec.format) / 8;
    if (raw == NULL || spec.channels <= 0 || spec.freq <= 0 || bytesPerSample <= 0 ||
        !sodium_audio_format_from_sdl(spec.format, &format)) {
        SDL_free(raw);
        sodium_audio_error("unsupported wave format");
        return wave;
    }
    const uint64_t frameBytes = (uint64_t)spec.channels * (uint64_t)bytesPerSample;
    wave.data = raw;
    wave.frameCount = frameBytes > 0 ? (unsigned int)(rawLength / frameBytes) : 0;
    wave.sampleRate = (unsigned int)spec.freq;
    wave.channels = (unsigned int)spec.channels;
    wave.format = format;
    return wave;
}

SodiumWave SodiumLoadWave(const char* fileName) {
    SodiumWave empty;
    memset(&empty, 0, sizeof empty);
    if (fileName == NULL) {
        sodium_audio_error("invalid wave path");
        return empty;
    }
    if (sodium_audio_is_ogg(fileName)) {
        Uint8* raw = NULL;
        int rawLength = 0;
        SDL_AudioSpec spec;
        if (!sodium_audio_load_ogg(fileName, &raw, &rawLength, &spec)) {
            sodium_audio_error("cannot decode the ogg file");
            return empty;
        }
        return sodium_audio_wave_from_raw(raw, (Uint32)rawLength, spec);
    }
    SDL_AudioSpec spec;
    Uint8* raw = NULL;
    Uint32 rawLength = 0;
    if (!SDL_LoadWAV(fileName, &spec, &raw, &rawLength)) {
        sodium_audio_sdl_error("SDL_LoadWAV");
        return empty;
    }
    return sodium_audio_wave_from_raw(raw, rawLength, spec);
}

SodiumWave SodiumLoadWaveFromMemory(const unsigned char* data, int dataSize) {
    SodiumWave empty;
    memset(&empty, 0, sizeof empty);
    if (data == NULL || dataSize <= 0) {
        sodium_audio_error("invalid wave data");
        return empty;
    }
    if (dataSize >= 4 && memcmp(data, "OggS", 4) == 0) {
        SDL_IOStream* io = SDL_IOFromConstMem(data, (size_t)dataSize);
        if (io == NULL) {
            sodium_audio_sdl_error("SDL_IOFromConstMem");
            return empty;
        }
        Uint8* raw = NULL;
        int rawLength = 0;
        SDL_AudioSpec spec;
        if (!sodium_audio_load_ogg_io(io, &raw, &rawLength, &spec)) {
            sodium_audio_error("cannot decode the ogg data");
            return empty;
        }
        return sodium_audio_wave_from_raw(raw, (Uint32)rawLength, spec);
    }
    SDL_IOStream* io = SDL_IOFromConstMem(data, (size_t)dataSize);
    if (io == NULL) {
        sodium_audio_sdl_error("SDL_IOFromConstMem");
        return empty;
    }
    SDL_AudioSpec spec;
    Uint8* raw = NULL;
    Uint32 rawLength = 0;
    if (!SDL_LoadWAV_IO(io, true, &spec, &raw, &rawLength)) {
        sodium_audio_sdl_error("SDL_LoadWAV_IO");
        return empty;
    }
    return sodium_audio_wave_from_raw(raw, rawLength, spec);
}

int SodiumIsWaveReady(SodiumWave wave) {
    return wave.data != NULL && wave.frameCount > 0 && wave.channels > 0 &&
           wave.sampleRate > 0 && wave.format >= SODIUM_AUDIO_F32 &&
           wave.format <= SODIUM_AUDIO_U8;
}

void SodiumUnloadWave(SodiumWave* wave) {
    if (wave == NULL) {
        return;
    }
    SDL_free(wave->data);
    memset(wave, 0, sizeof *wave);
}

SodiumSound SodiumLoadSoundFromWave(SodiumWave wave) {
    SodiumSound empty;
    empty.id = 0;
    if (!g_initialized || !SodiumIsWaveReady(wave)) {
        sodium_audio_error("audio is not initialized or the wave is invalid");
        return empty;
    }
    const int bytesPerSample = SDL_AUDIO_BITSIZE(sodium_audio_sdl_format(wave.format)) / 8;
    const int channels = (int)wave.channels;
    if (bytesPerSample <= 0 || channels <= 0 ||
        (uint64_t)wave.frameCount * (uint64_t)channels * (uint64_t)bytesPerSample > INT_MAX) {
        sodium_audio_error("wave is too large");
        return empty;
    }
    const int dataSize = (int)((uint64_t)wave.frameCount * (uint64_t)channels *
                               (uint64_t)bytesPerSample);
    SDL_AudioSpec source;
    SDL_zero(source);
    source.format = sodium_audio_sdl_format(wave.format);
    source.channels = channels;
    source.freq = (int)wave.sampleRate;
    Uint8* converted = NULL;
    int convertedLength = 0;
    if (source.format == g_mixSpec.format && source.channels == g_mixSpec.channels &&
        source.freq == g_mixSpec.freq) {
        converted = SDL_malloc((size_t)dataSize);
        if (converted != NULL) {
            memcpy(converted, wave.data, (size_t)dataSize);
            convertedLength = dataSize;
        }
    } else if (!SDL_ConvertAudioSamples(&source, (const Uint8*)wave.data, dataSize,
                                        &g_mixSpec, &converted, &convertedLength)) {
        sodium_audio_sdl_error("SDL_ConvertAudioSamples");
        return empty;
    }
    if (converted == NULL) {
        sodium_audio_error("out of memory");
        return empty;
    }
    return sodium_audio_store_sound(converted, convertedLength);
}

static SodiumSound sodium_audio_store_sound(Uint8* converted, int convertedLength) {
    SodiumSound empty;
    empty.id = 0;
    int slot = -1;
    for (int index = 0; index < SODIUM_AUDIO_MAX_SOUNDS; index++) {
        if (!g_sounds[index].used) {
            slot = index;
            break;
        }
    }
    if (slot < 0) {
        SDL_free(converted);
        sodium_audio_error("sound limit reached");
        return empty;
    }
    SodiumSoundData* sound = &g_sounds[slot];
    memset(sound, 0, sizeof *sound);
    sound->samples = (float*)converted;
    sound->floatCount = (uint32_t)(convertedLength / (int)sizeof(float));
    sound->volume = 1.0f;
    sound->pitch = 1.0f;
    sound->used = 1;
    SodiumSound handle;
    handle.id = (unsigned int)slot + 1;
    return handle;
}

SodiumSound SodiumLoadSound(const char* fileName) {
    SodiumSound empty;
    empty.id = 0;
    if (!g_initialized || fileName == NULL) {
        sodium_audio_error("audio is not initialized or the path is invalid");
        return empty;
    }

    SDL_AudioSpec spec;
    Uint8* raw = NULL;
    int rawLength = 0;
    if (sodium_audio_is_ogg(fileName)) {
        if (!sodium_audio_load_ogg(fileName, &raw, &rawLength, &spec)) {
            sodium_audio_error("cannot decode the ogg file");
            return empty;
        }
    } else {
        Uint32 wavLength = 0;
        if (!SDL_LoadWAV(fileName, &spec, &raw, &wavLength)) {
            sodium_audio_sdl_error("SDL_LoadWAV");
            return empty;
        }
        if (wavLength > (Uint32)INT_MAX) {
            SDL_free(raw);
            sodium_audio_error("sound file is too large");
            return empty;
        }
        rawLength = (int)wavLength;
    }

    Uint8* converted = NULL;
    int convertedLength = 0;
    if (spec.format == g_mixSpec.format && spec.channels == g_mixSpec.channels &&
        spec.freq == g_mixSpec.freq) {
        converted = raw;
        convertedLength = rawLength;
    } else {
        if (!SDL_ConvertAudioSamples(&spec, raw, rawLength, &g_mixSpec, &converted,
                                     &convertedLength)) {
            sodium_audio_sdl_error("SDL_ConvertAudioSamples");
            SDL_free(raw);
            return empty;
        }
        SDL_free(raw);
    }

    return sodium_audio_store_sound(converted, convertedLength);
}

void SodiumUnloadSound(SodiumSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return;
    }
    SDL_LockMutex(g_lock);
    SodiumSoundData* data = &g_sounds[sound.id - 1];
    if (data->used) {
        for (int index = 0; index < SODIUM_AUDIO_VOICES; index++) {
            if (g_voices[index].active && g_voices[index].soundId == (int)(sound.id - 1)) {
                g_voices[index].active = 0;
            }
        }
        SDL_free(data->samples);
        data->samples = NULL;
        data->used = 0;
    }
    SDL_UnlockMutex(g_lock);
}

int SodiumReloadSound(SodiumSound sound, const char* fileName) {
    if (!g_initialized || fileName == NULL || sound.id == 0 ||
        sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return 0;
    }
    const SodiumSound replacement = SodiumLoadSound(fileName);
    if (replacement.id == 0) {
        return 0;
    }
    const int slot = (int)sound.id - 1;
    const int replacementSlot = (int)replacement.id - 1;
    SDL_LockMutex(g_lock);
    SodiumSoundData* data = &g_sounds[slot];
    if (!data->used) {
        SDL_UnlockMutex(g_lock);
        SodiumUnloadSound(replacement);
        return 0;
    }
    for (int index = 0; index < SODIUM_AUDIO_VOICES; index++) {
        if (g_voices[index].active && g_voices[index].soundId == slot) {
            g_voices[index].active = 0;
        }
    }
    const SodiumSoundData settings = *data;
    const SodiumSoundData previous = g_sounds[replacementSlot];
    *data = previous;
    g_sounds[replacementSlot] = settings;
    data->volume = settings.volume;
    data->pan = settings.pan;
    data->cutoff = settings.cutoff;
    data->pitch = settings.pitch;
    data->x = settings.x;
    data->y = settings.y;
    data->maxDistance = settings.maxDistance;
    data->spatial = settings.spatial;
    data->looping = settings.looping;
    SDL_UnlockMutex(g_lock);
    SodiumUnloadSound(replacement);
    return 1;
}

void SodiumPlaySound(SodiumSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return;
    }
    SDL_LockMutex(g_lock);
    if (!g_sounds[sound.id - 1].used) {
        SDL_UnlockMutex(g_lock);
        return;
    }
    int slot = -1;
    for (int index = 0; index < SODIUM_AUDIO_VOICES; index++) {
        if (!g_voices[index].active) {
            slot = index;
            break;
        }
    }
    if (slot < 0) {
        slot = 0;
    }
    g_voices[slot].soundId = (int)(sound.id - 1);
    g_voices[slot].position = 0.0;
    memset(g_voices[slot].filterState, 0, sizeof g_voices[slot].filterState);
    g_voices[slot].active = 1;
    SDL_UnlockMutex(g_lock);
}

void SodiumStopSound(SodiumSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return;
    }
    SDL_LockMutex(g_lock);
    for (int index = 0; index < SODIUM_AUDIO_VOICES; index++) {
        if (g_voices[index].active && g_voices[index].soundId == (int)(sound.id - 1)) {
            g_voices[index].active = 0;
        }
    }
    SDL_UnlockMutex(g_lock);
}

void SodiumSetSoundVolume(SodiumSound sound, float volume) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return;
    }
    if (!(volume >= 0.0f) || !isfinite(volume)) {
        volume = 0.0f;
    }
    SDL_LockMutex(g_lock);
    g_sounds[sound.id - 1].volume = volume;
    SDL_UnlockMutex(g_lock);
}

void SodiumSetSoundLooping(SodiumSound sound, int looping) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return;
    }
    SDL_LockMutex(g_lock);
    g_sounds[sound.id - 1].looping = looping != 0;
    SDL_UnlockMutex(g_lock);
}

int SodiumIsSoundLooping(SodiumSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return 0;
    }
    SDL_LockMutex(g_lock);
    const int looping = g_sounds[sound.id - 1].looping;
    SDL_UnlockMutex(g_lock);
    return looping;
}

void SodiumSetSoundPitch(SodiumSound sound, float pitch) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS ||
        !isfinite(pitch)) {
        return;
    }
    if (pitch < SODIUM_AUDIO_MIN_PITCH) {
        pitch = SODIUM_AUDIO_MIN_PITCH;
    } else if (pitch > SODIUM_AUDIO_MAX_PITCH) {
        pitch = SODIUM_AUDIO_MAX_PITCH;
    }
    SDL_LockMutex(g_lock);
    g_sounds[sound.id - 1].pitch = pitch;
    SDL_UnlockMutex(g_lock);
}

float SodiumGetSoundPitch(SodiumSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return 0.0f;
    }
    SDL_LockMutex(g_lock);
    const float pitch = g_sounds[sound.id - 1].pitch;
    SDL_UnlockMutex(g_lock);
    return pitch;
}

static double sodium_audio_sound_length(const SodiumSoundData* sound) {
    const int channels = g_mixSpec.channels;
    const int rate = g_mixSpec.freq;
    if (channels <= 0 || rate <= 0) {
        return 0.0;
    }
    return (double)sound->floatCount / ((double)channels * (double)rate);
}

static double sodium_audio_sound_frame_count(const SodiumSoundData* sound) {
    const int channels = g_mixSpec.channels;
    if (channels <= 0) {
        return 0.0;
    }
    return (double)sound->floatCount / (double)channels;
}

void SodiumSeekSound(SodiumSound sound, double seconds) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return;
    }
    if (!(seconds >= 0.0) || !isfinite(seconds)) {
        seconds = 0.0;
    }
    SDL_LockMutex(g_lock);
    SodiumSoundData* data = &g_sounds[sound.id - 1];
    if (data->used) {
        const double frames = sodium_audio_sound_frame_count(data);
        double position = seconds * (double)g_mixSpec.freq;
        if (position > frames) {
            position = frames;
        }
        for (int index = 0; index < SODIUM_AUDIO_VOICES; index++) {
            if (g_voices[index].active && g_voices[index].soundId == (int)(sound.id - 1)) {
                g_voices[index].position = position;
            }
        }
    }
    SDL_UnlockMutex(g_lock);
}

double SodiumGetSoundTime(SodiumSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return 0.0;
    }
    const double rate = (double)g_mixSpec.freq;
    double time = 0.0;
    SDL_LockMutex(g_lock);
    for (int index = 0; index < SODIUM_AUDIO_VOICES; index++) {
        if (g_voices[index].active && g_voices[index].soundId == (int)(sound.id - 1)) {
            if (rate > 0.0) {
                time = g_voices[index].position / rate;
            }
            break;
        }
    }
    SDL_UnlockMutex(g_lock);
    return time;
}

double SodiumGetSoundTimeLength(SodiumSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return 0.0;
    }
    SDL_LockMutex(g_lock);
    const SodiumSoundData* data = &g_sounds[sound.id - 1];
    const double length = data->used ? sodium_audio_sound_length(data) : 0.0;
    SDL_UnlockMutex(g_lock);
    return length;
}

int SodiumGetSoundVoiceCount(SodiumSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return 0;
    }
    int count = 0;
    SDL_LockMutex(g_lock);
    for (int index = 0; index < SODIUM_AUDIO_VOICES; index++) {
        if (g_voices[index].active && g_voices[index].soundId == (int)(sound.id - 1)) {
            count++;
        }
    }
    SDL_UnlockMutex(g_lock);
    return count;
}

double SodiumGetSoundVoiceTime(SodiumSound sound, int index) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS || index < 0) {
        return 0.0;
    }
    const double rate = (double)g_mixSpec.freq;
    double time = 0.0;
    SDL_LockMutex(g_lock);
    for (int voiceIndex = 0; voiceIndex < SODIUM_AUDIO_VOICES; voiceIndex++) {
        if (!g_voices[voiceIndex].active ||
            g_voices[voiceIndex].soundId != (int)(sound.id - 1)) {
            continue;
        }
        if (index == 0) {
            if (rate > 0.0) {
                time = g_voices[voiceIndex].position / rate;
            }
            break;
        }
        index--;
    }
    SDL_UnlockMutex(g_lock);
    return time;
}

int SodiumIsSoundPlaying(SodiumSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return 0;
    }
    int playing = 0;
    SDL_LockMutex(g_lock);
    for (int index = 0; index < SODIUM_AUDIO_VOICES; index++) {
        if (g_voices[index].active && g_voices[index].soundId == (int)(sound.id - 1)) {
            playing = 1;
            break;
        }
    }
    SDL_UnlockMutex(g_lock);
    return playing;
}

static size_t sodium_audio_vorbis_read(void* ptr, size_t size, size_t count,
                                       void* datasource) {
    if (size == 0 || count == 0 || count > SIZE_MAX / size) {
        return 0;
    }
    return SDL_ReadIO((SDL_IOStream*)datasource, ptr, size * count) / size;
}

static int sodium_audio_vorbis_seek(void* datasource, ogg_int64_t offset, int whence) {
    SDL_IOWhence origin = SDL_IO_SEEK_SET;
    if (whence == SEEK_CUR) {
        origin = SDL_IO_SEEK_CUR;
    } else if (whence == SEEK_END) {
        origin = SDL_IO_SEEK_END;
    }
    return SDL_SeekIO((SDL_IOStream*)datasource, (Sint64)offset, origin) >= 0 ? 0 : -1;
}

static int sodium_audio_vorbis_close(void* datasource) {
    (void)datasource;
    return 0;
}

static long sodium_audio_vorbis_tell(void* datasource) {
    const Sint64 position = SDL_TellIO((SDL_IOStream*)datasource);
    return position < 0 ? -1 : (long)position;
}

static const ov_callbacks sodium_audio_vorbis_callbacks = {
    sodium_audio_vorbis_read,
    sodium_audio_vorbis_seek,
    sodium_audio_vorbis_close,
    sodium_audio_vorbis_tell};

static int sodium_audio_is_ogg(const char* fileName) {
    const size_t length = strlen(fileName);
    if (length < 4) {
        return 0;
    }
    const char* extension = fileName + length - 4;
    return SDL_strcasecmp(extension, ".ogg") == 0 || SDL_strcasecmp(extension, ".oga") == 0;
}

static int sodium_audio_load_ogg_io(SDL_IOStream* io, Uint8** data, int* length,
                                    SDL_AudioSpec* spec) {
    OggVorbis_File vorbis;
    if (io == NULL) {
        return 0;
    }
    if (ov_open_callbacks(io, &vorbis, NULL, 0, sodium_audio_vorbis_callbacks) != 0) {
        SDL_CloseIO(io);
        return 0;
    }
    vorbis_info* info = ov_info(&vorbis, -1);
    if (info == NULL || info->channels <= 0 || info->channels > SODIUM_AUDIO_MAX_CHANNELS ||
        info->rate <= 0 || info->rate > INT_MAX) {
        ov_clear(&vorbis);
        SDL_CloseIO(io);
        return 0;
    }
    const int channels = info->channels;
    const int rate = (int)info->rate;

    size_t capacity = 65536;
    size_t count = 0;
    Sint16* samples = SDL_malloc(capacity * sizeof(Sint16));
    if (samples == NULL) {
        ov_clear(&vorbis);
        SDL_CloseIO(io);
        return 0;
    }

    for (;;) {
        Sint16 chunk[4096];
        int bitstream = 0;
        const long got =
            ov_read(&vorbis, (char*)chunk, (int)sizeof chunk, 0, 2, 1, &bitstream);
        if (got == 0) {
            break;
        }
        if (got < 0) {
            SDL_free(samples);
            ov_clear(&vorbis);
            SDL_CloseIO(io);
            return 0;
        }
        const size_t added = (size_t)got / sizeof(Sint16);
        if (added > SIZE_MAX - count) {
            SDL_free(samples);
            ov_clear(&vorbis);
            SDL_CloseIO(io);
            return 0;
        }
        const size_t needed = count + added;
        if (needed > capacity) {
            size_t grown = capacity * 2;
            while (grown < needed) {
                if (grown > SIZE_MAX / 2) {
                    SDL_free(samples);
                    ov_clear(&vorbis);
                    SDL_CloseIO(io);
                    return 0;
                }
                grown *= 2;
            }
            if (grown > SIZE_MAX / sizeof(Sint16)) {
                SDL_free(samples);
                ov_clear(&vorbis);
                SDL_CloseIO(io);
                return 0;
            }
            Sint16* resized = SDL_realloc(samples, grown * sizeof(Sint16));
            if (resized == NULL) {
                SDL_free(samples);
                ov_clear(&vorbis);
                SDL_CloseIO(io);
                return 0;
            }
            samples = resized;
            capacity = grown;
        }
        memcpy(samples + count, chunk, (size_t)got);
        count += added;
    }
    ov_clear(&vorbis);
    SDL_CloseIO(io);

    if (count == 0 || count > (size_t)INT_MAX / sizeof(Sint16)) {
        SDL_free(samples);
        return 0;
    }

    SDL_zero(*spec);
    spec->format = SDL_AUDIO_S16;
    spec->channels = channels;
    spec->freq = rate;
    *data = (Uint8*)samples;
    *length = (int)(count * sizeof(Sint16));
    return 1;
}

static int sodium_audio_load_ogg(const char* fileName, Uint8** data, int* length,
                                 SDL_AudioSpec* spec) {
    SDL_IOStream* io = SDL_IOFromFile(fileName, "rb");
    return sodium_audio_load_ogg_io(io, data, length, spec);
}

static Uint16 sodium_audio_u16(const Uint8* bytes) {
    return (Uint16)(bytes[0] | (bytes[1] << 8));
}

static Uint32 sodium_audio_u32(const Uint8* bytes) {
    return (Uint32)bytes[0] | ((Uint32)bytes[1] << 8) | ((Uint32)bytes[2] << 16) |
           ((Uint32)bytes[3] << 24);
}

static int sodium_audio_wav_format(Uint16 tag, Uint16 bits, SDL_AudioFormat* format,
                                   int* sourceBits) {
    *sourceBits = bits;
    if (tag == 1) {
        switch (bits) {
            case 8:
                *format = SDL_AUDIO_U8;
                return 1;
            case 16:
                *format = SDL_AUDIO_S16;
                return 1;
            case 24:
                /* expanded to S32 while reading */
                *format = SDL_AUDIO_S32;
                return 1;
            case 32:
                *format = SDL_AUDIO_S32;
                return 1;
            default:
                return 0;
        }
    }
    if (tag == 3) {
        switch (bits) {
            case 32:
                *format = SDL_AUDIO_F32;
                return 1;
            default:
                return 0;
        }
    }
    return 0;
}

static int sodium_audio_open_wav_io(SDL_IOStream* io, SodiumMusicDecoder* decoder,
                                    SDL_AudioSpec* spec) {
    decoder->io = io;
    if (decoder->io == NULL) {
        return 0;
    }
    Uint8 header[12];
    if (SDL_ReadIO(decoder->io, header, sizeof header) != sizeof header ||
        memcmp(header, "RIFF", 4) != 0 || memcmp(header + 8, "WAVE", 4) != 0) {
        return 0;
    }

    int haveFormat = 0;
    int sourceBits = 0;
    for (;;) {
        Uint8 chunk[8];
        if (SDL_ReadIO(decoder->io, chunk, sizeof chunk) != sizeof chunk) {
            return 0;
        }
        const Uint32 size = sodium_audio_u32(chunk + 4);
        if (memcmp(chunk, "fmt ", 4) == 0) {
            Uint8 format[40];
            if (size < 16 || size > sizeof format) {
                return 0;
            }
            if (SDL_ReadIO(decoder->io, format, size) != size) {
                return 0;
            }
            Uint16 tag = sodium_audio_u16(format);
            const Uint16 channels = sodium_audio_u16(format + 2);
            const Uint32 rate = sodium_audio_u32(format + 4);
            const Uint16 bits = sodium_audio_u16(format + 14);
            if (tag == 0xFFFE) {
                if (size < 40) {
                    return 0;
                }
                tag = sodium_audio_u16(format + 24);
            }
            SDL_AudioFormat audioFormat;
            if (channels == 0 || channels > SODIUM_AUDIO_MAX_CHANNELS || rate == 0 ||
                rate > (Uint32)INT_MAX ||
                !sodium_audio_wav_format(tag, bits, &audioFormat, &sourceBits)) {
                return 0;
            }
            SDL_zero(*spec);
            spec->format = audioFormat;
            spec->channels = channels;
            spec->freq = (int)rate;
            haveFormat = 1;
            if ((size & 1) && SDL_SeekIO(decoder->io, 1, SDL_IO_SEEK_CUR) < 0) {
                return 0;
            }
        } else if (memcmp(chunk, "data", 4) == 0) {
            if (!haveFormat) {
                return 0;
            }
            const Sint64 dataStart = SDL_TellIO(decoder->io);
            if (dataStart < 0) {
                return 0;
            }
            Uint64 length = size;
            const Sint64 fileSize = SDL_GetIOSize(decoder->io);
            if (fileSize > dataStart && length > (Uint64)(fileSize - dataStart)) {
                /* writers use 0xFFFFFFFF or a stale size for streamed files */
                length = (Uint64)(fileSize - dataStart);
            }
            decoder->dataStart = dataStart;
            decoder->dataLength = length;
            decoder->dataRemaining = length;
            decoder->channels = (int)spec->channels;
            decoder->sourceBits = sourceBits;
            const int sampleBytes = sourceBits / 8;
            decoder->frameBytes = (Uint32)spec->channels * (Uint32)sampleBytes;
            decoder->bytesPerSecond = (Uint64)spec->freq * decoder->frameBytes;
            decoder->duration = decoder->bytesPerSecond > 0
                                    ? (double)length / (double)decoder->bytesPerSecond
                                    : 0.0;
            return 1;
        } else {
            const Sint64 advance = (Sint64)((Uint64)size + (size & 1u));
            if (SDL_SeekIO(decoder->io, advance, SDL_IO_SEEK_CUR) < 0) {
                return 0;
            }
        }
    }
}

static int sodium_audio_decoder_open_io(SDL_IOStream* io, int ogg, SodiumMusicDecoder* decoder) {
    SDL_zero(*decoder);
    if (io == NULL) {
        return 0;
    }
    SDL_AudioSpec source;
    SDL_zero(source);
    if (ogg) {
        decoder->io = io;
        if (ov_open_callbacks(io, &decoder->vorbis, NULL, 0,
                              sodium_audio_vorbis_callbacks) != 0) {
            return 0;
        }
        decoder->ogg = 1;
        vorbis_info* info = ov_info(&decoder->vorbis, -1);
        if (info == NULL || info->channels <= 0 ||
            info->channels > SODIUM_AUDIO_MAX_CHANNELS || info->rate <= 0 ||
            info->rate > INT_MAX) {
            return 0;
        }
        decoder->duration = ov_time_total(&decoder->vorbis, -1);
        if (decoder->duration < 0.0) {
            decoder->duration = 0.0;
        }
        source.format = SDL_AUDIO_S16;
        source.channels = info->channels;
        source.freq = (int)info->rate;
    } else if (!sodium_audio_open_wav_io(io, decoder, &source)) {
        return 0;
    }
    decoder->converter = SDL_CreateAudioStream(&source, &g_mixSpec);
    return decoder->converter != NULL;
}

static int sodium_audio_decoder_open(const char* fileName, SodiumMusicDecoder* decoder) {
    SDL_IOStream* io = SDL_IOFromFile(fileName, "rb");
    return sodium_audio_decoder_open_io(io, sodium_audio_is_ogg(fileName), decoder);
}

static int sodium_audio_decoder_open_memory(const unsigned char* data, int dataSize,
                                            SodiumMusicDecoder* decoder) {
    SDL_zero(*decoder);
    if (data == NULL || dataSize <= 0) {
        return 0;
    }
    SDL_IOStream* io = SDL_IOFromConstMem(data, (size_t)dataSize);
    const int ogg = dataSize >= 4 && memcmp(data, "OggS", 4) == 0;
    return sodium_audio_decoder_open_io(io, ogg, decoder);
}

static void sodium_audio_decoder_close(SodiumMusicDecoder* decoder) {
    if (decoder->converter != NULL) {
        SDL_DestroyAudioStream(decoder->converter);
    }
    if (decoder->ogg) {
        ov_clear(&decoder->vorbis);
    }
    if (decoder->io != NULL) {
        SDL_CloseIO(decoder->io);
    }
    SDL_zero(*decoder);
}

static int sodium_audio_decoder_read(SodiumMusicDecoder* decoder, Uint8* buffer,
                                     int capacity) {
    if (decoder->ogg) {
        int bitstream = 0;
        const long got =
            ov_read(&decoder->vorbis, (char*)buffer, capacity, 0, 2, 1, &bitstream);
        if (got < 0) {
            return -1;
        }
        return (int)got;
    }

    if (decoder->dataRemaining == 0 || decoder->frameBytes == 0) {
        return 0;
    }
    if (decoder->sourceBits == 24) {
        const int channels = decoder->channels;
        const int frameSize = (int)decoder->frameBytes;
        int frames = capacity / (channels * (int)sizeof(Sint32));
        if (frames <= 0) {
            return 0;
        }
        const Uint64 available = decoder->dataRemaining / (Uint64)frameSize;
        if ((Uint64)frames > available) {
            frames = (int)available;
        }
        Uint8 source[SODIUM_AUDIO_MUSIC_CHUNK];
        if ((size_t)frames * (size_t)frameSize > sizeof source) {
            frames = (int)(sizeof source / (size_t)frameSize);
        }
        if (frames <= 0) {
            decoder->dataRemaining = 0;
            return 0;
        }
        const size_t got = SDL_ReadIO(decoder->io, source,
                                      (size_t)frames * (size_t)frameSize);
        const int readFrames = (int)(got / (size_t)frameSize);
        if (readFrames == 0) {
            decoder->dataRemaining = 0;
            return 0;
        }
        const int samples = readFrames * channels;
        for (int index = 0; index < samples; index++) {
            const Uint8* bytes = source + (size_t)index * 3u;
            const Sint32 sample = (Sint32)((Uint32)bytes[0] << 8 | (Uint32)bytes[1] << 16 |
                                           (Uint32)bytes[2] << 24);
            memcpy(buffer + (size_t)index * sizeof(Sint32), &sample, sizeof sample);
        }
        decoder->dataRemaining -= (Uint64)readFrames * (Uint64)frameSize;
        return samples * (int)sizeof(Sint32);
    }
    size_t want = (size_t)capacity;
    if ((Uint64)want > decoder->dataRemaining) {
        want = (size_t)decoder->dataRemaining;
    }
    const size_t got = SDL_ReadIO(decoder->io, buffer, want);
    if (got == 0) {
        decoder->dataRemaining = 0;
        return 0;
    }
    decoder->dataRemaining -= got;
    return (int)got;
}

static int sodium_audio_decoder_seek(SodiumMusicDecoder* decoder, double seconds) {
    if (!(seconds >= 0.0) || !isfinite(seconds)) {
        seconds = 0.0;
    }
    if (decoder->ogg) {
        return ov_time_seek(&decoder->vorbis, seconds) == 0;
    }
    if (decoder->bytesPerSecond == 0 || decoder->frameBytes == 0) {
        return 0;
    }
    Uint64 offset = 0;
    if (seconds > 0.0) {
        const double bytes = seconds * (double)decoder->bytesPerSecond;
        if (bytes >= (double)decoder->dataLength) {
            offset = decoder->dataLength;
        } else {
            offset = (Uint64)bytes;
        }
    }
    offset -= offset % decoder->frameBytes;
    if (SDL_SeekIO(decoder->io, decoder->dataStart + (Sint64)offset, SDL_IO_SEEK_SET) < 0) {
        return 0;
    }
    decoder->dataRemaining = decoder->dataLength - offset;
    return 1;
}

static int sodium_audio_stream_push(SodiumStreamData* stream, const float* frames,
                                    int count) {
    int pushed = 0;
    while (pushed < count) {
        int quit;
        int space;
        int chunk;
        SDL_LockMutex(g_lock);
        quit = stream->quit;
        space = (int)stream->capacity - (int)stream->available;
        chunk = count - pushed;
        if (chunk > space) {
            chunk = space;
        }
        const int channels = g_mixSpec.channels;
        for (int frame = 0; frame < chunk; frame++) {
            for (int channel = 0; channel < channels; channel++) {
                stream->ring[(size_t)stream->writeFrame * (size_t)channels +
                             (size_t)channel] =
                    frames[(size_t)(pushed + frame) * (size_t)channels + (size_t)channel];
            }
            stream->writeFrame = (stream->writeFrame + 1) % stream->capacity;
        }
        stream->available += (uint32_t)chunk;
        stream->totalFrames += (uint64_t)chunk;
        SDL_UnlockMutex(g_lock);
        if (quit) {
            return 0;
        }
        pushed += chunk;
        if (chunk == 0) {
            SDL_Delay(2);
        }
    }
    return 1;
}

static int sodium_audio_stream_drain(SodiumStreamData* stream,
                                     SodiumMusicDecoder* decoder) {
    float converted[SODIUM_AUDIO_MUSIC_CHUNK / sizeof(float)];
    for (;;) {
        int available = SDL_GetAudioStreamAvailable(decoder->converter);
        if (available < 0) {
            return 0;
        }
        const int frameBytes = sodium_audio_mix_frame_bytes();
        available -= available % frameBytes;
        if (available <= 0) {
            return 1;
        }
        if (available > SODIUM_AUDIO_MUSIC_CHUNK) {
            available = SODIUM_AUDIO_MUSIC_CHUNK;
        }
        if (!SDL_GetAudioStreamData(decoder->converter, converted, available)) {
            return 0;
        }
        if (!sodium_audio_stream_push(stream, converted, available / frameBytes)) {
            return 0;
        }
    }
}

static int sodium_audio_stream_decode(SodiumStreamData* stream,
                                      SodiumMusicDecoder* decoder) {
    Uint8 raw[SODIUM_AUDIO_MUSIC_CHUNK];
    for (;;) {
        int quit;
        SDL_LockMutex(g_lock);
        quit = stream->quit;
        SDL_UnlockMutex(g_lock);
        if (quit) {
            return 1;
        }
        const int got = sodium_audio_decoder_read(decoder, raw, (int)sizeof raw);
        if (got < 0) {
            return 0;
        }
        if (got == 0) {
            break;
        }
        if (!SDL_PutAudioStreamData(decoder->converter, raw, got)) {
            return 0;
        }
        if (!sodium_audio_stream_drain(stream, decoder)) {
            return 0;
        }
    }
    if (!SDL_FlushAudioStream(decoder->converter)) {
        return 0;
    }
    return sodium_audio_stream_drain(stream, decoder);
}

static void sodium_audio_stream_fail(SodiumStreamData* stream, const char* message) {
    SDL_LockMutex(g_lock);
    if (!stream->quit) {
        stream->finished = 1;
        stream->playing = 0;
        snprintf(g_error, sizeof g_error, "%s", message);
    }
    SDL_UnlockMutex(g_lock);
}

static int SDLCALL sodium_audio_stream_thread(void* userdata) {
    SodiumStreamData* stream = userdata;
    int first = 1;
    for (;;) {
        int quit;
        SDL_LockMutex(g_lock);
        quit = stream->quit;
        SDL_UnlockMutex(g_lock);
        if (quit) {
            return 0;
        }

        double startSeconds;
        SDL_LockMutex(g_lock);
        startSeconds = stream->startSeconds;
        SDL_UnlockMutex(g_lock);

        SodiumMusicDecoder decoder;
        const int opened = stream->memoryData != NULL
                               ? sodium_audio_decoder_open_memory(stream->memoryData,
                                                                  stream->memorySize, &decoder)
                               : sodium_audio_decoder_open(stream->path, &decoder);
        if (!opened) {
            sodium_audio_decoder_close(&decoder);
            sodium_audio_stream_fail(stream, "cannot decode the stream source");
            return 0;
        }
        if (first && startSeconds > 0.0) {
            if (!sodium_audio_decoder_seek(&decoder, startSeconds)) {
                sodium_audio_decoder_close(&decoder);
                sodium_audio_stream_fail(stream, "cannot seek the stream file");
                return 0;
            }
        }
        first = 0;

        const uint64_t framesBefore = stream->totalFrames;
        const int decoded = sodium_audio_stream_decode(stream, &decoder);
        sodium_audio_decoder_close(&decoder);

        SDL_LockMutex(g_lock);
        quit = stream->quit;
        const int looping = stream->looping;
        SDL_UnlockMutex(g_lock);
        if (quit) {
            return 0;
        }
        if (!decoded) {
            sodium_audio_stream_fail(stream, "stream decoding failed");
            return 0;
        }
        if (looping && stream->totalFrames == framesBefore) {
            sodium_audio_stream_fail(stream, "stream has no audio data");
            return 0;
        }
        if (!looping) {
            break;
        }
    }

    SDL_LockMutex(g_lock);
    stream->finished = 1;
    SDL_UnlockMutex(g_lock);
    return 0;
}

static float sodium_audio_stream_apply_fade(SodiumStreamData* stream, int frames) {
    if (!stream->fading) {
        return stream->fade;
    }
    const double rate =
        g_mixSpec.freq > 0 ? (double)g_mixSpec.freq : (double)SODIUM_AUDIO_RATE;
    stream->fadeElapsed += (double)frames / rate;
    double progress =
        stream->fadeDuration > 0.0 ? stream->fadeElapsed / stream->fadeDuration : 1.0;
    if (progress >= 1.0) {
        stream->fade = stream->fadeTo;
        stream->fading = 0;
        if (stream->fadeStop && stream->fadeTo <= 0.0f) {
            stream->playing = 0;
            stream->quit = 1;
        }
    } else {
        stream->fade =
            stream->fadeFrom + (stream->fadeTo - stream->fadeFrom) * (float)progress;
    }
    return stream->fade;
}

static float sodium_audio_spatial_gain(const float x, const float y, const float maxDistance,
                                       float* pan) {
    if (!(maxDistance > 0.0f)) {
        return 1.0f;
    }
    const float dx = x - g_listenerX;
    const float dy = y - g_listenerY;
    const float distance = sqrtf(dx * dx + dy * dy);
    float gain = 1.0f - distance / maxDistance;
    if (gain < 0.0f) {
        gain = 0.0f;
    }
    *pan += dx / maxDistance;
    if (*pan < -1.0f) {
        *pan = -1.0f;
    } else if (*pan > 1.0f) {
        *pan = 1.0f;
    }
    return gain;
}

static void sodium_audio_mix_stream(SodiumStreamData* stream, float gain, float pan, float cutoff,
                                    int frames) {
    uint32_t take = (uint32_t)frames;
    if (take > stream->available) {
        take = stream->available;
    }
    const int channels = g_mixSpec.channels;
    float gains[SODIUM_AUDIO_MAX_MIX_CHANNELS];
    if (channels == 2) {
        gains[0] = gain * sqrtf(0.5f * (1.0f - pan));
        gains[1] = gain * sqrtf(0.5f * (1.0f + pan));
    } else {
        for (int channel = 0; channel < channels; channel++) {
            gains[channel] = gain;
        }
    }
    float filterAlpha = 0.0f;
    int filtered = 0;
    if (cutoff > 0.0f && g_mixSpec.freq > 0) {
        const float nyquist = (float)g_mixSpec.freq * 0.5f;
        if (cutoff < nyquist) {
            filterAlpha = 1.0f - expf(-SODIUM_AUDIO_TWO_PI * cutoff / (float)g_mixSpec.freq);
            filtered = 1;
        }
    }
    for (uint32_t frame = 0; frame < take; frame++) {
        for (int channel = 0; channel < channels; channel++) {
            float sample = stream->ring[(size_t)stream->readFrame * (size_t)channels +
                                        (size_t)channel];
            if (filtered) {
                stream->filterState[channel] +=
                    filterAlpha * (sample - stream->filterState[channel]);
                sample = stream->filterState[channel];
            }
            g_mixBuffer[(size_t)frame * (size_t)channels + (size_t)channel] +=
                sample * gains[channel];
        }
        stream->readFrame = (stream->readFrame + 1) % stream->capacity;
    }
    stream->available -= take;
    const double rate = g_mixSpec.freq > 0 ? (double)g_mixSpec.freq : (double)SODIUM_AUDIO_RATE;
    stream->positionSeconds += (double)take / rate;
    if (stream->looping && stream->duration > 0.0) {
        while (stream->positionSeconds >= stream->duration) {
            stream->positionSeconds -= stream->duration;
        }
    }
    if (take < (uint32_t)frames && stream->available == 0 && stream->finished) {
        stream->playing = 0;
    }
}

static void sodium_audio_stream_mix(int frames) {
    for (int index = 0; index < SODIUM_AUDIO_MUSIC_TRACKS; index++) {
        SodiumStreamData* stream = &g_music[index];
        if (!stream->used || !stream->playing || stream->paused) {
            continue;
        }
        float pan = stream->pan;
        float gain = stream->volume * g_masterVolume * g_musicBusVolume *
                     sodium_audio_stream_apply_fade(stream, frames);
        if (stream->spatial) {
            gain *= sodium_audio_spatial_gain(stream->x, stream->y, stream->maxDistance, &pan);
        }
        sodium_audio_mix_stream(stream, gain, pan, stream->cutoff, frames);
    }
    for (int index = 0; index < SODIUM_AUDIO_STREAM_VOICES; index++) {
        SodiumStreamData* stream = &g_streamVoices[index];
        if (!stream->playing || stream->soundIndex < 0) {
            continue;
        }
        const SodiumStreamSoundData* sound = &g_streamSounds[stream->soundIndex];
        if (!sound->used) {
            continue;
        }
        float pan = sound->pan;
        float gain = sound->volume * g_masterVolume * g_effectBusVolume *
                     sodium_audio_stream_apply_fade(stream, frames);
        if (sound->spatial) {
            gain *= sodium_audio_spatial_gain(sound->x, sound->y, sound->maxDistance, &pan);
        }
        sodium_audio_mix_stream(stream, gain, pan, sound->cutoff, frames);
    }
}

static void sodium_audio_stream_stop(SodiumStreamData* stream) {
    SDL_Thread* thread;
    SDL_LockMutex(g_lock);
    stream->quit = 1;
    stream->playing = 0;
    stream->paused = 0;
    thread = stream->thread;
    stream->thread = NULL;
    SDL_UnlockMutex(g_lock);
    if (thread != NULL) {
        SDL_WaitThread(thread, NULL);
    }
    SDL_LockMutex(g_lock);
    stream->quit = 0;
    stream->readFrame = 0;
    stream->writeFrame = 0;
    stream->available = 0;
    stream->finished = 0;
    stream->fading = 0;
    stream->fadeStop = 0;
    stream->positionSeconds = 0.0;
    stream->totalFrames = 0;
    if (stream->ownsPath) {
        SDL_free(stream->path);
        stream->path = NULL;
    }
    memset(stream->filterState, 0, sizeof stream->filterState);
    SDL_UnlockMutex(g_lock);
}

static void sodium_audio_stream_start(SodiumStreamData* stream) {
    SDL_LockMutex(g_lock);
    if (!stream->used) {
        SDL_UnlockMutex(g_lock);
        return;
    }
    stream->finished = 0;
    stream->playing = 1;
    SDL_UnlockMutex(g_lock);

    SDL_Thread* thread =
        SDL_CreateThread(sodium_audio_stream_thread, "sodium_stream", stream);
    SDL_LockMutex(g_lock);
    if (thread == NULL) {
        stream->playing = 0;
        snprintf(g_error, sizeof g_error, "cannot create the stream thread");
    } else {
        stream->thread = thread;
    }
    SDL_UnlockMutex(g_lock);
}

static SodiumStreamData* sodium_audio_music_data(unsigned int id) {
    if (id == 0 || id > SODIUM_AUDIO_MUSIC_TRACKS) {
        return NULL;
    }
    return g_music[id - 1].used ? &g_music[id - 1] : NULL;
}

static SodiumStreamSoundData* sodium_audio_sound_data(unsigned int id) {
    if (id == 0 || id > SODIUM_AUDIO_STREAM_SOUNDS) {
        return NULL;
    }
    return g_streamSounds[id - 1].used ? &g_streamSounds[id - 1] : NULL;
}

typedef struct SodiumStreamControls {
    float* volume;
    float* pan;
    float* cutoff;
    float* x;
    float* y;
    float* maxDistance;
    int* spatial;
} SodiumStreamControls;

static void sodium_stream_controls_music(SodiumStreamData* stream, SodiumStreamControls* controls) {
    controls->volume = &stream->volume;
    controls->pan = &stream->pan;
    controls->cutoff = &stream->cutoff;
    controls->x = &stream->x;
    controls->y = &stream->y;
    controls->maxDistance = &stream->maxDistance;
    controls->spatial = &stream->spatial;
}

static void sodium_stream_controls_sound(SodiumStreamSoundData* data,
                                         SodiumStreamControls* controls) {
    controls->volume = &data->volume;
    controls->pan = &data->pan;
    controls->cutoff = &data->cutoff;
    controls->x = &data->x;
    controls->y = &data->y;
    controls->maxDistance = &data->maxDistance;
    controls->spatial = &data->spatial;
}

static void sodium_stream_set_volume(const SodiumStreamControls* controls, float volume) {
    if (!(volume >= 0.0f) || !isfinite(volume)) {
        volume = 0.0f;
    }
    SDL_LockMutex(g_lock);
    *controls->volume = volume;
    SDL_UnlockMutex(g_lock);
}

static void sodium_stream_set_pan(const SodiumStreamControls* controls, float pan) {
    if (!isfinite(pan)) {
        pan = 0.0f;
    }
    pan = pan < -1.0f ? -1.0f : (pan > 1.0f ? 1.0f : pan);
    SDL_LockMutex(g_lock);
    *controls->pan = pan;
    SDL_UnlockMutex(g_lock);
}

static void sodium_stream_set_filter(const SodiumStreamControls* controls, float cutoffHz) {
    if (!(cutoffHz >= 0.0f) || !isfinite(cutoffHz)) {
        cutoffHz = 0.0f;
    }
    SDL_LockMutex(g_lock);
    *controls->cutoff = cutoffHz;
    SDL_UnlockMutex(g_lock);
}

static void sodium_stream_set_position(const SodiumStreamControls* controls, float x, float y,
                                       float maxDistance) {
    SDL_LockMutex(g_lock);
    if (isfinite(x) && isfinite(y) && maxDistance > 0.0f && isfinite(maxDistance)) {
        *controls->x = x;
        *controls->y = y;
        *controls->maxDistance = maxDistance;
        *controls->spatial = 1;
    } else {
        *controls->spatial = 0;
    }
    SDL_UnlockMutex(g_lock);
}

static int sodium_audio_probe_duration(const char* fileName, double* duration) {
    SodiumMusicDecoder probe;
    if (!sodium_audio_decoder_open(fileName, &probe)) {
        sodium_audio_decoder_close(&probe);
        return 0;
    }
    *duration = probe.duration;
    sodium_audio_decoder_close(&probe);
    return 1;
}

static unsigned int sodium_audio_store_music(char* path, unsigned char* memory,
                                             int memorySize, double duration) {
    const int ringFrames = sodium_audio_ring_frames();
    float* ring = SDL_malloc(sizeof(float) * (size_t)g_mixSpec.channels *
                             (size_t)ringFrames);
    if (ring == NULL) {
        SDL_free(path);
        SDL_free(memory);
        sodium_audio_error("cannot allocate the music buffers");
        return 0;
    }
    SDL_LockMutex(g_lock);
    int slot = -1;
    for (int index = 0; index < SODIUM_AUDIO_MUSIC_TRACKS; index++) {
        if (!g_music[index].used) {
            slot = index;
            break;
        }
    }
    if (slot < 0) {
        SDL_UnlockMutex(g_lock);
        SDL_free(path);
        SDL_free(memory);
        SDL_free(ring);
        sodium_audio_error("music limit reached");
        return 0;
    }
    SodiumStreamData* stream = &g_music[slot];
    memset(stream, 0, sizeof *stream);
    stream->path = path;
    stream->memoryData = memory;
    stream->memorySize = memorySize;
    stream->ring = ring;
    stream->capacity = (uint32_t)ringFrames;
    stream->volume = 1.0f;
    stream->fade = 1.0f;
    stream->fadeTo = 1.0f;
    stream->duration = duration;
    stream->soundIndex = -1;
    stream->used = 1;
    SDL_UnlockMutex(g_lock);
    return (unsigned int)slot + 1;
}

static unsigned int sodium_audio_load_music(const char* fileName) {
    double duration = 0.0;
    if (!sodium_audio_probe_duration(fileName, &duration)) {
        sodium_audio_error("cannot open the music file");
        return 0;
    }
    char* path = SDL_strdup(fileName);
    if (path == NULL) {
        sodium_audio_error("cannot allocate the music path");
        return 0;
    }
    return sodium_audio_store_music(path, NULL, 0, duration);
}

static unsigned int sodium_audio_load_music_memory(const unsigned char* data, int dataSize) {
    if (data == NULL || dataSize <= 0) {
        sodium_audio_error("invalid music data");
        return 0;
    }
    SodiumMusicDecoder probe;
    if (!sodium_audio_decoder_open_memory(data, dataSize, &probe)) {
        sodium_audio_decoder_close(&probe);
        sodium_audio_error("cannot decode the music data");
        return 0;
    }
    const double duration = probe.duration;
    sodium_audio_decoder_close(&probe);
    unsigned char* copy = SDL_malloc((size_t)dataSize);
    if (copy == NULL) {
        sodium_audio_error("cannot allocate the music data");
        return 0;
    }
    memcpy(copy, data, (size_t)dataSize);
    return sodium_audio_store_music(NULL, copy, dataSize, duration);
}

static unsigned int sodium_audio_load_stream_sound(const char* fileName) {
    double duration = 0.0;
    if (!sodium_audio_probe_duration(fileName, &duration)) {
        sodium_audio_error("cannot open the stream file");
        return 0;
    }
    char* path = SDL_strdup(fileName);
    if (path == NULL) {
        sodium_audio_error("cannot allocate the stream path");
        return 0;
    }

    SDL_LockMutex(g_lock);
    int slot = -1;
    for (int index = 0; index < SODIUM_AUDIO_STREAM_SOUNDS; index++) {
        if (!g_streamSounds[index].used) {
            slot = index;
            break;
        }
    }
    if (slot < 0) {
        SDL_UnlockMutex(g_lock);
        SDL_free(path);
        sodium_audio_error("stream sound limit reached");
        return 0;
    }
    SodiumStreamSoundData* sound = &g_streamSounds[slot];
    memset(sound, 0, sizeof *sound);
    sound->path = path;
    sound->duration = duration;
    sound->volume = 1.0f;
    sound->used = 1;
    SDL_UnlockMutex(g_lock);
    return (unsigned int)slot + 1;
}

static void sodium_audio_play_music(SodiumStreamData* stream) {
    sodium_audio_stream_stop(stream);
    SDL_LockMutex(g_lock);
    stream->paused = 0;
    stream->fade = 1.0f;
    stream->fading = 0;
    stream->fadeStop = 0;
    SDL_UnlockMutex(g_lock);
    sodium_audio_stream_start(stream);
}

static void sodium_audio_stop_sound_voices(int soundIndex) {
    for (int index = 0; index < SODIUM_AUDIO_STREAM_VOICES; index++) {
        SodiumStreamData* voice = &g_streamVoices[index];
        if (voice->used && voice->soundIndex == soundIndex) {
            sodium_audio_stream_stop(voice);
        }
    }
}

static int sodium_audio_voice_has_ring(SodiumStreamData* voice) {
    if (voice->ring != NULL) {
        return 1;
    }
    const int ringFrames = sodium_audio_ring_frames();
    float* ring = SDL_malloc(sizeof(float) * (size_t)g_mixSpec.channels *
                             (size_t)ringFrames);
    if (ring == NULL) {
        sodium_audio_error("cannot allocate the stream voice buffer");
        return 0;
    }
    voice->ring = ring;
    voice->capacity = (uint32_t)ringFrames;
    voice->used = 1;
    voice->soundIndex = -1;
    return 1;
}

static void sodium_audio_play_sound_voice(int soundIndex) {
    SDL_LockMutex(g_lock);
    int slot = -1;
    for (int offset = 0; offset < SODIUM_AUDIO_STREAM_VOICES; offset++) {
        const int candidate = (g_voiceCursor + offset) % SODIUM_AUDIO_STREAM_VOICES;
        if (!g_streamVoices[candidate].playing) {
            slot = candidate;
            break;
        }
    }
    if (slot < 0) {
        slot = g_voiceCursor;
    }
    g_voiceCursor = (slot + 1) % SODIUM_AUDIO_STREAM_VOICES;
    SDL_UnlockMutex(g_lock);

    SodiumStreamData* voice = &g_streamVoices[slot];
    sodium_audio_stream_stop(voice);
    if (!sodium_audio_voice_has_ring(voice)) {
        return;
    }
    const char* sourcePath = g_streamSounds[soundIndex].path;
    char* path = sourcePath != NULL ? SDL_strdup(sourcePath) : NULL;
    if (path == NULL) {
        sodium_audio_error("cannot copy the stream path");
        return;
    }

    SDL_LockMutex(g_lock);
    voice->path = path;
    voice->ownsPath = 1;
    voice->soundIndex = soundIndex;
    voice->startSeconds = 0.0;
    voice->positionSeconds = 0.0;
    voice->paused = 0;
    voice->looping = 0;
    const float fadeIn = g_streamSounds[soundIndex].fadeIn;
    voice->fadeFrom = 0.0f;
    voice->fadeTo = 1.0f;
    voice->fade = fadeIn > 0.0f ? 0.0f : 1.0f;
    voice->fadeElapsed = 0.0;
    voice->fadeDuration = (double)fadeIn;
    voice->fading = fadeIn > 0.0f;
    voice->fadeStop = 0;
    SDL_UnlockMutex(g_lock);
    sodium_audio_stream_start(voice);
}

SodiumMusic SodiumLoadMusic(const char* fileName) {
    SodiumMusic music;
    music.id = 0;
    if (!g_initialized || fileName == NULL) {
        sodium_audio_error("audio is not initialized or the path is invalid");
        return music;
    }
    music.id = sodium_audio_load_music(fileName);
    return music;
}

SodiumMusic SodiumLoadMusicStreamFromMemory(const unsigned char* data, int dataSize) {
    SodiumMusic music;
    music.id = 0;
    if (!g_initialized) {
        sodium_audio_error("audio is not initialized");
        return music;
    }
    music.id = sodium_audio_load_music_memory(data, dataSize);
    return music;
}

void SodiumUnloadMusic(SodiumMusic music) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return;
    }
    sodium_audio_stream_stop(stream);
    SDL_LockMutex(g_lock);
    SDL_free(stream->path);
    SDL_free(stream->memoryData);
    SDL_free(stream->ring);
    memset(stream, 0, sizeof *stream);
    SDL_UnlockMutex(g_lock);
}

int SodiumReloadMusic(SodiumMusic music, const char* fileName) {
    if (!g_initialized || fileName == NULL) {
        return 0;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return 0;
    }
    double duration = 0.0;
    if (!sodium_audio_probe_duration(fileName, &duration)) {
        return 0;
    }
    char* path = SDL_strdup(fileName);
    if (path == NULL) {
        return 0;
    }
    SDL_LockMutex(g_lock);
    const int active = stream->playing;
    const int paused = stream->paused;
    const int looping = stream->looping;
    const float volume = stream->volume;
    const float pan = stream->pan;
    const float cutoff = stream->cutoff;
    const float x = stream->x;
    const float y = stream->y;
    const float maxDistance = stream->maxDistance;
    const int spatial = stream->spatial;
    double resume = stream->positionSeconds;
    SDL_UnlockMutex(g_lock);
    if (resume < 0.0) {
        resume = 0.0;
    }
    if (duration > 0.0 && resume > duration) {
        resume = duration;
    }

    sodium_audio_stream_stop(stream);
    SDL_LockMutex(g_lock);
    char* previousPath = stream->path;
    unsigned char* previousMemory = stream->memoryData;
    stream->path = path;
    stream->memoryData = NULL;
    stream->memorySize = 0;
    stream->duration = duration;
    stream->volume = volume;
    stream->pan = pan;
    stream->cutoff = cutoff;
    stream->x = x;
    stream->y = y;
    stream->maxDistance = maxDistance;
    stream->spatial = spatial;
    stream->looping = looping;
    stream->startSeconds = resume;
    stream->positionSeconds = resume;
    stream->fade = 1.0f;
    stream->fading = 0;
    stream->fadeStop = 0;
    SDL_UnlockMutex(g_lock);
    SDL_free(previousPath);
    SDL_free(previousMemory);
    if (active) {
        sodium_audio_stream_start(stream);
        if (paused) {
            SDL_LockMutex(g_lock);
            stream->paused = 1;
            SDL_UnlockMutex(g_lock);
        }
    }
    return 1;
}

void SodiumPlayMusic(SodiumMusic music) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream != NULL) {
        sodium_audio_play_music(stream);
    }
}

void SodiumStopMusic(SodiumMusic music) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream != NULL) {
        sodium_audio_stream_stop(stream);
    }
}

void SodiumPauseMusic(SodiumMusic music) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream != NULL) {
        SDL_LockMutex(g_lock);
        stream->paused = 1;
        SDL_UnlockMutex(g_lock);
    }
}

void SodiumResumeMusic(SodiumMusic music) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream != NULL) {
        SDL_LockMutex(g_lock);
        stream->paused = 0;
        SDL_UnlockMutex(g_lock);
    }
}

void SodiumSetMusicVolume(SodiumMusic music, float volume) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return;
    }
    SodiumStreamControls controls;
    sodium_stream_controls_music(stream, &controls);
    sodium_stream_set_volume(&controls, volume);
}

void SodiumSetMusicPan(SodiumMusic music, float pan) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return;
    }
    SodiumStreamControls controls;
    sodium_stream_controls_music(stream, &controls);
    sodium_stream_set_pan(&controls, pan);
}

void SodiumSetMusicFilter(SodiumMusic music, float cutoffHz) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return;
    }
    SodiumStreamControls controls;
    sodium_stream_controls_music(stream, &controls);
    sodium_stream_set_filter(&controls, cutoffHz);
}

void SodiumSetMusicPosition(SodiumMusic music, float x, float y, float maxDistance) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return;
    }
    SodiumStreamControls controls;
    sodium_stream_controls_music(stream, &controls);
    sodium_stream_set_position(&controls, x, y, maxDistance);
}

void SodiumSetMusicLooping(SodiumMusic music, int looping) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream != NULL) {
        SDL_LockMutex(g_lock);
        stream->looping = looping != 0;
        SDL_UnlockMutex(g_lock);
    }
}

void SodiumSeekMusic(SodiumMusic music, double seconds) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return;
    }
    if (!(seconds >= 0.0) || !isfinite(seconds)) {
        seconds = 0.0;
    }
    if (stream->duration > 0.0 && seconds > stream->duration) {
        seconds = stream->duration;
    }

    SDL_LockMutex(g_lock);
    const int playing = stream->playing;
    const int paused = stream->paused;
    SDL_UnlockMutex(g_lock);
    if (!playing) {
        SDL_LockMutex(g_lock);
        stream->startSeconds = seconds;
        stream->positionSeconds = seconds;
        SDL_UnlockMutex(g_lock);
        return;
    }
    sodium_audio_stream_stop(stream);
    SDL_LockMutex(g_lock);
    stream->startSeconds = seconds;
    stream->positionSeconds = seconds;
    stream->paused = paused;
    stream->fade = 1.0f;
    stream->fading = 0;
    stream->fadeStop = 0;
    SDL_UnlockMutex(g_lock);
    sodium_audio_stream_start(stream);
}

double SodiumGetMusicTime(SodiumMusic music) {
    if (!g_initialized) {
        return 0.0;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return 0.0;
    }
    SDL_LockMutex(g_lock);
    const double position = stream->positionSeconds;
    SDL_UnlockMutex(g_lock);
    return position;
}

double SodiumGetMusicTimeLength(SodiumMusic music) {
    if (!g_initialized) {
        return 0.0;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    return stream != NULL ? stream->duration : 0.0;
}

void SodiumFadeMusicIn(SodiumMusic music, double seconds) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return;
    }

    if (!(seconds >= 0.0) || !isfinite(seconds)) {
        seconds = 0.0;
    }
    SDL_LockMutex(g_lock);
    const int playing = stream->playing;
    SDL_UnlockMutex(g_lock);
    if (!playing) {
        sodium_audio_stream_stop(stream);
    }

    SDL_LockMutex(g_lock);
    if (!playing) {
        stream->startSeconds = 0.0;
        stream->paused = 0;
    }
    stream->fadeFrom = 0.0f;
    stream->fadeTo = 1.0f;
    stream->fadeElapsed = 0.0;
    stream->fadeDuration = seconds;
    stream->fade = seconds > 0.0 ? 0.0f : 1.0f;
    stream->fading = seconds > 0.0;
    stream->fadeStop = 0;
    SDL_UnlockMutex(g_lock);

    if (!playing) {
        sodium_audio_stream_start(stream);
    }
}

void SodiumFadeMusicOut(SodiumMusic music, double seconds) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return;
    }
    if (!(seconds >= 0.0) || !isfinite(seconds)) {
        seconds = 0.0;
    }
    if (seconds <= 0.0) {
        sodium_audio_stream_stop(stream);
        return;
    }
    SDL_LockMutex(g_lock);
    stream->paused = 0;
    stream->fadeFrom = stream->fade;
    stream->fadeTo = 0.0f;
    stream->fadeElapsed = 0.0;
    stream->fadeDuration = seconds;
    stream->fading = 1;
    stream->fadeStop = 1;
    SDL_UnlockMutex(g_lock);
}

void SodiumCrossfadeMusic(SodiumMusic from, SodiumMusic to, double seconds) {
    if (!g_initialized || from.id == to.id) {
        return;
    }
    if (!(seconds >= 0.0) || !isfinite(seconds)) {
        seconds = 0.0;
    }
    SodiumStreamData* source = sodium_audio_music_data(from.id);
    SodiumStreamData* target = sodium_audio_music_data(to.id);
    if (target == NULL) {
        return;
    }
    if (seconds <= 0.0) {
        if (source != NULL) {
            sodium_audio_stream_stop(source);
        }
        if (!SodiumIsMusicPlaying(to)) {
            SodiumPlayMusic(to);
        }
        return;
    }

    int targetPlaying = 0;
    SDL_LockMutex(g_lock);
    targetPlaying = target->playing;
    SDL_UnlockMutex(g_lock);
    if (!targetPlaying) {
        SodiumPlayMusic(to);
    }

    SDL_LockMutex(g_lock);
    const float targetFrom = targetPlaying ? target->fade : 0.0f;
    target->fadeFrom = targetFrom;
    target->fadeTo = 1.0f;
    target->fade = targetFrom;
    target->fadeElapsed = 0.0;
    target->fadeDuration = seconds;
    target->fading = 1;
    target->fadeStop = 0;
    if (source != NULL) {
        source->paused = 0;
        source->fadeFrom = source->fade;
        source->fadeTo = 0.0f;
        source->fadeElapsed = 0.0;
        source->fadeDuration = seconds;
        source->fading = 1;
        source->fadeStop = 1;
    }
    SDL_UnlockMutex(g_lock);
}

int SodiumIsMusicPlaying(SodiumMusic music) {
    if (!g_initialized) {
        return 0;
    }
    SodiumStreamData* stream = sodium_audio_music_data(music.id);
    if (stream == NULL) {
        return 0;
    }
    SDL_LockMutex(g_lock);
    const int playing = stream->playing;
    SDL_UnlockMutex(g_lock);
    return playing;
}

SodiumStreamSound SodiumLoadStreamSound(const char* fileName) {
    SodiumStreamSound sound;
    sound.id = 0;
    if (!g_initialized || fileName == NULL) {
        sodium_audio_error("audio is not initialized or the path is invalid");
        return sound;
    }
    sound.id = sodium_audio_load_stream_sound(fileName);
    return sound;
}

void SodiumUnloadStreamSound(SodiumStreamSound sound) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamSoundData* data = sodium_audio_sound_data(sound.id);
    if (data == NULL) {
        return;
    }
    sodium_audio_stop_sound_voices((int)(sound.id - 1));
    SDL_LockMutex(g_lock);
    SDL_free(data->path);
    memset(data, 0, sizeof *data);
    SDL_UnlockMutex(g_lock);
}

int SodiumReloadStreamSound(SodiumStreamSound sound, const char* fileName) {
    if (!g_initialized || fileName == NULL) {
        return 0;
    }
    SodiumStreamSoundData* data = sodium_audio_sound_data(sound.id);
    if (data == NULL) {
        return 0;
    }
    double duration = 0.0;
    if (!sodium_audio_probe_duration(fileName, &duration)) {
        return 0;
    }
    char* path = SDL_strdup(fileName);
    if (path == NULL) {
        return 0;
    }
    SDL_LockMutex(g_lock);
    char* previousPath = data->path;
    data->path = path;
    data->duration = duration;
    SDL_UnlockMutex(g_lock);
    SDL_free(previousPath);
    return 1;
}

void SodiumPlayStreamSound(SodiumStreamSound sound) {
    if (!g_initialized) {
        return;
    }
    if (sodium_audio_sound_data(sound.id) == NULL) {
        return;
    }
    sodium_audio_play_sound_voice((int)(sound.id - 1));
}

void SodiumStopStreamSound(SodiumStreamSound sound) {
    if (!g_initialized) {
        return;
    }
    if (sodium_audio_sound_data(sound.id) == NULL) {
        return;
    }
    sodium_audio_stop_sound_voices((int)(sound.id - 1));
}

void SodiumSetStreamSoundVolume(SodiumStreamSound sound, float volume) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamSoundData* data = sodium_audio_sound_data(sound.id);
    if (data == NULL) {
        return;
    }
    SodiumStreamControls controls;
    sodium_stream_controls_sound(data, &controls);
    sodium_stream_set_volume(&controls, volume);
}

void SodiumSetStreamSoundPan(SodiumStreamSound sound, float pan) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamSoundData* data = sodium_audio_sound_data(sound.id);
    if (data == NULL) {
        return;
    }
    SodiumStreamControls controls;
    sodium_stream_controls_sound(data, &controls);
    sodium_stream_set_pan(&controls, pan);
}

void SodiumSetStreamSoundFilter(SodiumStreamSound sound, float cutoffHz) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamSoundData* data = sodium_audio_sound_data(sound.id);
    if (data == NULL) {
        return;
    }
    SodiumStreamControls controls;
    sodium_stream_controls_sound(data, &controls);
    sodium_stream_set_filter(&controls, cutoffHz);
}

void SodiumSetStreamSoundPosition(SodiumStreamSound sound, float x, float y,
                                  float maxDistance) {
    if (!g_initialized) {
        return;
    }
    SodiumStreamSoundData* data = sodium_audio_sound_data(sound.id);
    if (data == NULL) {
        return;
    }
    SodiumStreamControls controls;
    sodium_stream_controls_sound(data, &controls);
    sodium_stream_set_position(&controls, x, y, maxDistance);
}

int SodiumIsStreamSoundPlaying(SodiumStreamSound sound) {
    if (!g_initialized) {
        return 0;
    }
    if (sodium_audio_sound_data(sound.id) == NULL) {
        return 0;
    }
    int playing = 0;
    SDL_LockMutex(g_lock);
    for (int index = 0; index < SODIUM_AUDIO_STREAM_VOICES; index++) {
        const SodiumStreamData* voice = &g_streamVoices[index];
        if (voice->used && voice->soundIndex == (int)(sound.id - 1) && voice->playing) {
            playing = 1;
            break;
        }
    }
    SDL_UnlockMutex(g_lock);
    return playing;
}

void SodiumFadeStreamSoundIn(SodiumStreamSound sound, double seconds) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_STREAM_SOUNDS) {
        return;
    }
    if (!(seconds >= 0.0) || !isfinite(seconds)) {
        seconds = 0.0;
    }
    SDL_LockMutex(g_lock);
    SodiumStreamSoundData* data = &g_streamSounds[sound.id - 1];
    if (data->used) {
        data->fadeIn = (float)seconds;
        for (int index = 0; index < SODIUM_AUDIO_STREAM_VOICES; index++) {
            SodiumStreamData* voice = &g_streamVoices[index];
            if (!voice->used || voice->soundIndex != (int)(sound.id - 1)) {
                continue;
            }
            voice->fadeFrom = voice->fade;
            voice->fadeTo = 1.0f;
            voice->fadeElapsed = 0.0;
            voice->fadeDuration = seconds;
            voice->fading = seconds > 0.0;
            voice->fadeStop = 0;
            voice->paused = 0;
            if (seconds <= 0.0) {
                voice->fade = 1.0f;
            }
        }
    }
    SDL_UnlockMutex(g_lock);
}

void SodiumFadeStreamSoundOut(SodiumStreamSound sound, double seconds) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_STREAM_SOUNDS) {
        return;
    }
    if (!(seconds >= 0.0) || !isfinite(seconds)) {
        seconds = 0.0;
    }
    if (seconds <= 0.0) {
        sodium_audio_stop_sound_voices((int)(sound.id - 1));
        return;
    }
    SDL_LockMutex(g_lock);
    for (int index = 0; index < SODIUM_AUDIO_STREAM_VOICES; index++) {
        SodiumStreamData* voice = &g_streamVoices[index];
        if (!voice->used || voice->soundIndex != (int)(sound.id - 1)) {
            continue;
        }
        voice->fadeFrom = voice->fade;
        voice->fadeTo = 0.0f;
        voice->fadeElapsed = 0.0;
        voice->fadeDuration = seconds;
        voice->fading = 1;
        voice->fadeStop = 1;
        voice->paused = 0;
    }
    SDL_UnlockMutex(g_lock);
}

void SodiumCrossfadeStreamSound(SodiumStreamSound from, SodiumStreamSound to, double seconds) {
    if (!g_initialized || from.id == to.id || from.id == 0 ||
        from.id > SODIUM_AUDIO_STREAM_SOUNDS || to.id == 0 ||
        to.id > SODIUM_AUDIO_STREAM_SOUNDS) {
        return;
    }
    if (!(seconds >= 0.0) || !isfinite(seconds)) {
        seconds = 0.0;
    }
    if (seconds <= 0.0) {
        SodiumFadeStreamSoundIn(to, 0.0);
        if (!SodiumIsStreamSoundPlaying(to)) {
            SodiumPlayStreamSound(to);
        }
        SodiumFadeStreamSoundOut(from, 0.0);
        return;
    }
    const int playing = SodiumIsStreamSoundPlaying(to);
    SodiumFadeStreamSoundIn(to, seconds);
    if (!playing) {
        SodiumPlayStreamSound(to);
    }
    SodiumFadeStreamSoundOut(from, seconds);
}

double SodiumGetStreamSoundTime(SodiumStreamSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_STREAM_SOUNDS) {
        return 0.0;
    }
    double time = 0.0;
    SDL_LockMutex(g_lock);
    for (int index = 0; index < SODIUM_AUDIO_STREAM_VOICES; index++) {
        const SodiumStreamData* voice = &g_streamVoices[index];
        if (voice->used && voice->soundIndex == (int)(sound.id - 1) && voice->playing) {
            time = voice->positionSeconds;
            break;
        }
    }
    SDL_UnlockMutex(g_lock);
    return time;
}

double SodiumGetStreamSoundTimeLength(SodiumStreamSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_STREAM_SOUNDS) {
        return 0.0;
    }
    SDL_LockMutex(g_lock);
    const SodiumStreamSoundData* data = &g_streamSounds[sound.id - 1];
    const double duration = data->used ? data->duration : 0.0;
    SDL_UnlockMutex(g_lock);
    return duration;
}

int SodiumGetStreamSoundVoiceCount(SodiumStreamSound sound) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_STREAM_SOUNDS) {
        return 0;
    }
    int count = 0;
    SDL_LockMutex(g_lock);
    for (int index = 0; index < SODIUM_AUDIO_STREAM_VOICES; index++) {
        const SodiumStreamData* voice = &g_streamVoices[index];
        if (voice->used && voice->soundIndex == (int)(sound.id - 1) && voice->playing) {
            count++;
        }
    }
    SDL_UnlockMutex(g_lock);
    return count;
}

double SodiumGetStreamSoundVoiceTime(SodiumStreamSound sound, int index) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_STREAM_SOUNDS || index < 0) {
        return 0.0;
    }
    double time = 0.0;
    SDL_LockMutex(g_lock);
    for (int voiceIndex = 0; voiceIndex < SODIUM_AUDIO_STREAM_VOICES; voiceIndex++) {
        const SodiumStreamData* voice = &g_streamVoices[voiceIndex];
        if (!voice->used || voice->soundIndex != (int)(sound.id - 1) || !voice->playing) {
            continue;
        }
        if (index == 0) {
            time = voice->positionSeconds;
            break;
        }
        index--;
    }
    SDL_UnlockMutex(g_lock);
    return time;
}

static uint32_t sodium_audio_reverb_length(float seconds, int channel) {
    const int rate = g_mixSpec.freq > 0 ? g_mixSpec.freq : SODIUM_AUDIO_RATE;
    int length = (int)(seconds * (float)rate) + channel * SODIUM_AUDIO_REVERB_STEREO_SPREAD;
    return length > 0 ? (uint32_t)length : 1;
}

static void sodium_audio_reverb_free(void) {
    for (int channel = 0; channel < SODIUM_AUDIO_REVERB_CHANNELS; channel++) {
        SDL_free(g_reverb.channels[channel].storage);
    }
    memset(g_reverb.channels, 0, sizeof g_reverb.channels);
    g_reverb.channelCount = 0;
    g_reverb.initialized = 0;
}

static int sodium_audio_reverb_init(void) {
    sodium_audio_reverb_free();
    int channels = g_mixSpec.channels;
    if (channels > SODIUM_AUDIO_REVERB_CHANNELS) {
        channels = SODIUM_AUDIO_REVERB_CHANNELS;
    }
    if (channels <= 0) {
        return 0;
    }
    for (int channel = 0; channel < channels; channel++) {
        SodiumReverbChannel* data = &g_reverb.channels[channel];
        size_t total = 0;
        for (int index = 0; index < SODIUM_AUDIO_REVERB_COMBS; index++) {
            data->combLength[index] =
                sodium_audio_reverb_length(sodium_audio_comb_seconds[index], channel);
            total += data->combLength[index];
        }
        for (int index = 0; index < SODIUM_AUDIO_REVERB_ALLPASSES; index++) {
            data->allpassLength[index] =
                sodium_audio_reverb_length(sodium_audio_allpass_seconds[index], channel);
            total += data->allpassLength[index];
        }
        data->storage = SDL_calloc(total, sizeof(float));
        if (data->storage == NULL) {
            sodium_audio_reverb_free();
            return 0;
        }
        float* cursor = data->storage;
        for (int index = 0; index < SODIUM_AUDIO_REVERB_COMBS; index++) {
            data->comb[index] = cursor;
            cursor += data->combLength[index];
        }
        for (int index = 0; index < SODIUM_AUDIO_REVERB_ALLPASSES; index++) {
            data->allpass[index] = cursor;
            cursor += data->allpassLength[index];
        }
    }
    g_reverb.channelCount = channels;
    g_reverb.initialized = 1;
    return 1;
}

static float sodium_audio_reverb_channel(SodiumReverbChannel* data, float input, float feedback,
                                         float damping) {
    float output = 0.0f;
    for (int index = 0; index < SODIUM_AUDIO_REVERB_COMBS; index++) {
        const uint32_t position = data->combIndex[index];
        const float delayed = data->comb[index][position];
        data->combStore[index] = delayed * (1.0f - damping) + data->combStore[index] * damping;
        data->comb[index][position] = input + data->combStore[index] * feedback;
        data->combIndex[index] = (position + 1) % data->combLength[index];
        output += delayed;
    }
    output *= SODIUM_AUDIO_REVERB_COMB_MIX;
    for (int index = 0; index < SODIUM_AUDIO_REVERB_ALLPASSES; index++) {
        const uint32_t position = data->allpassIndex[index];
        const float delayed = data->allpass[index][position];
        const float value = -output + delayed;
        data->allpass[index][position] =
            output + delayed * SODIUM_AUDIO_REVERB_ALLPASS_FEEDBACK;
        data->allpassIndex[index] = (position + 1) % data->allpassLength[index];
        output = value;
    }
    return output;
}

static void sodium_audio_reverb_process(int frames) {
    if (!g_reverb.initialized || g_reverb.wet <= 0.0f) {
        return;
    }
    float feedback = SODIUM_AUDIO_REVERB_FEEDBACK_BASE +
                     g_reverb.room * SODIUM_AUDIO_REVERB_FEEDBACK_SCALE;
    if (feedback > SODIUM_AUDIO_REVERB_FEEDBACK_MAX) {
        feedback = SODIUM_AUDIO_REVERB_FEEDBACK_MAX;
    }
    const float damping = g_reverb.damping * SODIUM_AUDIO_REVERB_DAMPING_SCALE;
    const int channels = g_mixSpec.channels;
    int reverbChannels = channels;
    if (reverbChannels > g_reverb.channelCount) {
        reverbChannels = g_reverb.channelCount;
    }
    memcpy(g_reverbDry, g_mixBuffer, sizeof(float) * (size_t)frames * (size_t)channels);
    for (int frame = 0; frame < frames; frame++) {
        const size_t offset = (size_t)frame * (size_t)channels;
        float input = 0.0f;
        for (int channel = 0; channel < channels; channel++) {
            input += g_reverbDry[offset + (size_t)channel];
        }
        input /= (float)channels;
        for (int channel = 0; channel < reverbChannels; channel++) {
            const float wet =
                sodium_audio_reverb_channel(&g_reverb.channels[channel], input, feedback, damping);
            g_mixBuffer[offset + (size_t)channel] += wet * g_reverb.wet;
        }
    }
}

void SodiumSetReverb(float wet, float room, float damping) {
    if (!isfinite(wet)) {
        wet = 0.0f;
    }
    if (!isfinite(room)) {
        room = 0.0f;
    }
    if (!isfinite(damping)) {
        damping = 0.0f;
    }
    wet = wet < 0.0f ? 0.0f : (wet > 1.0f ? 1.0f : wet);
    room = room < 0.0f ? 0.0f : (room > 1.0f ? 1.0f : room);
    damping = damping < 0.0f ? 0.0f : (damping > 1.0f ? 1.0f : damping);
    if (g_lock != NULL) {
        SDL_LockMutex(g_lock);
        g_reverb.wet = wet;
        g_reverb.room = room;
        g_reverb.damping = damping;
        SDL_UnlockMutex(g_lock);
    } else {
        g_reverb.wet = wet;
        g_reverb.room = room;
        g_reverb.damping = damping;
    }
}

void SodiumSetBusVolume(SodiumAudioBus bus, float volume) {
    if (!(volume >= 0.0f) || !isfinite(volume)) {
        volume = 0.0f;
    }
    if (g_lock == NULL) {
        if (bus == SODIUM_AUDIO_BUS_EFFECTS) {
            g_effectBusVolume = volume;
        } else if (bus == SODIUM_AUDIO_BUS_MUSIC) {
            g_musicBusVolume = volume;
        }
        return;
    }
    SDL_LockMutex(g_lock);
    if (bus == SODIUM_AUDIO_BUS_EFFECTS) {
        g_effectBusVolume = volume;
    } else if (bus == SODIUM_AUDIO_BUS_MUSIC) {
        g_musicBusVolume = volume;
    }
    SDL_UnlockMutex(g_lock);
}

void SodiumSetSoundPan(SodiumSound sound, float pan) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return;
    }
    if (!isfinite(pan)) {
        pan = 0.0f;
    }
    if (pan < -1.0f) {
        pan = -1.0f;
    } else if (pan > 1.0f) {
        pan = 1.0f;
    }
    SDL_LockMutex(g_lock);
    g_sounds[sound.id - 1].pan = pan;
    SDL_UnlockMutex(g_lock);
}

void SodiumSetSoundFilter(SodiumSound sound, float cutoffHz) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return;
    }
    if (!(cutoffHz >= 0.0f) || !isfinite(cutoffHz)) {
        cutoffHz = 0.0f;
    }
    SDL_LockMutex(g_lock);
    g_sounds[sound.id - 1].cutoff = cutoffHz;
    SDL_UnlockMutex(g_lock);
}

void SodiumSetSoundPosition(SodiumSound sound, float x, float y, float maxDistance) {
    if (!g_initialized || sound.id == 0 || sound.id > SODIUM_AUDIO_MAX_SOUNDS) {
        return;
    }
    SDL_LockMutex(g_lock);
    SodiumSoundData* data = &g_sounds[sound.id - 1];
    if (isfinite(x) && isfinite(y) && maxDistance > 0.0f && isfinite(maxDistance)) {
        data->x = x;
        data->y = y;
        data->maxDistance = maxDistance;
        data->spatial = 1;
    } else {
        data->spatial = 0;
    }
    SDL_UnlockMutex(g_lock);
}

void SodiumSetAudioListener(float x, float y) {
    if (!isfinite(x) || !isfinite(y)) {
        return;
    }
    if (g_lock != NULL) {
        SDL_LockMutex(g_lock);
        g_listenerX = x;
        g_listenerY = y;
        SDL_UnlockMutex(g_lock);
    } else {
        g_listenerX = x;
        g_listenerY = y;
    }
}

void SodiumSetMasterVolume(float volume) {
    if (!(volume >= 0.0f) || !isfinite(volume)) {
        volume = 0.0f;
    }
    if (g_lock != NULL) {
        SDL_LockMutex(g_lock);
        g_masterVolume = volume;
        SDL_UnlockMutex(g_lock);
    } else {
        g_masterVolume = volume;
    }
}

typedef enum SodiumAudioAssetKind {
    SODIUM_AUDIO_ASSET_SOUND = 0,
    SODIUM_AUDIO_ASSET_MUSIC,
    SODIUM_AUDIO_ASSET_STREAM
} SodiumAudioAssetKind;

typedef struct SodiumAudioAssetEntry {
    char* path;
    SodiumAudioAssetKind kind;
    int references;
    Sint64 modified;
    Sint64 size;
    SodiumSound sound;
    SodiumMusic music;
    SodiumStreamSound stream;
} SodiumAudioAssetEntry;

struct SodiumAudioAssetManager {
    SodiumAudioAssetEntry* entries;
    int count;
    int capacity;
};

static char* sodium_audio_asset_dup(const char* text) {
    return sodium_common_dup(text, SDL_malloc);
}

static int sodium_audio_asset_stat(const char* path, Sint64* modified, Sint64* size) {
    return sodium_common_path_stat(path, modified, size);
}

static int sodium_audio_asset_reserve(SodiumAudioAssetManager* manager, int needed) {
    return sodium_common_reserve((void**)&manager->entries, &manager->capacity, needed,
                                 sizeof(SodiumAudioAssetEntry), 8, SDL_realloc);
}

static int sodium_audio_asset_find(const SodiumAudioAssetManager* manager, const char* path,
                                   SodiumAudioAssetKind kind) {
    return sodium_common_asset_find(manager->entries, manager->count,
                                    sizeof(SodiumAudioAssetEntry),
                                    offsetof(SodiumAudioAssetEntry, path),
                                    offsetof(SodiumAudioAssetEntry, kind), SIZE_MAX, path,
                                    (int)kind, 0);
}

static int sodium_audio_asset_load(SodiumAudioAssetEntry* entry) {
    switch (entry->kind) {
        case SODIUM_AUDIO_ASSET_SOUND:
            entry->sound = SodiumLoadSound(entry->path);
            return entry->sound.id != 0;
        case SODIUM_AUDIO_ASSET_MUSIC:
            entry->music = SodiumLoadMusic(entry->path);
            return entry->music.id != 0;
        case SODIUM_AUDIO_ASSET_STREAM:
            entry->stream = SodiumLoadStreamSound(entry->path);
            return entry->stream.id != 0;
    }
    return 0;
}

static void sodium_audio_asset_unload(SodiumAudioAssetEntry* entry) {
    switch (entry->kind) {
        case SODIUM_AUDIO_ASSET_SOUND:
            SodiumUnloadSound(entry->sound);
            entry->sound.id = 0;
            break;
        case SODIUM_AUDIO_ASSET_MUSIC:
            SodiumUnloadMusic(entry->music);
            entry->music.id = 0;
            break;
        case SODIUM_AUDIO_ASSET_STREAM:
            SodiumUnloadStreamSound(entry->stream);
            entry->stream.id = 0;
            break;
    }
}

static int sodium_audio_asset_acquire(SodiumAudioAssetManager* manager, const char* path,
                                      SodiumAudioAssetKind kind) {
    const int existing = sodium_audio_asset_find(manager, path, kind);
    if (existing >= 0) {
        manager->entries[existing].references++;
        return existing;
    }
    if (!sodium_audio_asset_reserve(manager, manager->count + 1)) {
        return -1;
    }
    char* copy = sodium_audio_asset_dup(path);
    if (copy == NULL) {
        return -1;
    }
    SodiumAudioAssetEntry* entry = &manager->entries[manager->count];
    memset(entry, 0, sizeof *entry);
    entry->path = copy;
    entry->kind = kind;
    if (!sodium_audio_asset_load(entry)) {
        SDL_free(copy);
        memset(entry, 0, sizeof *entry);
        return -1;
    }
    entry->references = 1;
    sodium_audio_asset_stat(path, &entry->modified, &entry->size);
    manager->count++;
    return manager->count - 1;
}

static int sodium_audio_asset_reload(SodiumAudioAssetEntry* entry);

static void sodium_audio_asset_unload_adapter(void* entry) {
    sodium_audio_asset_unload((SodiumAudioAssetEntry*)entry);
}

static void sodium_audio_asset_free_path(void* pointer) {
    SDL_free(pointer);
}

static int sodium_audio_asset_reload_adapter(void* entry) {
    return sodium_audio_asset_reload((SodiumAudioAssetEntry*)entry);
}

static int sodium_audio_asset_release(SodiumAudioAssetManager* manager, const char* path,
                                      SodiumAudioAssetKind kind) {
    const int index = sodium_audio_asset_find(manager, path, kind);
    if (index < 0) {
        return 0;
    }
    SodiumAudioAssetEntry* entry = &manager->entries[index];
    return sodium_common_release_asset(manager->entries, &manager->count,
                                       sizeof(SodiumAudioAssetEntry), index, &entry->references,
                                       &entry->path, sodium_audio_asset_unload_adapter,
                                       sodium_audio_asset_free_path);
}

static int sodium_audio_asset_reload(SodiumAudioAssetEntry* entry) {
    int reloaded = 0;
    switch (entry->kind) {
        case SODIUM_AUDIO_ASSET_SOUND:
            reloaded = SodiumReloadSound(entry->sound, entry->path);
            break;
        case SODIUM_AUDIO_ASSET_MUSIC:
            reloaded = SodiumReloadMusic(entry->music, entry->path);
            break;
        case SODIUM_AUDIO_ASSET_STREAM:
            reloaded = SodiumReloadStreamSound(entry->stream, entry->path);
            break;
    }
    if (reloaded) {
        sodium_audio_asset_stat(entry->path, &entry->modified, &entry->size);
    }
    return reloaded;
}

SodiumAudioAssetManager* SodiumCreateAudioAssetManager(void) {
    return SDL_calloc(1, sizeof(SodiumAudioAssetManager));
}

void SodiumDestroyAudioAssetManager(SodiumAudioAssetManager* manager) {
    if (manager == NULL) {
        return;
    }
    for (int index = 0; index < manager->count; index++) {
        sodium_audio_asset_unload(&manager->entries[index]);
        SDL_free(manager->entries[index].path);
    }
    SDL_free(manager->entries);
    SDL_free(manager);
}

SodiumSound SodiumGetSoundAsset(SodiumAudioAssetManager* manager, const char* fileName) {
    SodiumSound empty;
    empty.id = 0;
    if (manager == NULL || fileName == NULL) {
        return empty;
    }
    const int index = sodium_audio_asset_acquire(manager, fileName, SODIUM_AUDIO_ASSET_SOUND);
    return index >= 0 ? manager->entries[index].sound : empty;
}

SodiumMusic SodiumGetMusicAsset(SodiumAudioAssetManager* manager, const char* fileName) {
    SodiumMusic empty;
    empty.id = 0;
    if (manager == NULL || fileName == NULL) {
        return empty;
    }
    const int index = sodium_audio_asset_acquire(manager, fileName, SODIUM_AUDIO_ASSET_MUSIC);
    return index >= 0 ? manager->entries[index].music : empty;
}

SodiumStreamSound SodiumGetStreamSoundAsset(SodiumAudioAssetManager* manager,
                                            const char* fileName) {
    SodiumStreamSound empty;
    empty.id = 0;
    if (manager == NULL || fileName == NULL) {
        return empty;
    }
    const int index = sodium_audio_asset_acquire(manager, fileName, SODIUM_AUDIO_ASSET_STREAM);
    return index >= 0 ? manager->entries[index].stream : empty;
}

int SodiumReleaseSoundAsset(SodiumAudioAssetManager* manager, const char* fileName) {
    if (manager == NULL || fileName == NULL) {
        return 0;
    }
    return sodium_audio_asset_release(manager, fileName, SODIUM_AUDIO_ASSET_SOUND);
}

int SodiumReleaseMusicAsset(SodiumAudioAssetManager* manager, const char* fileName) {
    if (manager == NULL || fileName == NULL) {
        return 0;
    }
    return sodium_audio_asset_release(manager, fileName, SODIUM_AUDIO_ASSET_MUSIC);
}

int SodiumReleaseStreamSoundAsset(SodiumAudioAssetManager* manager, const char* fileName) {
    if (manager == NULL || fileName == NULL) {
        return 0;
    }
    return sodium_audio_asset_release(manager, fileName, SODIUM_AUDIO_ASSET_STREAM);
}

int SodiumReloadAudioAssets(SodiumAudioAssetManager* manager) {
    if (manager == NULL) {
        return 0;
    }
    return sodium_common_reload_assets(manager->entries, manager->count,
                                       sizeof(SodiumAudioAssetEntry),
                                       sodium_audio_asset_reload_adapter);
}

int SodiumUpdateAudioAssets(SodiumAudioAssetManager* manager) {
    if (manager == NULL) {
        return 0;
    }
    int reloaded = 0;
    for (int index = 0; index < manager->count; index++) {
        SodiumAudioAssetEntry* entry = &manager->entries[index];
        Sint64 modified = -1;
        Sint64 size = -1;
        sodium_audio_asset_stat(entry->path, &modified, &size);
        if (modified < 0 || (modified == entry->modified && size == entry->size)) {
            continue;
        }
        if (sodium_audio_asset_reload(entry)) {
            reloaded++;
            continue;
        }
        /* keep the failed stat so a broken file is not reloaded every frame */
        entry->modified = modified;
        entry->size = size;
    }
    return reloaded;
}
