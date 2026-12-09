# Martial Guardian scoring API v1

## Purpose

The Martial Guardian module provides deterministic, pure scoring functions for martial-arts fantasy and Wuxia game systems. It does not execute combat actions, control devices, or predict real-world fighting outcomes.

Every profile function accepts eight integer training metrics in this exact order:

1. `stance`
2. `balance`
3. `timing`
4. `control`
5. `awareness`
6. `mobility`
7. `weapon_skill`
8. `discipline`

Each metric must be an integer from 0 through 100. Each function returns a weighted integer score from 0 through 100. A value of `-1` means an input is outside the supported range or a weighted profile is malformed.

The calculation is a weighted sum divided by 100 using integer floor division. The profiles are deterministic design presets, not claims about the effectiveness of any real martial art.

## Reaper API

Import the module from a Reaper source file:

```reaper
import "../stdlib/martial_guardian.rpr" as martial

make score := martial["guardian_score"](90, 80, 70, 60, 50, 40, 30, 20)
emit score
```

The module exports the generic `martial_guardian_weighted_score` function and these twenty profile functions:

| Function | Profile focus |
|---|---|
| `guardian_score` | Martial Arts Fantasy, Wushu |
| `watchman_score` | Chinese Heroic Fantasy, Gongfu |
| `lookout_score` | Chinese Martial Arts Fiction, Chinese Martial Arts |
| `sentry_score` | Wushu Fantasy, Chinese Boxing |
| `guard_score` | Jianghu Fiction, Shaolin Kung Fu |
| `protector_score` | Eastern Martial Arts |
| `shou_score` | Oriental Fantasy, Combat Arts |
| `warden_score` | Swordplay Fantasy, Fighting Arts |
| `custodian_score` | Kung Fu Fantasy, Traditional Wushu |
| `defender_score` | Chinese Swordplay, Chinese Fighting |
| `overseer_score` | Ancient Chinese Fantasy, Martial Discipline |
| `vigil_score` | Wuxia, Hand-to-Hand Combat |
| `watcher_score` | Xianxia, Unarmed Combat |
| `patrol_score` | Wuxia Fiction, Combat Training |
| `gatekeeper_score` | Martial Hero Fiction, Self-Defense Arts |
| `shouwangzhe_score` | Chinese Action Fantasy, Eastern Martial Arts |
| `safeguard_score` | Epic Swordsmanship, Shaolin Fighting |
| `monitor_score` | Eastern Swordplay, Chinese Combat Arts |
| `observer_score` | Historical Martial Arts Fantasy, Ancient Martial Arts |
| `shouwei_score` | Mythic Martial Arts Fiction, Martial Traditions |

The ASCII identifiers `shou`, `shouwangzhe` and `shouwei` represent the three Chinese profile names from the requested catalogue while keeping canonical Reaper source identifiers portable.

## Native C17 companion API

`include/reaper/martial_guardian.h` exposes the same twenty profile presets for C17 hosts. The C function returns an explicit status code and writes the score only after successful validation. Invalid pointers and profile IDs are rejected; metric values above 100 return `REAPER_MARTIAL_GUARDIAN_METRIC_OUT_OF_RANGE`.

The C17 API is a host-side companion. It is not an implicit FFI binding to the Reaper module. The Reaper source is independently compiled through the native AOT path by the regression test; the generated executable does not embed or require the Python reference runtime.

## Verification

The conformance suite checks all twenty expected scores through the Reaper tree-walk runtime, the Reaper VM, and a native AOT executable. The C17 test checks all twenty profile rows, zero and maximum boundaries, invalid profile IDs, null arguments, and unchanged output on failure.
