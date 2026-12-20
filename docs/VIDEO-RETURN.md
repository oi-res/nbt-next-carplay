# Hidden video input and early camera/PDC return

This document describes the `pause-v1` video gate and the `preopen-v2` / `preopen-v3` return path. The daemon identifies itself as `preopen-v3`; the plugin build identifier is `preopen-v2-2026.12.19` and includes `guard-v2`.

## Scope and safety invariants

The changes apply to the hardware H.264 path. The software decoder path is unchanged.

1. While CarPlay is hidden, the daemon stops writing incoming H.264 packets to the decoder FIFO and clears its queued packets.
2. On every return, the daemon asks the adapter for a key frame (command 12). It drops non-IDR packets until an IDR frame arrives and retries the request once per second while waiting.
3. Camera and PDC transitions still close the NVIDIA video stream, as in the original decoder. A stream must not be kept across a camera or PDC transition.
4. An early return request is a level signal in `/dev/shmem/cpd-preopen`, written directly as one byte (`0` or `1`). No temporary file or `rename()` is used for this signal.
5. Early recreation starts only with a live phone session, an active early-return request and the required WAL interface. Losing the session, opening PDC again, pressing MENU or losing the return request cancels it.
6. During `PREOPEN`, the daemon keeps WAL window 1024 invisible. If `setViewport` and `resetViewport` are available, it also clips the viewport to 1x1 so a decoder-side `setVisible(1)` cannot expose a full-screen frame.
7. The normal viewport is restored before the final show, on cancellation and when the control thread exits. Without the required WAL calls, the viewport mask is not attempted.
8. If the hold page does not return within 15 seconds, early recreation is cancelled and the daemon returns to the ordinary hidden state.

The ordinary iDrive menu path is unchanged: it does not keep the NVIDIA stream alive.

## Signal flow

```text
Camera/PDC visible
    -> plugin hides CarPlay and writes cpd-preopen = 0
    -> daemon pauses H.264 input
    -> original decoder closes the NVIDIA stream

Camera/PDC switches off and a return is wanted
    -> plugin writes cpd-preopen = 1
    -> daemon enters PREOPEN and allows hidden stream recreation
    -> adapter is asked for IDR; non-IDR packets are dropped
    -> WAL window stays invisible; viewport remains masked when supported

The hold page receives focus and the first IDR has settled
    -> daemon restores the viewport
    -> WAL window is shown
    -> plugin removes cpd-preopen
```

If the HMI does not take the return request, the existing repeated-return and MENU fallback remains in place.

## Why stream retention was rejected

The experimental `stream-keep-v1` and `idle-keep-v2` variants kept the NVIDIA stream alive while CarPlay was hidden. On the tested head unit, returning from the rear camera later produced `VideoDecode failed 0x80110053`, WAL stream failures and an NBT restart. Pausing the H.264 input did not make stream retention across the camera safe. Those variants are not part of this source tree.

## Validation

Host tests cover:

- 28 video-gate checks, including repeated hiding, queue clearing, IDR detection and both Annex B start-code forms;
- 30 PREOPEN policy checks, including cancellation, missing WAL support, session loss, the boot gate, viewport masking and restoration;
- the existing daemon tests;
- the existing HMI/plugin scenarios, including direct one-byte PREOPEN signalling without a temporary rename file;
- the complete `guard-v2` suite.

The on-car check was performed on a BMW X6 F16 2016 with an original NBT-B069, QNX 6.5.0 x86 and a Carlinkit CPC200-CCPA adapter. The tested configuration used `cpd.preopen-v3`, the `preopen-v2` plugin and the original `nbt_decoder`.

Observed result:

- camera -> CarPlay and PDC -> CarPlay returned without the intermediate iDrive/CarPlay flash;
- ordinary iDrive menus behaved as before;
- no NBT restart, black screen, hang or video error occurred;
- the decoder log reported `0 while hidden` and `0 errors`;
- the final state was `boots=0`, `cpd-boots=0`, `decoder.stale=0`, `state=running`.

This is evidence for one tested configuration, not a compatibility guarantee for other head units or software levels.

## Known limit

A brief flash can still occur in the opposite direction, **CarPlay -> PDC**. That transition was deliberately left unchanged. Do not modify it in the same change as the verified return path.

## Diagnostic markers

Useful daemon events in `/dev/shmem/cpd.log`:

- `video input paused` / `video input resumed`;
- `key frame asked` / `key frame received, video gate open`;
- `picture preopen, WAL window held invisible`;
- `preopen viewport masked to 1x1` / `preopen viewport restored`;
- `preopen timed out without the hold page, returning to hidden`.

Useful plugin events in `/dev/shmem/cpd-plugin.log`:

- `preopen requested` / `preopen cancelled`;
- `preopen open failed`, `preopen write failed`, `preopen close failed`.

The original hardware decoder remains required. Do not stop `nbt_decoder` manually and do not replace it with an experimental stream-retention binary when installing this change.
