#ifndef HYR_AUDIO_COMPAT_H
#define HYR_AUDIO_COMPAT_H

/*
 * Compatibility include retained for existing source trees.
 *
 * The supported runtime is HyrAudioEngine in audio.h. The former
 * HyrAudioMixer/PCM16 declarations never had a matching implementation;
 * keeping them here would advertise linkable symbols that do not exist.
 */
#include "hyr/audio.h"

#endif
