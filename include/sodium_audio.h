#ifndef SODIUM_AUDIO_H
#define SODIUM_AUDIO_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum SodiumAudioFormat {
    SODIUM_AUDIO_F32 = 0,
    SODIUM_AUDIO_S16,
    SODIUM_AUDIO_S32,
    SODIUM_AUDIO_U8
} SodiumAudioFormat;

typedef struct SodiumSound {
    unsigned int id;
} SodiumSound;

typedef struct SodiumMusic {
    unsigned int id;
} SodiumMusic;

typedef struct SodiumStreamSound {
    unsigned int id;
} SodiumStreamSound;

typedef struct SodiumWave {
    void* data;
    unsigned int frameCount;
    unsigned int sampleRate;
    unsigned int channels;
    SodiumAudioFormat format;
} SodiumWave;

/* called on the audio thread with interleaved float samples in the mix format */
typedef void (*SodiumAudioCallback)(float* samples, int frameCount, int channels,
                                    void* userData);

/* call before SodiumAudioInit, the default is F32, 48 kHz, stereo */
int SodiumSetAudioFormat(SodiumAudioFormat format, int sampleRate, int channels);
int SodiumAudioInit(void);
void SodiumAudioShutdown(void);
const char* SodiumAudioGetLastError(void);
/* replaces the mix callback, called after the built-in voices and streams */
void SodiumSetAudioCallback(SodiumAudioCallback callback, void* userData);

/* wave data is owned by the wave, free with SodiumUnloadWave */
SodiumWave SodiumLoadWave(const char* fileName);
/* wav and ogg data, the caller keeps ownership of the buffer */
SodiumWave SodiumLoadWaveFromMemory(const unsigned char* data, int dataSize);
int SodiumIsWaveReady(SodiumWave wave);
void SodiumUnloadWave(SodiumWave* wave);
SodiumSound SodiumLoadSoundFromWave(SodiumWave wave);

/* wav and ogg files, decoded to the mix format at load time */
SodiumSound SodiumLoadSound(const char* fileName);
/* reloads in place, the handle and its volume, pan, filter, and position stay */
int SodiumReloadSound(SodiumSound sound, const char* fileName);
void SodiumUnloadSound(SodiumSound sound);
void SodiumPlaySound(SodiumSound sound);
void SodiumStopSound(SodiumSound sound);
void SodiumSetSoundVolume(SodiumSound sound, float volume);
void SodiumSetSoundLooping(SodiumSound sound, int looping);
int SodiumIsSoundLooping(SodiumSound sound);
/* pitch is 1 for the original speed */
void SodiumSetSoundPitch(SodiumSound sound, float pitch);
float SodiumGetSoundPitch(SodiumSound sound);
/* seeks every active voice, seconds are clamped to the length */
void SodiumSeekSound(SodiumSound sound, double seconds);
double SodiumGetSoundTime(SodiumSound sound);
double SodiumGetSoundTimeLength(SodiumSound sound);
int SodiumGetSoundVoiceCount(SodiumSound sound);
double SodiumGetSoundVoiceTime(SodiumSound sound, int index);
int SodiumIsSoundPlaying(SodiumSound sound);
void SodiumSetMasterVolume(float volume);

typedef enum SodiumAudioBus {
    SODIUM_AUDIO_BUS_EFFECTS = 0,
    SODIUM_AUDIO_BUS_MUSIC
} SodiumAudioBus;

void SodiumSetBusVolume(SodiumAudioBus bus, float volume);
void SodiumSetSoundPan(SodiumSound sound, float pan);
void SodiumSetSoundFilter(SodiumSound sound, float cutoffHz);
void SodiumSetSoundPosition(SodiumSound sound, float x, float y, float maxDistance);
void SodiumSetAudioListener(float x, float y);
/* wet and room set the reverb amount and decay, damping tames the tail, all 0..1 */
void SodiumSetReverb(float wet, float room, float damping);

