# HopeYouRise application composition

HopeYouRise composes the standalone HYR runtime with Reaper-owned game policy.

- `../../hyr/` — independently buildable HYR engine runtime.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- Native C17 libraries `reaper_hope_you_rise_combat` and `reaper_hope_you_rise_presentation` provide tested policy and presentation adapters.

Duck supplies host capabilities and user-space session services. No game application or engine code is executed inside the Duck kernel.
