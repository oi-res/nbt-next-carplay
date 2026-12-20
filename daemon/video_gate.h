#ifndef NBT_VIDEO_GATE_H
#define NBT_VIDEO_GATE_H

/* The queue mutex must be held when changing paused/wait_key in cpd. */
static inline int video_gate_transition(int hw, volatile int *paused,
                                        volatile int *wait_key, int visible){
    if(!hw) return 0;
    if(!visible){
        *paused = 1;
        *wait_key = 0;
        return 0;
    }
    if(!*paused && !*wait_key) return 0;
    *wait_key = 1;
    *paused = 0;
    return 1;
}

static inline int video_gate_accept(int hw, int paused,
                                    volatile int *wait_key, int has_idr){
    if(!hw) return 1;
    if(paused) return 0;
    if(*wait_key){
        if(!has_idr) return 0;
        *wait_key = 0;
    }
    return 1;
}

static inline int video_gate_retry(int hw, int paused, int wait_key,
                                   long now_ms, long last_ask_ms,
                                   long interval_ms){
    return hw && !paused && wait_key && now_ms - last_ask_ms >= interval_ms;
}

static inline void video_queue_clear(unsigned *head, unsigned tail,
                                     volatile int *depth){
    *head = tail;
    *depth = 0;
}

static inline int video_annexb_has_idr(const unsigned char *data, int len){
    if(!data || len < 4) return 0;
    for(int i = 0; i + 3 < len; i++){
        if(data[i] != 0 || data[i + 1] != 0) continue;
        int start = 0;
        if(data[i + 2] == 1) start = 3;
        else if(i + 4 < len && data[i + 2] == 0 && data[i + 3] == 1) start = 4;
        if(start){
            const unsigned char nal = data[i + start];
            if(!(nal & 0x80) && (nal & 0x1f) == 5) return 1;
        }
    }
    return 0;
}

#endif
