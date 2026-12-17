#ifndef PORT_AUDIO_H
#define PORT_AUDIO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint32_t dspTasksBooted;
  uint32_t dspInitialised;
  uint32_t dspYields;
  uint64_t dspInstructions;
  uint32_t aiBlocks;
  uint32_t aiBlocksDropped;
  uint32_t aiNonSilentBlocks;
  uint32_t aiUnderruns;
  uint32_t outShortTimes;
  uint32_t outShortBytes;
  uint32_t frozenQuietBytes;

  uint64_t aiHandlerNs;
  uint64_t dspNs;
  uint32_t reserveMs;
  uint32_t reserveGrown;
  uint32_t longestWaitMs;
  uint32_t cardLateTimes;
  uint32_t cardLongestMs;
} PortAudioStats;

void PortAudio_GetStats(PortAudioStats* out);

int PortAudio_QueuedMs(void);

uint32_t PortAudio_TroubleCount(void);
uint32_t PortAudio_TroubleMs10(void);

void PortAudio_PrepareDevice(void);

void PortAudio_SetFastForward(int factor);
void PortAudio_SetSlowMotion(float speed);

void PortAudio_SetVolume(float gain);

void PortAudio_PlayOverlay(const int16_t* stereo, size_t frames, float gain);
void PortAudio_StopOverlay(void);
int PortAudio_OutRate(void);

void PortAudio_SetPeakLimiter(int on);

void PortAudio_SetPaused(bool paused);

void PortAudio_SetFrozen(bool frozen);

int PortDsp_UseCoefDump(const uint8_t* bytes, size_t size);

typedef struct {
  void* chip;
  void* first;
  void* current;
  bool interruptQueued;
  uint32_t booted, initialised, yields;
} PortDspState;
bool PortDsp_StateSave(PortDspState* out);
void PortDsp_StateLoad(const PortDspState* in);
void PortDsp_StateFree(PortDspState* state);

#ifdef __cplusplus
}
#endif

#endif
