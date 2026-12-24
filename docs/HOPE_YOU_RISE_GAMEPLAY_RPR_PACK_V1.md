# HopeYouRise Gameplay RPR Pack v1

This addition composes new Reaper policy contracts with the existing HopeYouRise fighter core and presentation profile. The native C17 simulation, physics contact receipts, rendering and audio backends remain authoritative.

Included systems: bounded input history and motion recognition; cancel admission; damage proration; 60 Hz round transitions; semantic animation events; stage camera framing; offline replay event validation; fixed-step catch-up accounting; deterministic local AI decisions.

No network, matchmaking, online rollback, remote inference or server dependency is introduced. Animation metadata cannot create hitboxes or apply damage. Replay validation is not an authenticity or anti-cheat mechanism.

Run the regression source through the Reaper CLI and the test suite on both Tree-walk and VM engines.
