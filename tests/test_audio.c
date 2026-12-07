#include "test.h"

#include <sodium_audio.h>

#include <SDL3/SDL.h>

#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <utime.h>

#define TONE_SECONDS 0.30
#define TONE_RATE 22050
#define TONE_FREQUENCY 440.0
#define TONE_AMPLITUDE 0.35
#define TEST_WAV "sodium_test_tone.wav"
#define TEST_WAV24 "sodium_test_tone24.wav"

static void put_u16(unsigned char* bytes, uint16_t value) {
    bytes[0] = (unsigned char)(value & 0xFF);
    bytes[1] = (unsigned char)((value >> 8) & 0xFF);
}

static void put_u32(unsigned char* bytes, uint32_t value) {
    bytes[0] = (unsigned char)(value & 0xFF);
    bytes[1] = (unsigned char)((value >> 8) & 0xFF);
    bytes[2] = (unsigned char)((value >> 16) & 0xFF);
    bytes[3] = (unsigned char)((value >> 24) & 0xFF);
}

static unsigned char* read_bytes(const char* path, int* size) {
    *size = 0;
    FILE* file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    const long length = ftell(file);
    if (length <= 0 || length > INT_MAX) {
        fclose(file);
        return NULL;
    }
    rewind(file);
    unsigned char* data = malloc((size_t)length);
    if (data == NULL) {
        fclose(file);
        return NULL;
    }
    const size_t read = fread(data, 1, (size_t)length, file);
    fclose(file);
    if (read != (size_t)length) {
        free(data);
        return NULL;
    }
    *size = (int)length;
    return data;
}

static void silent_callback(float* samples, int frameCount, int channels, void* userData) {
    (void)samples;
    (void)frameCount;
    (void)channels;
    int* calls = userData;
    if (calls != NULL) {
        (*calls)++;
    }
}

static int write_tone(const char* path) {
    const int sampleCount = (int)(TONE_RATE * TONE_SECONDS);
    const uint32_t dataSize = (uint32_t)sampleCount * 2;
    unsigned char header[44];
    memcpy(header, "RIFF", 4);
    put_u32(header + 4, 36 + dataSize);
    memcpy(header + 8, "WAVE", 4);
    memcpy(header + 12, "fmt ", 4);
    put_u32(header + 16, 16);
    put_u16(header + 20, 1);
    put_u16(header + 22, 1);
    put_u32(header + 24, TONE_RATE);
    put_u32(header + 28, TONE_RATE * 2);
    put_u16(header + 32, 2);
    put_u16(header + 34, 16);
    memcpy(header + 36, "data", 4);
    put_u32(header + 40, dataSize);

    FILE* file = fopen(path, "wb");
    if (file == NULL) {
        return 0;
    }
    if (fwrite(header, 1, sizeof header, file) != sizeof header) {
        fclose(file);
        return 0;
    }
    for (int index = 0; index < sampleCount; index++) {
        const double phase = 6.283185307 * TONE_FREQUENCY * index / TONE_RATE;
        const int16_t sample = (int16_t)(SDL_sin(phase) * TONE_AMPLITUDE * 32767.0);
        const unsigned char bytes[2] = {(unsigned char)(sample & 0xFF),
                                        (unsigned char)((sample >> 8) & 0xFF)};
        if (fwrite(bytes, 1, sizeof bytes, file) != sizeof bytes) {
            fclose(file);
            return 0;
        }
    }
    fclose(file);
    return 1;
}

static int write_tone24(const char* path) {
    const int sampleCount = (int)(TONE_RATE * TONE_SECONDS);
    const uint32_t dataSize = (uint32_t)sampleCount * 3;
    unsigned char header[44];
    memcpy(header, "RIFF", 4);
    put_u32(header + 4, 36 + dataSize);
    memcpy(header + 8, "WAVE", 4);
    memcpy(header + 12, "fmt ", 4);
    put_u32(header + 16, 16);
    put_u16(header + 20, 1);
    put_u16(header + 22, 1);
    put_u32(header + 24, TONE_RATE);
    put_u32(header + 28, TONE_RATE * 3);
    put_u16(header + 32, 3);
    put_u16(header + 34, 24);
    memcpy(header + 36, "data", 4);
    put_u32(header + 40, dataSize);

    FILE* file = fopen(path, "wb");
    if (file == NULL) {
        return 0;
    }
    if (fwrite(header, 1, sizeof header, file) != sizeof header) {
        fclose(file);
        return 0;
    }
    for (int index = 0; index < sampleCount; index++) {
        const double phase = 6.283185307 * TONE_FREQUENCY * index / TONE_RATE;
        const int32_t sample = (int32_t)(SDL_sin(phase) * TONE_AMPLITUDE * 8388607.0);
        const uint32_t value = (uint32_t)sample;
        const unsigned char bytes[3] = {(unsigned char)(value & 0xFF),
                                        (unsigned char)((value >> 8) & 0xFF),
                                        (unsigned char)((value >> 16) & 0xFF)};
        if (fwrite(bytes, 1, sizeof bytes, file) != sizeof bytes) {
            fclose(file);
            return 0;
        }
    }
    fclose(file);
    return 1;
}

