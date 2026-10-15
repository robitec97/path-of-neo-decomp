// AudioManBackViews.h - what the audio manager's back-end classes (the
// AudioMan*Back.cpp files) use of CAudioManBack (AudioManBack.h; its file,
// 0x000D8EB4-0x000DD4B4, is reconstructed separately): the class, its
// singleton's create() (emitted in CAudioManPerformanceBack's range), and the
// ids of the packets the back end sends to the front end.
#pragma once
#include "NoisePilot3/unknown/AudioManBack.h"

template <> BOOL CSingleton<CAudioManBack>::create();   // 0x000DF1CD
PON_REF(0x000DF1CD, &CSingleton<CAudioManBack>::create);   // (AudioManPerformanceBack.cpp)
PON_REF(0x000DC658, &CAudioManBack::update);

// The back end's packets to the front end (CCourier::TYPE_NOTIFY = 3), by id
// (names descriptive, from the senders).
enum {
    NP3_NOTIFY_WAVE_LOADED = 1,          // front handle, handle, channel count
    NP3_NOTIFY_WAVE_FAILED = 2,          // front handle
    NP3_NOTIFY_PLAYSTATE_PLAYING = 3,    // front handle, index
    NP3_NOTIFY_PLAYSTATE_STOPPED = 4,    // front handle
    NP3_NOTIFY_PLAYSTATE_FAILED = 5,     // front handle
    NP3_NOTIFY_PLAYSTATE_LOOPED = 6,     // front handle
    NP3_NOTIFY_ENQUEUE_FAILED = 7,       // front handle
    NP3_NOTIFY_PLAYING_QUEUED = 8,       // front handle
    NP3_NOTIFY_DEQUEUED = 9,             // front handle
    NP3_NOTIFY_MEMORY = 10,              // the bank's memory total
};
