# Rift Warden Reaper application boundary

Reaper owns semantic input admission and deterministic game policy. DAK owns surface, input provider and process/session effects. The Reaper application module does not open a device, window, file or GPU queue.

The host receives normalized five-field input tuples and a fixed 60 Hz profile. The module rejects unknown actions, non-monotonic sequence numbers, tick regression, undeclared capabilities, excessive event batches and invalid render descriptors. Host code must repeat handle, lifecycle, generation and capability checks.

The DAK-side game source uses the same action identifiers: 0 idle, 1 tether, 2 phase shift, 3 parry and 4 Pulse Vault. Reaction time is populated only for phase shift/parry.