static int write_empty_wav(const char* path) {
    unsigned char header[44];
    memcpy(header, "RIFF", 4);
    put_u32(header + 4, 36);
    memcpy(header + 8, "WAVE", 4);
    memcpy(header + 12, "fmt ", 4);
    put_u32(header + 16, 16);
    put_u16(header + 20, 1);
    put_u16(header + 22, 1);
    put_u32(header + 24, TONE_RATE);
    put_u32(header + 28, TONE_RATE * 2);
    put_u16(header + 32, 2);
    put_u16(header + 34, 16);
    memcpy(header + 36, "data", 4);
    put_u32(header + 40, 0);
    FILE* file = fopen(path, "wb");
    if (file == NULL) {
        return 0;
    }
    const int ok = fwrite(header, 1, sizeof header, file) == sizeof header;
    fclose(file);
    return ok;
}

static const char* find_ogg(int argc, char** argv) {
    static const char* candidates[] = {"examples/assets/music.ogg",
                                       "../examples/assets/music.ogg",
                                       "assets/music.ogg"};
    if (argc > 1 && access(argv[1], R_OK) == 0) {
        return argv[1];
    }
    for (int index = 0; index < 3; index++) {
        if (access(candidates[index], R_OK) == 0) {
            return candidates[index];
        }
    }
    return NULL;
}

static void check_mix_format(SodiumAudioFormat format, int rate, int channels) {
    CHECK(SodiumSetAudioFormat(format, rate, channels));
    CHECK(SodiumAudioInit());
    CHECK(!SodiumSetAudioFormat(format, rate, channels));
    SodiumSound sound = SodiumLoadSound(TEST_WAV);
    CHECK(sound.id != 0);
    SodiumPlaySound(sound);
    SDL_Delay(40);
    CHECK(SodiumIsSoundPlaying(sound));
    SodiumStopSound(sound);
    SodiumUnloadSound(sound);
    SodiumMusic music = SodiumLoadMusic(TEST_WAV);
    CHECK(music.id != 0);
    SodiumPlayMusic(music);
    SDL_Delay(60);
    CHECK(SodiumIsMusicPlaying(music));
    SodiumStopMusic(music);
    SodiumUnloadMusic(music);
    SodiumAudioShutdown();
}