/* music streams from disk instead of loading the whole file */
SodiumMusic SodiumLoadMusic(const char* fileName);
/* encoded wav or ogg data, copied into the stream */
SodiumMusic SodiumLoadMusicStreamFromMemory(const unsigned char* data, int dataSize);
/* resumes a playing track at its current position, the handle and its settings stay */
int SodiumReloadMusic(SodiumMusic music, const char* fileName);
void SodiumUnloadMusic(SodiumMusic music);
void SodiumPlayMusic(SodiumMusic music);
void SodiumStopMusic(SodiumMusic music);
void SodiumPauseMusic(SodiumMusic music);
void SodiumResumeMusic(SodiumMusic music);
void SodiumSetMusicVolume(SodiumMusic music, float volume);
void SodiumSetMusicPan(SodiumMusic music, float pan);
void SodiumSetMusicFilter(SodiumMusic music, float cutoffHz);
void SodiumSetMusicPosition(SodiumMusic music, float x, float y, float maxDistance);
void SodiumSetMusicLooping(SodiumMusic music, int looping);
void SodiumSeekMusic(SodiumMusic music, double seconds);
double SodiumGetMusicTime(SodiumMusic music);
double SodiumGetMusicTimeLength(SodiumMusic music);
void SodiumFadeMusicIn(SodiumMusic music, double seconds);
void SodiumFadeMusicOut(SodiumMusic music, double seconds);
/* fades from out while fading in to, seconds 0 stops from and plays to */
void SodiumCrossfadeMusic(SodiumMusic from, SodiumMusic to, double seconds);
int SodiumIsMusicPlaying(SodiumMusic music);

/* streamed one-shot sounds, each handle can overlap on several voices */
SodiumStreamSound SodiumLoadStreamSound(const char* fileName);
/* active voices keep the old file, the handle and its settings stay */
int SodiumReloadStreamSound(SodiumStreamSound sound, const char* fileName);
void SodiumUnloadStreamSound(SodiumStreamSound sound);
void SodiumPlayStreamSound(SodiumStreamSound sound);
void SodiumStopStreamSound(SodiumStreamSound sound);
void SodiumSetStreamSoundVolume(SodiumStreamSound sound, float volume);
void SodiumSetStreamSoundPan(SodiumStreamSound sound, float pan);
void SodiumSetStreamSoundFilter(SodiumStreamSound sound, float cutoffHz);
void SodiumSetStreamSoundPosition(SodiumStreamSound sound, float x, float y, float maxDistance);
int SodiumIsStreamSoundPlaying(SodiumStreamSound sound);
/* voices report time per active playback, index is below the count */
void SodiumFadeStreamSoundIn(SodiumStreamSound sound, double seconds);
void SodiumFadeStreamSoundOut(SodiumStreamSound sound, double seconds);
/* fades from out while fading in to, seconds 0 stops from and plays to */
void SodiumCrossfadeStreamSound(SodiumStreamSound from, SodiumStreamSound to, double seconds);
double SodiumGetStreamSoundTime(SodiumStreamSound sound);
double SodiumGetStreamSoundTimeLength(SodiumStreamSound sound);
int SodiumGetStreamSoundVoiceCount(SodiumStreamSound sound);
double SodiumGetStreamSoundVoiceTime(SodiumStreamSound sound, int index);

typedef struct SodiumAudioAssetManager SodiumAudioAssetManager;
SodiumAudioAssetManager* SodiumCreateAudioAssetManager(void);
void SodiumDestroyAudioAssetManager(SodiumAudioAssetManager* manager);
SodiumSound SodiumGetSoundAsset(SodiumAudioAssetManager* manager, const char* fileName);
SodiumMusic SodiumGetMusicAsset(SodiumAudioAssetManager* manager, const char* fileName);
SodiumStreamSound SodiumGetStreamSoundAsset(SodiumAudioAssetManager* manager,
                                            const char* fileName);
int SodiumReleaseSoundAsset(SodiumAudioAssetManager* manager, const char* fileName);
int SodiumReleaseMusicAsset(SodiumAudioAssetManager* manager, const char* fileName);
int SodiumReleaseStreamSoundAsset(SodiumAudioAssetManager* manager, const char* fileName);
int SodiumReloadAudioAssets(SodiumAudioAssetManager* manager);
int SodiumUpdateAudioAssets(SodiumAudioAssetManager* manager);

#ifdef __cplusplus
}
#endif

#endif
