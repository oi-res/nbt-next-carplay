# Plugin lifecycle journal and restart guards

The plugin has two independent guards. The menu guard applies only to a build that has not completed one stable HMI session. The daemon guard counts only HMI sessions in which a phone session actually appeared.

## Build proof and the menu guard

The current build identifier is `preopen-v2-2026.12.19`.

- On every create the plugin reads `boots` and the `proven` marker.
- If the marker contains another build identifier or is absent, the plugin increments `boots`. At `boots >= 3`, plugin creation is refused and the CarPlay menu stays unavailable, as in the original guard.
- After 45 seconds of an HMI session, the plugin writes its build identifier to `proven` and resets `boots` to zero.
- Once the current build is proven, later short HMI sessions do not increment `boots` and cannot disable the menu through this guard.
- A different build identifier must complete its own proof interval.

The marker is specific to the plugin build behavior. Changing the identifier is required when a later plugin build must go through the proof interval again.

## Phone-session guard for `cpd`

- The plugin reads `cpd-boots` before launching `cpd`.
- At `cpd-boots >= 3`, only the daemon launch is skipped for that HMI session. The plugin and its menu remain available. The counter is immediately reset to zero so the next HMI session can try again.
- `/dev/shmem/cpd-live` increments `cpd-boots` only on its first appearance in an HMI session. An HMI session without a phone does not arm this guard.
- The 180-second stability interval starts only after the 45-second build-proof interval. If the phone appears later, the interval starts at that later appearance.
- The phone must remain present for the stability interval. If it disappears, the interval restarts at the next appearance without counting the HMI session again.
- A completed stability interval resets `cpd-boots` to zero.

## Lifecycle protection

Each create receives a lifecycle ticket. Destroying the plugin invalidates that ticket. A detached monitor from an old HMI session checks the ticket before writing markers or counters, so it cannot prove an old build or clear counters belonging to a later session.

State updates use a temporary file followed by `rename`. The temporary names are `<state>.tmp`.

## State files

All three files are in `/var/opt/hmi/data/rw/Plugins/NbtCarPlay/`.

| File | Contents | Reset condition |
|---|---|---|
| `boots` | Short HMI starts of an unproven build | 45 seconds of an HMI session |
| `proven` | Build identifier that completed the proof interval | Replace it only when a new build must be checked again |
| `cpd-boots` | HMI sessions with a phone, at most one count per HMI session | 180 stable seconds with the phone, or immediately after a one-session daemon refusal |

Do not routinely delete these files. They are diagnostic state, not installation flags. Capture them before a manual reset or rollback.

## Persistent journal

Lifecycle events are appended to `/var/carplay.log` with the prefix `journal-v2`:

```
journal-v2 rtc=<real time> mono=<monotonic time> pid=<pid> event=<event> value=<value>
```

Useful events include:

- `create entered`, `previous start count`, `build already proven`;
- `start count written`, `start refused by menu protection`;
- `version marked proven`, `proven build: menu protection bypassed`;
- `cpd launch requested`, `cpd previous restart count`, `cpd started from the plugin, pid`;
- `cpd phone session start counted`, `cpd start refused by restart guard`;
- `cpd stable timer started`, `cpd restart counter cleared`;
- `destroy entered`, `destroy completed`.

After a normal start with a phone, inspect the journal and all three state files before drawing conclusions about a missing menu or a missing daemon.

## Tests

`plugin/test/guard_harness.cpp` runs the real plugin source against a fake HMI framework. It covers:

- three short unproven starts and the menu refusal;
- proof after the stable interval and safe short starts after `proven`;
- a build identifier change;
- HMI sessions without a phone;
- three phone-bearing HMI sessions, the one-session daemon refusal and automatic rearming;
- the 180-second stability reset;
- a phone appearing after the build-proof interval;
- invalidation of an old monitor by `destroy()`.

Run the complete suite with:

```
./build.sh test
```

Only the guard test executable is compiled with `NBT_GUARD_TEST`, which shortens the 45/180-second intervals to 2/3 seconds. Production builds always use 45/180 seconds.

For a host where the real `/var` or `/dev/shmem` is not writable, redirect only the generated test sources:

```
mkdir -p /tmp/nbt-test-var /tmp/nbt-test-shmem
NBT_TEST_VAR=/tmp/nbt-test-var NBT_TEST_SHMEM=/tmp/nbt-test-shmem ./build.sh test
```

The QNX build continues to use `/var` and `/dev/shmem` unchanged.
