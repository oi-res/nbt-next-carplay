#ifndef NBT_PREOPEN_POLICY_H
#define NBT_PREOPEN_POLICY_H

/* Camera/PDC return policy. The decoder's hidden file is removed only in
 * PREOPEN/SHOWN; PREOPEN additionally requires the caller to hold WAL window
 * 1024 invisible. request is the plugin's level signal, not a one-shot event. */
enum NbtPreopenState {
    NBT_PREOPEN_HIDDEN = 0,
    NBT_PREOPEN_OPENING = 1,
    NBT_PREOPEN_SHOWN = 2
};

static inline int nbt_preopen_next(int state, int want, int live, int open_gate,
                                   int request, int ready, int wal_ready){
    if(!live || !open_gate) return NBT_PREOPEN_HIDDEN;
    if(want){
        if(state == NBT_PREOPEN_OPENING && !ready) return NBT_PREOPEN_OPENING;
        return NBT_PREOPEN_SHOWN;
    }
    if(state == NBT_PREOPEN_SHOWN) return NBT_PREOPEN_HIDDEN;
    if(state == NBT_PREOPEN_OPENING)
        return request ? NBT_PREOPEN_OPENING : NBT_PREOPEN_HIDDEN;
    if(request && wal_ready) return NBT_PREOPEN_OPENING;
    return NBT_PREOPEN_HIDDEN;
}

static inline int nbt_preopen_input_active(int state){
    return state != NBT_PREOPEN_HIDDEN;
}

static inline int nbt_preopen_mask_supported(int wal_ready, int set_ready, int reset_ready){
    return wal_ready && set_ready && reset_ready;
}

static inline int nbt_preopen_mask_refresh(int state, long elapsed_ms){
    return state == NBT_PREOPEN_OPENING && elapsed_ms >= 20;
}

static inline unsigned nbt_preopen_poll_us(int state){
    return state == NBT_PREOPEN_OPENING ? 2000u : 50000u;
}

#endif