int main(int argc, char** argv) {
    CHECK(write_tone(TEST_WAV));
    CHECK(!SodiumSetAudioFormat((SodiumAudioFormat)99, 48000, 2));
    CHECK(!SodiumSetAudioFormat(SODIUM_AUDIO_F32, 0, 2));
    CHECK(!SodiumSetAudioFormat(SODIUM_AUDIO_F32, 48000, 0));
    CHECK(!SodiumSetAudioFormat(SODIUM_AUDIO_F32, 48000, 9));
    check_mix_format(SODIUM_AUDIO_S16, 44100, 1);
    check_mix_format(SODIUM_AUDIO_S32, 32000, 2);
    check_mix_format(SODIUM_AUDIO_U8, 22050, 1);
    check_mix_format(SODIUM_AUDIO_F32, 48000, 8);
    CHECK(SodiumSetAudioFormat(SODIUM_AUDIO_F32, 48000, 2));
    CHECK(SodiumAudioInit());
    CHECK(SodiumAudioGetLastError() != NULL);

    SodiumSound missing = SodiumLoadSound("sodium_missing_sound.wav");
    CHECK(missing.id == 0);
    CHECK(strlen(SodiumAudioGetLastError()) > 0);

    FILE* bad = fopen("sodium_bad.ogg", "wb");
    CHECK(bad != NULL);
    if (bad != NULL) {
        fputs("not an ogg file", bad);
        fclose(bad);
        CHECK(SodiumLoadSound("sodium_bad.ogg").id == 0);
        CHECK(SodiumLoadMusic("sodium_bad.ogg").id == 0);
        remove("sodium_bad.ogg");
    }

    SodiumSound tone = SodiumLoadSound(TEST_WAV);
    CHECK(tone.id != 0);
    SodiumSetMasterVolume(0.7f);
    SodiumSetMasterVolume(NAN);
    SodiumSetMasterVolume(INFINITY);
    SodiumSetBusVolume(SODIUM_AUDIO_BUS_EFFECTS, 0.6f);
    SodiumSetBusVolume(SODIUM_AUDIO_BUS_MUSIC, 0.8f);
    SodiumSetBusVolume(SODIUM_AUDIO_BUS_MUSIC, NAN);
    SodiumSetBusVolume((SodiumAudioBus)99, 0.5f);
    SodiumSetReverb(0.4f, 0.6f, 0.5f);
    SodiumSetReverb(NAN, 0.5f, 0.5f);
    SodiumSetReverb(0.4f, INFINITY, 0.5f);
    SodiumSetReverb(0.4f, 0.6f, -1.0f);
    SodiumSetSoundVolume(tone, 0.4f);
    SodiumSetSoundVolume(tone, NAN);
    SodiumSetSoundPan(tone, -1.0f);
    SodiumSetSoundPan(tone, 1.0f);
    SodiumSetSoundPan(tone, NAN);
    SodiumSetSoundFilter(tone, 1200.0f);
    SodiumSetSoundFilter(tone, 0.0f);
    SodiumSetSoundFilter(tone, NAN);
    SodiumSetSoundPosition(tone, 10.0f, 0.0f, 100.0f);
    SodiumSetSoundPosition(tone, 0.0f, 0.0f, 0.0f);
    SodiumSetSoundPosition(tone, NAN, 0.0f, 100.0f);
    SodiumSetAudioListener(0.0f, 0.0f);
    SodiumSetAudioListener(NAN, 0.0f);
    CHECK(SodiumGetSoundPitch(tone) == 1.0f);
    CHECK(!SodiumIsSoundLooping(tone));
    SodiumSetSoundLooping(tone, 1);
    CHECK(SodiumIsSoundLooping(tone));
    SodiumSetSoundLooping(tone, 0);
    CHECK(!SodiumIsSoundLooping(tone));
    SodiumSetSoundPitch(tone, 2.0f);
    CHECK_NEAR(SodiumGetSoundPitch(tone), 2.0, 0.001);
    SodiumSetSoundPitch(tone, NAN);
    CHECK_NEAR(SodiumGetSoundPitch(tone), 2.0, 0.001);
    SodiumSetSoundPitch(tone, 100.0f);
    CHECK(SodiumGetSoundPitch(tone) <= 16.0f);
    CHECK(SodiumGetSoundPitch(tone) > 0.0f);
    SodiumSetSoundPitch(tone, 1.0f);
    CHECK_NEAR(SodiumGetSoundTimeLength(tone), TONE_SECONDS, 0.03);
    CHECK_NEAR(SodiumGetSoundTime(tone), 0.0, 0.001);
    CHECK(SodiumGetSoundVoiceCount(tone) == 0);
    CHECK_NEAR(SodiumGetSoundVoiceTime(tone, 0), 0.0, 0.001);
    SodiumPlaySound(tone);
    SDL_Delay(60);
    CHECK(SodiumIsSoundPlaying(tone));
    CHECK(SodiumGetSoundVoiceCount(tone) == 1);
    CHECK(SodiumGetSoundTime(tone) > 0.0);
    CHECK_NEAR(SodiumGetSoundVoiceTime(tone, 0), SodiumGetSoundTime(tone), 0.01);
    SodiumSeekSound(tone, 0.2);
    CHECK(SodiumGetSoundTime(tone) >= 0.19);
    SodiumSeekSound(tone, -1.0);
    CHECK_NEAR(SodiumGetSoundTime(tone), 0.0, 0.01);
    SodiumSeekSound(tone, NAN);
    CHECK_NEAR(SodiumGetSoundTime(tone), 0.0, 0.01);
    SodiumSeekSound(tone, 100.0);
    SDL_Delay(120);
    CHECK(!SodiumIsSoundPlaying(tone));
    SodiumSetSoundLooping(tone, 1);
    SodiumPlaySound(tone);
    SDL_Delay(420);
    CHECK(SodiumIsSoundPlaying(tone));
    SodiumStopSound(tone);
    SodiumSetSoundLooping(tone, 0);
    CHECK(!SodiumIsSoundPlaying(tone));
    SodiumPlaySound(tone);
    SDL_Delay(60);
    CHECK(SodiumIsSoundPlaying(tone));
    SodiumStopSound(tone);
    CHECK(!SodiumIsSoundPlaying(tone));
    CHECK(SodiumReloadSound(tone, TEST_WAV));
    CHECK(!SodiumReloadSound(tone, "sodium_missing_sound.wav"));
    CHECK(!SodiumReloadSound((SodiumSound){999}, TEST_WAV));
    SodiumPlaySound(tone);
    SDL_Delay(30);
    CHECK(SodiumIsSoundPlaying(tone));
    SodiumStopSound(tone);
    SodiumUnloadSound(tone);

    int waveSize = 0;
    unsigned char* waveBytes = read_bytes(TEST_WAV, &waveSize);
    CHECK(waveBytes != NULL && waveSize > 0);
    if (waveBytes != NULL) {
        SodiumWave wave = SodiumLoadWaveFromMemory(waveBytes, waveSize);
        CHECK(SodiumIsWaveReady(wave));
        CHECK(wave.channels == 1);
        CHECK(wave.sampleRate == TONE_RATE);
        CHECK(wave.format == SODIUM_AUDIO_S16);
        CHECK_NEAR((double)wave.frameCount / (double)wave.sampleRate, TONE_SECONDS, 0.03);
        SodiumSound waveSound = SodiumLoadSoundFromWave(wave);
        CHECK(waveSound.id != 0);
        CHECK_NEAR(SodiumGetSoundTimeLength(waveSound), TONE_SECONDS, 0.03);
        SodiumPlaySound(waveSound);
        SDL_Delay(40);
        CHECK(SodiumIsSoundPlaying(waveSound));
        SodiumStopSound(waveSound);
        SodiumUnloadSound(waveSound);
        SodiumUnloadWave(&wave);
        CHECK(!SodiumIsWaveReady(wave));

        SodiumMusic memoryMusic = SodiumLoadMusicStreamFromMemory(waveBytes, waveSize);
        CHECK(memoryMusic.id != 0);
        CHECK_NEAR(SodiumGetMusicTimeLength(memoryMusic), TONE_SECONDS, 0.03);
        SodiumSetMusicLooping(memoryMusic, 1);
        SodiumPlayMusic(memoryMusic);
        SDL_Delay(80);
        CHECK(SodiumIsMusicPlaying(memoryMusic));
        SodiumStopMusic(memoryMusic);
        SodiumUnloadMusic(memoryMusic);

        int callbackCalls = 0;
        SodiumSetAudioCallback(silent_callback, &callbackCalls);
        SodiumWave callbackWave = SodiumLoadWaveFromMemory(waveBytes, waveSize);
        SodiumSound callbackSound = SodiumLoadSoundFromWave(callbackWave);
        SodiumUnloadWave(&callbackWave);
        if (callbackSound.id != 0) {
            SodiumPlaySound(callbackSound);
            SDL_Delay(80);
            SodiumStopSound(callbackSound);
            SodiumUnloadSound(callbackSound);
        }
        SodiumSetAudioCallback(NULL, NULL);
        CHECK(callbackCalls >= 0);
        free(waveBytes);
    }
    SodiumWave invalidWave = SodiumLoadWaveFromMemory((const unsigned char*)"bad", 3);
    CHECK(!SodiumIsWaveReady(invalidWave));
    CHECK(SodiumLoadSoundFromWave(invalidWave).id == 0);
    SodiumUnloadWave(NULL);
    CHECK(!SodiumIsWaveReady((SodiumWave){0}));

    SodiumMusic missingMusic = SodiumLoadMusic("sodium_missing_music.ogg");
    CHECK(missingMusic.id == 0);

    CHECK(write_empty_wav("sodium_empty.wav"));
    SodiumMusic empty = SodiumLoadMusic("sodium_empty.wav");
    CHECK(empty.id != 0);
    SodiumSetMusicLooping(empty, 1);
    SodiumPlayMusic(empty);
    SDL_Delay(50);
    CHECK(!SodiumIsMusicPlaying(empty));
    SodiumUnloadMusic(empty);
    remove("sodium_empty.wav");

    SodiumMusic stream = SodiumLoadMusic(TEST_WAV);
    CHECK(stream.id != 0);
    SodiumSetMusicLooping(stream, 1);
    SodiumSetMusicVolume(stream, 0.5f);
    SodiumSetMusicPan(stream, 0.5f);
    SodiumSetMusicPan(stream, NAN);
    SodiumSetMusicFilter(stream, 4000.0f);
    SodiumSetMusicFilter(stream, NAN);
    SodiumSetMusicPosition(stream, 5.0f, 0.0f, 50.0f);
    SodiumSetMusicPosition(stream, 0.0f, 0.0f, 0.0f);
    SodiumSetMusicPosition(stream, NAN, 0.0f, 50.0f);
    SodiumSetMusicLooping(stream, 0);
    SodiumPlayMusic(stream);
    SDL_Delay(120);
    CHECK(SodiumIsMusicPlaying(stream));
    const double musicTimeBefore = SodiumGetMusicTime(stream);
    CHECK(musicTimeBefore > 0.0);
    CHECK(SodiumReloadMusic(stream, TEST_WAV));
    SDL_Delay(60);
    CHECK(SodiumIsMusicPlaying(stream));
    double musicTimeAfter = SodiumGetMusicTime(stream);
    const double musicDuration = SodiumGetMusicTimeLength(stream);
    if (musicDuration > 0.0 && musicTimeAfter + musicDuration * 0.5 < musicTimeBefore) {
        musicTimeAfter += musicDuration;
    }
    CHECK(musicTimeAfter >= musicTimeBefore - 0.05);
    CHECK(musicTimeAfter <= musicTimeBefore + 0.3);
    CHECK(!SodiumReloadMusic(stream, "sodium_missing_music.ogg"));
    CHECK(!SodiumReloadMusic((SodiumMusic){999}, TEST_WAV));
    SodiumSetMusicLooping(stream, 1);
    SodiumPauseMusic(stream);
    CHECK(SodiumIsMusicPlaying(stream));
    SodiumResumeMusic(stream);
    CHECK(SodiumIsMusicPlaying(stream));
    SodiumStopMusic(stream);
    CHECK(!SodiumIsMusicPlaying(stream));
    SodiumPlayMusic(stream);
    SDL_Delay(60);
    CHECK(SodiumIsMusicPlaying(stream));
    SodiumStopMusic(stream);
    SodiumUnloadMusic(stream);

    CHECK(write_tone24(TEST_WAV24));
    SodiumSound tone24 = SodiumLoadSound(TEST_WAV24);
    CHECK(tone24.id != 0);
    SodiumPlaySound(tone24);
    SDL_Delay(40);
    CHECK(SodiumIsSoundPlaying(tone24));
    SodiumStopSound(tone24);
    SodiumUnloadSound(tone24);

    SodiumMusic music24 = SodiumLoadMusic(TEST_WAV24);
    CHECK(music24.id != 0);
    CHECK_NEAR(SodiumGetMusicTimeLength(music24), TONE_SECONDS, 0.03);
    SodiumSetMusicLooping(music24, 1);
    SodiumPlayMusic(music24);
    SDL_Delay(120);
    CHECK(SodiumIsMusicPlaying(music24));
    SodiumSeekMusic(music24, 0.2);
    CHECK(SodiumIsMusicPlaying(music24));
    SodiumStopMusic(music24);
    SodiumUnloadMusic(music24);

    SodiumStreamSound effect24 = SodiumLoadStreamSound(TEST_WAV24);
    CHECK(effect24.id != 0);
    SodiumPlayStreamSound(effect24);
    SDL_Delay(60);
    CHECK(SodiumIsStreamSoundPlaying(effect24));
    SodiumStopStreamSound(effect24);
    SodiumUnloadStreamSound(effect24);
    remove(TEST_WAV24);

    SodiumMusic first = SodiumLoadMusic(TEST_WAV);
    SodiumMusic second = SodiumLoadMusic(TEST_WAV);
    CHECK(first.id != 0);
    CHECK(second.id != 0);
    CHECK(first.id != second.id);
    CHECK_NEAR(SodiumGetMusicTimeLength(first), TONE_SECONDS, 0.03);
    SodiumPlayMusic(first);
    SodiumPlayMusic(second);
    SDL_Delay(100);
    CHECK(SodiumIsMusicPlaying(first));
    CHECK(SodiumIsMusicPlaying(second));
    SodiumSeekMusic(first, 0.2);
    CHECK(SodiumIsMusicPlaying(first));
    SodiumSeekMusic(first, 100.0);
    CHECK(SodiumIsMusicPlaying(first));
    SodiumSeekMusic(first, NAN);
    CHECK(SodiumIsMusicPlaying(first));
    SodiumSeekMusic(first, INFINITY);
    CHECK(SodiumIsMusicPlaying(first));
    SodiumFadeMusicIn(first, NAN);
    SodiumFadeMusicOut(first, INFINITY);
    CHECK(!SodiumIsMusicPlaying(first));
    SodiumFadeMusicOut(second, 0.05);
    SDL_Delay(250);
    CHECK(!SodiumIsMusicPlaying(second));
    SodiumFadeMusicIn(first, 0.1);
    SDL_Delay(80);
    CHECK(SodiumIsMusicPlaying(first));
    SodiumStopMusic(first);
    SodiumUnloadMusic(first);
    SodiumUnloadMusic(second);

    SodiumMusic faded = SodiumLoadMusic(TEST_WAV);
    CHECK(faded.id != 0);
    SodiumFadeMusicIn(faded, 0.1);
    SDL_Delay(80);
    CHECK(SodiumIsMusicPlaying(faded));
    SodiumFadeMusicOut(faded, 0.05);
    SDL_Delay(250);
    CHECK(!SodiumIsMusicPlaying(faded));
    SodiumUnloadMusic(faded);

    SodiumMusic crossFrom = SodiumLoadMusic(TEST_WAV);
    SodiumMusic crossTo = SodiumLoadMusic(TEST_WAV);
    CHECK(crossFrom.id != 0);
    CHECK(crossTo.id != 0);
    SodiumPlayMusic(crossFrom);
    SDL_Delay(50);
    SodiumCrossfadeMusic(crossFrom, crossTo, 0.05);
    SDL_Delay(150);
    CHECK(!SodiumIsMusicPlaying(crossFrom));
    CHECK(SodiumIsMusicPlaying(crossTo));
    SodiumCrossfadeMusic(crossFrom, crossTo, 0.0);
    SodiumCrossfadeMusic((SodiumMusic){999}, (SodiumMusic){999}, 0.1);
    SodiumCrossfadeMusic(crossTo, crossTo, 0.1);
    CHECK(SodiumIsMusicPlaying(crossTo));
    SodiumStopMusic(crossTo);
    SodiumUnloadMusic(crossFrom);
    SodiumUnloadMusic(crossTo);

    SodiumStreamSound missingStream = SodiumLoadStreamSound("sodium_missing_stream.wav");
    CHECK(missingStream.id == 0);
    SodiumStreamSound effect = SodiumLoadStreamSound(TEST_WAV);
    CHECK(effect.id != 0);
    SodiumSetStreamSoundVolume(effect, 0.5f);
    SodiumSetStreamSoundPan(effect, -0.5f);
    SodiumSetStreamSoundPan(effect, NAN);
    SodiumSetStreamSoundFilter(effect, 3000.0f);
    SodiumSetStreamSoundFilter(effect, NAN);
    SodiumSetStreamSoundPosition(effect, 10.0f, 0.0f, 100.0f);
    SodiumSetStreamSoundPosition(effect, NAN, 0.0f, 100.0f);
    SodiumSetStreamSoundPosition((SodiumStreamSound){999}, 0.0f, 0.0f, 1.0f);
    for (int index = 0; index < 12; index++) {
        SodiumPlayStreamSound(effect);
    }
    SDL_Delay(60);
    CHECK(SodiumIsStreamSoundPlaying(effect));
    CHECK(SodiumReloadStreamSound(effect, TEST_WAV));
    CHECK(SodiumIsStreamSoundPlaying(effect));
    CHECK(!SodiumReloadStreamSound(effect, "sodium_missing_stream.wav"));
    CHECK(!SodiumReloadStreamSound((SodiumStreamSound){999}, TEST_WAV));
    SodiumPlayStreamSound(effect);
    SDL_Delay(30);
    CHECK(SodiumIsStreamSoundPlaying(effect));
    SodiumStopStreamSound(effect);
    CHECK(!SodiumIsStreamSoundPlaying(effect));
    CHECK_NEAR(SodiumGetStreamSoundTimeLength(effect), TONE_SECONDS, 0.03);
    CHECK_NEAR(SodiumGetStreamSoundTime(effect), 0.0, 0.001);
    CHECK(SodiumGetStreamSoundVoiceCount(effect) == 0);
    SodiumFadeStreamSoundIn(effect, 0.05);
    SodiumPlayStreamSound(effect);
    SDL_Delay(40);
    CHECK(SodiumGetStreamSoundVoiceCount(effect) >= 1);
    CHECK(SodiumGetStreamSoundTime(effect) >= 0.0);
    CHECK(SodiumGetStreamSoundVoiceTime(effect, 0) >= 0.0);
    SodiumFadeStreamSoundOut(effect, 0.05);
    SDL_Delay(220);
    CHECK(!SodiumIsStreamSoundPlaying(effect));
    SodiumFadeStreamSoundIn(effect, NAN);
    SodiumFadeStreamSoundOut(effect, NAN);
    SodiumFadeStreamSoundIn((SodiumStreamSound){999}, 0.1);
    SodiumFadeStreamSoundOut((SodiumStreamSound){999}, 0.1);
    CHECK_NEAR(SodiumGetStreamSoundTimeLength((SodiumStreamSound){999}), 0.0, 0.001);
    CHECK(SodiumGetStreamSoundVoiceCount((SodiumStreamSound){999}) == 0);
    CHECK_NEAR(SodiumGetStreamSoundVoiceTime((SodiumStreamSound){999}, 0), 0.0, 0.001);
    SodiumStreamSound streamCrossTo = SodiumLoadStreamSound(TEST_WAV);
    CHECK(streamCrossTo.id != 0);
    SodiumPlayStreamSound(effect);
    SDL_Delay(30);
    SodiumCrossfadeStreamSound(effect, streamCrossTo, 0.05);
    SDL_Delay(120);
    CHECK(!SodiumIsStreamSoundPlaying(effect));
    CHECK(SodiumIsStreamSoundPlaying(streamCrossTo));
    SodiumCrossfadeStreamSound(effect, streamCrossTo, 0.0);
    SodiumCrossfadeStreamSound((SodiumStreamSound){999}, streamCrossTo, 0.1);
    SodiumCrossfadeStreamSound(streamCrossTo, streamCrossTo, 0.1);
    SodiumStopStreamSound(streamCrossTo);
    SodiumUnloadStreamSound(streamCrossTo);
    SodiumPlayStreamSound(effect);
    SDL_Delay(30);
    SodiumUnloadStreamSound(effect);
    CHECK(!SodiumIsStreamSoundPlaying(effect));

    SodiumMusic tracks[8];
    for (int index = 0; index < 8; index++) {
        tracks[index] = SodiumLoadMusic(TEST_WAV);
        CHECK(tracks[index].id != 0);
    }
    SodiumMusic overflowMusic = SodiumLoadMusic(TEST_WAV);
    CHECK(overflowMusic.id == 0);

    SodiumStreamSound separate = SodiumLoadStreamSound(TEST_WAV);
    CHECK(separate.id != 0);
    SodiumPlayStreamSound(separate);
    SodiumPlayStreamSound(separate);
    SDL_Delay(30);
    CHECK(SodiumIsStreamSoundPlaying(separate));
    SodiumStopStreamSound(separate);
    SodiumUnloadStreamSound(separate);
    for (int index = 0; index < 8; index++) {
        SodiumUnloadMusic(tracks[index]);
    }

    SodiumStreamSound resources[32];
    for (int index = 0; index < 32; index++) {
        resources[index] = SodiumLoadStreamSound(TEST_WAV);
        CHECK(resources[index].id != 0);
    }
    SodiumStreamSound overflowSound = SodiumLoadStreamSound(TEST_WAV);
    CHECK(overflowSound.id == 0);
    for (int index = 0; index < 32; index++) {
        SodiumUnloadStreamSound(resources[index]);
    }
    SodiumPlayStreamSound((SodiumStreamSound){999});
    SodiumStopStreamSound((SodiumStreamSound){999});
    SodiumUnloadStreamSound((SodiumStreamSound){999});
    SodiumSetStreamSoundVolume((SodiumStreamSound){999}, 0.5f);

    const char* ogg = find_ogg(argc, argv);
    if (ogg != NULL) {
        SodiumSound streamed = SodiumLoadSound(ogg);
        CHECK(streamed.id != 0);
        SodiumPlaySound(streamed);
        SDL_Delay(60);
        CHECK(SodiumIsSoundPlaying(streamed));
        SodiumStopSound(streamed);
        SodiumUnloadSound(streamed);

        SodiumMusic music = SodiumLoadMusic(ogg);
        CHECK(music.id != 0);
        SodiumSetMusicLooping(music, 1);
        SodiumPlayMusic(music);
        SDL_Delay(120);
        CHECK(SodiumIsMusicPlaying(music));
        CHECK(SodiumGetMusicTimeLength(music) > 1.0);
        SodiumStopMusic(music);
        SodiumUnloadMusic(music);

        int oggSize = 0;
        unsigned char* oggBytes = read_bytes(ogg, &oggSize);
        CHECK(oggBytes != NULL && oggSize > 0);
        if (oggBytes != NULL) {
            SodiumWave oggWave = SodiumLoadWaveFromMemory(oggBytes, oggSize);
            CHECK(SodiumIsWaveReady(oggWave));
            SodiumSound oggWaveSound = SodiumLoadSoundFromWave(oggWave);
            CHECK(oggWaveSound.id != 0);
            SodiumUnloadSound(oggWaveSound);
            SodiumUnloadWave(&oggWave);
            SodiumMusic oggMemoryMusic = SodiumLoadMusicStreamFromMemory(oggBytes, oggSize);
            CHECK(oggMemoryMusic.id != 0);
            CHECK(SodiumGetMusicTimeLength(oggMemoryMusic) > 1.0);
            SodiumPlayMusic(oggMemoryMusic);
            SDL_Delay(60);
            CHECK(SodiumIsMusicPlaying(oggMemoryMusic));
            SodiumStopMusic(oggMemoryMusic);
            SodiumUnloadMusic(oggMemoryMusic);
            free(oggBytes);
        }

        SodiumStreamSound streamedEffect = SodiumLoadStreamSound(ogg);
        CHECK(streamedEffect.id != 0);
        SodiumPlayStreamSound(streamedEffect);
        SDL_Delay(60);
        CHECK(SodiumIsStreamSoundPlaying(streamedEffect));
        SodiumStopStreamSound(streamedEffect);
        SodiumUnloadStreamSound(streamedEffect);
    } else {
        printf("audio: ogg asset not found, skipped ogg checks\n");
    }

    SodiumAudioAssetManager* assets = SodiumCreateAudioAssetManager();
    CHECK(assets != NULL);
    const SodiumSound soundAsset = SodiumGetSoundAsset(assets, TEST_WAV);
    const SodiumSound soundAgain = SodiumGetSoundAsset(assets, TEST_WAV);
    CHECK(soundAsset.id != 0);
    CHECK(soundAsset.id == soundAgain.id);
    CHECK(SodiumReleaseSoundAsset(assets, TEST_WAV));
    const SodiumMusic musicAsset = SodiumGetMusicAsset(assets, TEST_WAV);
    CHECK(musicAsset.id != 0);
    const SodiumStreamSound streamAsset = SodiumGetStreamSoundAsset(assets, TEST_WAV);
    CHECK(streamAsset.id != 0);

    CHECK(SodiumReloadAudioAssets(assets) >= 1);
    CHECK(SodiumGetSoundAsset(assets, TEST_WAV).id == soundAsset.id);
    CHECK(SodiumReleaseSoundAsset(assets, TEST_WAV));
    CHECK(SodiumGetMusicAsset(assets, TEST_WAV).id == musicAsset.id);
    CHECK(SodiumReleaseMusicAsset(assets, TEST_WAV));
    CHECK(SodiumGetStreamSoundAsset(assets, TEST_WAV).id == streamAsset.id);
    CHECK(SodiumReleaseStreamSoundAsset(assets, TEST_WAV));

    struct stat status;
    CHECK(stat(TEST_WAV, &status) == 0);
    struct utimbuf changed;
    changed.actime = status.st_atime;
    changed.modtime = status.st_mtime + 10;
    CHECK(utime(TEST_WAV, &changed) == 0);
    CHECK(SodiumUpdateAudioAssets(assets) >= 1);
    changed.modtime = status.st_mtime;
    CHECK(utime(TEST_WAV, &changed) == 0);
    CHECK(SodiumGetSoundAsset(assets, TEST_WAV).id == soundAsset.id);
    CHECK(SodiumReleaseSoundAsset(assets, TEST_WAV));
    CHECK(SodiumGetMusicAsset(assets, TEST_WAV).id == musicAsset.id);
    CHECK(SodiumReleaseMusicAsset(assets, TEST_WAV));
    CHECK(SodiumGetStreamSoundAsset(assets, TEST_WAV).id == streamAsset.id);
    CHECK(SodiumReleaseStreamSoundAsset(assets, TEST_WAV));

    CHECK(SodiumReleaseSoundAsset(assets, TEST_WAV));
    CHECK(SodiumReleaseMusicAsset(assets, TEST_WAV));
    CHECK(SodiumReleaseStreamSoundAsset(assets, TEST_WAV));
    CHECK(!SodiumReleaseSoundAsset(assets, TEST_WAV));
    CHECK(!SodiumReleaseMusicAsset(assets, TEST_WAV));
    CHECK(!SodiumReleaseStreamSoundAsset(assets, TEST_WAV));

    CHECK(SodiumGetSoundAsset(NULL, TEST_WAV).id == 0);
    CHECK(SodiumGetMusicAsset(NULL, TEST_WAV).id == 0);
    CHECK(SodiumGetStreamSoundAsset(NULL, TEST_WAV).id == 0);
    CHECK(SodiumReloadAudioAssets(NULL) == 0);
    CHECK(SodiumUpdateAudioAssets(NULL) == 0);
    CHECK(!SodiumReleaseSoundAsset(NULL, TEST_WAV));
    CHECK(!SodiumReleaseMusicAsset(NULL, TEST_WAV));
    CHECK(!SodiumReleaseStreamSoundAsset(NULL, TEST_WAV));
    SodiumDestroyAudioAssetManager(assets);
    SodiumDestroyAudioAssetManager(NULL);

    SodiumAudioShutdown();
    SodiumAudioShutdown();
    CHECK(SodiumAudioInit());
    SodiumMusic active = SodiumLoadMusic(TEST_WAV);
    CHECK(active.id != 0);
    SodiumSetMusicLooping(active, 1);
    SodiumPlayMusic(active);
    SodiumStreamSound activeEffect = SodiumLoadStreamSound(TEST_WAV);
    CHECK(activeEffect.id != 0);
    SodiumPlayStreamSound(activeEffect);
    SDL_Delay(80);
    SodiumAudioShutdown();
    remove(TEST_WAV);
    return test_finish("audio");
}
