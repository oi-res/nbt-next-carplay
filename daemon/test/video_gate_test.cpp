#include <stdio.h>
#include <string.h>
#include "../video_gate.h"

static int g_fail = 0;
static void check(int ok, const char *what){
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if(!ok) g_fail++;
}

static int idr(const unsigned char *p, int n){
    return video_annexb_has_idr(p, n);
}

int main(){
    volatile int paused = 1, wait_key = 0;
    check(!video_gate_accept(1, paused, &wait_key, 0), "initially paused: non-key frame rejected");
    check(!video_gate_accept(1, paused, &wait_key, 1), "initially paused: even a key frame is not written while hidden");
    check(video_gate_accept(0, 1, 0, 0), "software path bypasses the gate and never dereferences its state");

    unsigned head = 17, tail = 29;
    volatile int depth = 12;
    video_queue_clear(&head, tail, &depth);
    check(head == 29 && tail == 29 && depth == 0, "queue clear advances head to tail and resets depth");

    check(video_gate_transition(1, &paused, &wait_key, 1) == 1 && !paused && wait_key,
          "show: unpauses, requests one key frame and asks the dongle");
    check(!video_gate_accept(1, paused, &wait_key, 0) && wait_key,
          "return: P/B frames before IDR are rejected and waiting continues");
    check(video_gate_accept(1, paused, &wait_key, 1) && !wait_key,
          "return: first IDR is accepted and ends key-frame waiting");
    check(video_gate_accept(1, paused, &wait_key, 0) && !wait_key,
          "return: following non-key frames are accepted");
    check(video_gate_transition(1, &paused, &wait_key, 1) == 0,
          "already visible: no duplicate transition or forced resync");

    check(video_gate_transition(1, &paused, &wait_key, 0) == 0 && paused && !wait_key,
          "second hide: immediate pause and key-wait reset");
    head = 31; tail = 38; depth = 7;
    video_queue_clear(&head, tail, &depth);
    check(head == 38 && depth == 0 && !video_gate_accept(1, paused, &wait_key, 0),
          "second hide: queued packets are discarded and new input is rejected");
    check(video_gate_transition(1, &paused, &wait_key, 1) == 1 &&
          !video_gate_accept(1, paused, &wait_key, 0) &&
          video_gate_accept(1, paused, &wait_key, 1),
          "second return: the same non-key-then-IDR sequence works");

    paused = 0; wait_key = 1;
    check(!video_gate_retry(1, paused, wait_key, 1999, 1000, 1000), "key retry: not before one second");
    check(video_gate_retry(1, paused, wait_key, 2000, 1000, 1000), "key retry: fires at one second");
    check(!video_gate_retry(1, 1, wait_key, 5000, 1000, 1000), "key retry: never while hidden");
    check(!video_gate_retry(1, paused, 0, 5000, 1000, 1000), "key retry: stops after IDR");
    check(!video_gate_retry(0, paused, wait_key, 5000, 1000, 1000), "key retry: software path unaffected");

    static const unsigned char idr3[] = { 0x00,0x00,0x01,0x65,0x11,0x22 };
    static const unsigned char idr4[] = { 0x00,0x00,0x00,0x01,0x65,0x11,0x22 };
    static const unsigned char sps_idr[] = { 0x00,0x00,0x00,0x01,0x67,0x42,
                                             0x00,0x00,0x01,0x68,0xce,
                                             0x00,0x00,0x01,0x05,0x88 };
    static const unsigned char pframe[] = { 0x00,0x00,0x00,0x01,0x61,0x00,0x00,0x01,0x41 };
    static const unsigned char no_start[] = { 0x12,0x00,0x65,0x00,0x01,0x65 };
    static const unsigned char trailing[] = { 0x00,0x00,0x01 };
    static const unsigned char forbidden[] = { 0x00,0x00,0x01,0x85 };
    static const unsigned char ref_idc[] = { 0x00,0x00,0x01,0x65 };
    check(idr(idr3, sizeof idr3), "Annex B: three-byte start code plus IDR");
    check(idr(idr4, sizeof idr4), "Annex B: four-byte start code plus IDR");
    check(idr(sps_idr, sizeof sps_idr), "Annex B: IDR found after SPS/PPS and mixed start codes");
    check(!idr(pframe, sizeof pframe), "Annex B: non-IDR slices do not open the gate");
    check(!idr(no_start, sizeof no_start), "Annex B: 0x65 without a start code is not IDR");
    check(!idr(trailing, sizeof trailing) && !idr(0, 0), "Annex B: truncated and empty input are safe");
    check(!idr(forbidden, sizeof forbidden), "Annex B: malformed NAL with forbidden bit set is rejected");
    check(idr(ref_idc, sizeof ref_idc), "Annex B: nal_ref_idc bits do not hide an IDR");

    paused = 1; wait_key = 1;
    check(video_gate_transition(0, &paused, &wait_key, 1) == 0 && paused && wait_key,
          "software transition leaves all hardware-only state untouched");

    printf(g_fail ? "video_gate: %d failed\n" : "video_gate: all passed (28 checks)\n", g_fail);
    return g_fail ? 1 : 0;
}
