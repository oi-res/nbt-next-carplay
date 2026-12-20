#include <stdio.h>
#include "../preopen_policy.h"

static int g_fail = 0;
static void check(int ok, const char *what){
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if(!ok) g_fail++;
}

int main(){
    int s = NBT_PREOPEN_HIDDEN;
    check(nbt_preopen_next(s, 0, 1, 1, 0, 0, 1) == NBT_PREOPEN_HIDDEN,
          "ordinary iDrive page stays hidden without an early request");
    s = nbt_preopen_next(s, 1, 1, 1, 0, 0, 1);
    check(s == NBT_PREOPEN_SHOWN, "ordinary menu return keeps the original direct show");
    s = nbt_preopen_next(s, 0, 1, 1, 0, 0, 1);
    check(s == NBT_PREOPEN_HIDDEN, "ordinary menu exit returns directly to hidden");

    check(nbt_preopen_next(NBT_PREOPEN_HIDDEN, 0, 1, 1, 1, 0, 0) == NBT_PREOPEN_HIDDEN,
          "early request is refused without a WAL visibility handle");
    check(nbt_preopen_next(NBT_PREOPEN_HIDDEN, 0, 0, 1, 1, 0, 1) == NBT_PREOPEN_HIDDEN,
          "early request is refused without a phone session");
    check(nbt_preopen_next(NBT_PREOPEN_HIDDEN, 0, 1, 0, 1, 0, 1) == NBT_PREOPEN_HIDDEN,
          "early request is refused during the boot show gate");

    s = nbt_preopen_next(NBT_PREOPEN_HIDDEN, 0, 1, 1, 1, 0, 1);
    check(s == NBT_PREOPEN_OPENING, "camera/PDC off starts hidden recreation");
    check(nbt_preopen_next(s, 0, 1, 1, 1, 0, 1) == NBT_PREOPEN_OPENING,
          "repeated request does not restart recreation");
    check(nbt_preopen_next(s, 0, 1, 1, 0, 0, 1) == NBT_PREOPEN_HIDDEN,
          "PDC on, MENU or another cancellation closes recreation again");
    check(nbt_preopen_next(s, 0, 0, 1, 1, 0, 1) == NBT_PREOPEN_HIDDEN,
          "phone session loss cancels recreation");
    check(nbt_preopen_next(s, 0, 1, 0, 1, 0, 1) == NBT_PREOPEN_HIDDEN,
          "boot gate cancellation closes recreation");

    check(nbt_preopen_next(s, 1, 1, 1, 1, 0, 1) == NBT_PREOPEN_OPENING,
          "hold focus alone does not expose an unready preopen window");
    check(nbt_preopen_next(s, 1, 1, 1, 1, 1, 1) == NBT_PREOPEN_SHOWN,
          "hold focus plus IDR/settle readiness exposes the preopened window");
    check(nbt_preopen_next(s, 1, 1, 1, 0, 1, 1) == NBT_PREOPEN_SHOWN,
          "normal focus wins even if the early request was cancelled");
    check(nbt_preopen_next(NBT_PREOPEN_HIDDEN, 1, 1, 1, 1, 0, 1) == NBT_PREOPEN_SHOWN,
          "normal focus from hidden never waits for preopen readiness");
    check(nbt_preopen_next(s, 0, 0, 1, 1, 1, 1) == NBT_PREOPEN_HIDDEN,
          "session loss has priority over a stale focus request");
    check(nbt_preopen_next(s, 0, 1, 0, 1, 1, 1) == NBT_PREOPEN_HIDDEN,
          "boot gate has priority over a stale focus request");

    s = NBT_PREOPEN_SHOWN;
    check(nbt_preopen_next(s, 1, 1, 1, 0, 0, 1) == NBT_PREOPEN_SHOWN,
          "shown state does not depend on continued readiness");
    check(nbt_preopen_next(s, 0, 1, 1, 0, 0, 1) == NBT_PREOPEN_HIDDEN,
          "leaving the hold page after preopen hides normally");

    check(nbt_preopen_input_active(NBT_PREOPEN_HIDDEN) == 0,
          "hidden state pauses H.264 input");
    check(nbt_preopen_input_active(NBT_PREOPEN_OPENING) == 1,
          "preopen resumes H.264 input for recreation");
    check(nbt_preopen_input_active(NBT_PREOPEN_SHOWN) == 1,
          "shown state keeps H.264 input active");

    check(nbt_preopen_mask_supported(1, 1, 1) == 1,
          "viewport mask needs WAL, setViewport and resetViewport: all present");
    check(nbt_preopen_mask_supported(0, 1, 1) == 0,
          "viewport mask refused without a WAL handle");
    check(nbt_preopen_mask_supported(1, 0, 1) == 0 &&
          nbt_preopen_mask_supported(1, 1, 0) == 0,
          "viewport mask refused without either viewport call");

    check(nbt_preopen_mask_refresh(NBT_PREOPEN_HIDDEN, 100) == 0,
          "viewport mask is not refreshed outside preopen");
    check(nbt_preopen_mask_refresh(NBT_PREOPEN_OPENING, 19) == 0 &&
          nbt_preopen_mask_refresh(NBT_PREOPEN_OPENING, 20) == 1,
          "viewport mask refresh uses the 20 ms boundary");
    check(nbt_preopen_mask_refresh(NBT_PREOPEN_SHOWN, 100) == 0,
          "viewport mask is not refreshed after the show");

    check(nbt_preopen_poll_us(NBT_PREOPEN_HIDDEN) == 50000,
          "ordinary hidden state keeps the original 50 ms polling");
    check(nbt_preopen_poll_us(NBT_PREOPEN_OPENING) == 2000,
          "preopen visibility is enforced every 2 ms");
    check(nbt_preopen_poll_us(NBT_PREOPEN_SHOWN) == 50000,
          "shown state returns to the original 50 ms polling");

    printf(g_fail ? "preopen_policy: %d failed\n" : "preopen_policy: all passed (30 checks)\n", g_fail);
    return g_fail ? 1 : 0;
}
