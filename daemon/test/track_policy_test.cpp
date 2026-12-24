#include <stdio.h>
#include "../track_policy.h"

static int failures = 0;
static void check(int condition, const char *what){
    if(condition) printf("ok   %s\n", what);
    else { printf("FAIL %s\n", what); failures++; }
}

int main(){
    check(mfl_track_zone(0x7e) == 1, "one down is next");
    check(mfl_track_zone(0x7d) == 1, "multiple down remains next");
    check(mfl_track_zone(0x7f) == 0, "0x7f is neutral");
    check(mfl_track_zone(0x80) == -1, "one up is previous");
    check(mfl_track_zone(0x81) == -1, "multiple up remains previous");
    check(mfl_track_zone(0xff) == -1, "raw 0xff keeps the previous direction until the startup baseline filter");

    unsigned char last = 0;
    check(panel_track_edge(0x02, &last) == 1, "panel next press");
    check(panel_track_edge(0x02, &last) == 0, "duplicate panel next is ignored");
    check(panel_track_edge(0x00, &last) == 0, "panel release does nothing");
    check(panel_track_edge(0x01, &last) == -1, "panel previous press");
    check(panel_track_edge(0x01, &last) == 0, "duplicate panel previous is ignored");
    check(panel_track_edge(0x00, &last) == 0, "second panel release does nothing");
    check(panel_track_edge(0x02, &last) == 1, "panel next works again after release");
    check(panel_track_edge(0x7f, &last) == 0, "unknown panel state is ignored");

    if(failures){ printf("track_policy: %d failures\n", failures); return 1; }
    printf("track_policy: all passed (14 checks)\n");
    return 0;
}
