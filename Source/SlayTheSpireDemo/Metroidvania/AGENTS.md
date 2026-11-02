# Metroidvania Runtime Rules

Applies to `Source/SlayTheSpireDemo/Metroidvania/**`.

The dedicated contract is `docs/MetroidvaniaDesign.md`. The user adopted the
recommended real-time implementation on 2026-11-02 and requested P1 first.

- This is a separate single-player real-time Gameplay domain. CharacterMovement
  owns movement; the platform Gameplay objects own their authoritative state.
  Do not route movement through the card BattleActionQueue or BattleEvent system.
- Preserve the card domain's strict determinism. Platform movement uses elapsed
  simulation time, stable identity and explicit ordering where applicable, but
  does not promise exact cross-frame-rate or cross-machine replay. Validate
  traversal and ability rules at the specified frame rates instead.
- UI, camera, animation and cosmetics cannot own or delay Gameplay mutations.
- P1 is a movement laboratory. Dash/double-jump toggles are lab-only controls;
  formal exploration unlocks belong to P3. Attack is reserved for left mouse
  button and belongs to P2.
- Keep the existing runtime module and dependencies. Use the platform map's
  GameMode override; do not change existing maps, default entry points or input
  mappings owned by other modes.
