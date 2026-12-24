#ifndef NBT_TRACK_POLICY_H
#define NBT_TRACK_POLICY_H

/* Steering wheel: 0x7e down/next, 0x80 up/previous, 0x7f neutral. */
static inline int mfl_track_zone(unsigned char value){
    if(value <= 0x7e) return 1;
    if(value >= 0x80) return -1;
    return 0;
}

/* Radio panel C07: +1 next, -1 previous, 0 release/duplicate/other. */
static inline int panel_track_edge(unsigned char key, unsigned char *last){
    const unsigned char before = *last;
    *last = key;
    if(key == before) return 0;
    if(key == 0x02) return 1;
    if(key == 0x01) return -1;
    return 0;
}

#endif
