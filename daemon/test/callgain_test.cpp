#include <stdio.h>
#include "../callgain.h"

static int g_fail = 0;
static void check(int ok, const char *what){
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if(!ok) g_fail++;
}

int main(){
    CallGain c;
    callgain_init(&c, 1.0f);
    short pcm[4] = {1000, -1000, 0, 300};

    callgain_apply(&c, 2, pcm, 4);
    check(pcm[0] == 1000 && pcm[1] == -1000, "inactive call gain passes audio unchanged");

    callgain_set(&c, 2.0f);
    check(callgain_command(&c, 2, 4) == CALLGAIN_EVENT_START && c.active && c.stream == 2,
          "call start activates only its audio stream");
    callgain_apply(&c, 1, pcm, 4);
    check(pcm[0] == 1000 && pcm[1] == -1000, "music stream is never amplified");
    callgain_apply(&c, 3, pcm, 4);
    check(pcm[0] == 1000 && pcm[1] == -1000, "navigation or Siri on another stream is unchanged");
    callgain_apply(&c, 2, pcm, 4);
    check(pcm[0] == 2000 && pcm[1] == -2000 && pcm[2] == 0 && pcm[3] == 600,
          "active call PCM is amplified");

    short loud[2] = {30000, -30000};
    callgain_apply(&c, 2, loud, 2);
    check(loud[0] == 32767 && loud[1] == -32768, "amplified PCM saturates without overflow");

    check(callgain_command(&c, 3, 5) == CALLGAIN_EVENT_NONE && c.active,
          "stop from another stream does not end the call");
    check(callgain_command(&c, 2, 5) == CALLGAIN_EVENT_STOP && !c.active,
          "matching call stop disables amplification");
    pcm[0] = 1000; pcm[1] = -1000;
    callgain_apply(&c, 2, pcm, 4);
    check(pcm[0] == 1000 && pcm[1] == -1000, "audio returns to unity after the call");

    check(callgain_command(&c, 1, 4) == CALLGAIN_EVENT_NONE && !c.active,
          "call start on the music stream is ignored");

    callgain_command(&c, 2, 4);
    callgain_command(&c, 3, 4);
    check(c.active && c.stream == 3, "a newer call start moves the active stream");
    pcm[0] = 1000;
    callgain_apply(&c, 2, pcm, 1);
    check(pcm[0] == 1000, "previous call stream is no longer amplified");
    callgain_apply(&c, 3, pcm, 1);
    check(pcm[0] == 2000, "new call stream is amplified");

    callgain_reset(&c);
    check(!c.active && c.gain == 2.0f, "session reset preserves the configured gain");

    callgain_set(&c, 0.0f);
    check(c.gain == 1.0f, "gain below range is clamped to unity");
    callgain_set(&c, 99.0f);
    check(c.gain == 4.0f, "gain above range is clamped to four");
    float nan = 0.0f; nan = nan / nan;
    callgain_set(&c, nan);
    check(c.gain == 1.0f, "NaN gain is clamped to unity");

    float parsed = 0.0f;
    check(callgain_parse("2.5\n", &parsed) && parsed == 2.5f, "persistent decimal value parses");
    check(callgain_parse(" 1.5 ", &parsed) && parsed == 1.5f, "surrounding whitespace is accepted");
    check(!callgain_parse("0.5", &parsed), "gain below one is rejected");
    check(!callgain_parse("4.5", &parsed), "gain above four is rejected");
    check(!callgain_parse("nan", &parsed), "NaN setting is rejected");
    check(!callgain_parse("inf", &parsed), "infinite setting is rejected");
    check(!callgain_parse("2junk", &parsed), "partial setting is rejected");
    check(!callgain_parse("", &parsed), "empty setting is rejected");

    printf(g_fail ? "callgain: %d failed\n" : "callgain: all passed\n", g_fail);
    return g_fail ? 1 : 0;
}
