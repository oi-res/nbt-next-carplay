#ifndef CALLGAIN_H
#define CALLGAIN_H

#include <stdlib.h>

#define CALLGAIN_MIN 1.0f
#define CALLGAIN_MAX 4.0f

struct CallGain {
    float gain;
    unsigned stream;
    int active;
};

enum {
    CALLGAIN_EVENT_NONE = 0,
    CALLGAIN_EVENT_START = 1,
    CALLGAIN_EVENT_STOP = -1
};

static inline float callgain_clamp(float gain){
    if(!(gain >= CALLGAIN_MIN)) gain = CALLGAIN_MIN;
    if(gain > CALLGAIN_MAX) gain = CALLGAIN_MAX;
    return gain;
}

static inline void callgain_init(CallGain *c, float gain){
    c->gain = callgain_clamp(gain);
    c->stream = 0;
    c->active = 0;
}

static inline void callgain_set(CallGain *c, float gain){
    c->gain = callgain_clamp(gain);
}

static inline void callgain_reset(CallGain *c){
    c->stream = 0;
    c->active = 0;
}

/* Dongle audio command 4 starts a call, 5 ends it. AutoKit-8914 can send
 * both music and calls on stream 1, so the stream number alone must never
 * be treated as proof that PCM is speech. */
static inline int callgain_command(CallGain *c, unsigned stream, unsigned command){
    if(command == 4){
        c->stream = stream;
        c->active = 1;
        return CALLGAIN_EVENT_START;
    }
    if(command == 5 && c->active && c->stream == stream){
        callgain_reset(c);
        return CALLGAIN_EVENT_STOP;
    }
    return CALLGAIN_EVENT_NONE;
}

/* The car trace showed call PCM as decodeType 5 (16 kHz mono), followed by
 * music as decodeType 2 (44.1 kHz stereo) on the same stream 1. Restrict the
 * boost to that observed telephony format and to the active call window. */
static inline int callgain_wants(const CallGain *c, unsigned stream, unsigned decodeType, int channels){
    return c->active && c->stream == stream && c->gain > 1.0f && decodeType == 5 && channels == 1;
}

static inline short callgain_sample(short sample, float gain){
    const float v = sample * gain;
    return v > 32767.0f ? (short)32767 : v < -32768.0f ? (short)-32768 : (short)v;
}

static inline void callgain_apply(CallGain *c, unsigned stream, unsigned decodeType, int channels, short *pcm, int samples){
    if(!callgain_wants(c, stream, decodeType, channels)) return;
    for(int i = 0; i < samples; i++) pcm[i] = callgain_sample(pcm[i], c->gain);
}

/* Accept a plain decimal value with optional whitespace; reject partial
 * parses, NaN/infinity and values outside the safe supported range. */
static inline int callgain_parse(const char *text, float *gain){
    if(!text || !*text) return 0;
    char *end = 0;
    const double value = strtod(text, &end);
    if(end == text) return 0;
    while(*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') end++;
    if(*end || !(value >= CALLGAIN_MIN && value <= CALLGAIN_MAX)) return 0;
    *gain = value;
    return 1;
}

#endif
