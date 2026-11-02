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
- P1 is the validated movement laboratory. Dash/double-jump toggles remain
  lab-only controls; formal exploration unlocks belong to P3. The user authorized
  the 3C-A melee initiative on 2026-11-02; its scoped contract and acceptance live
  in `docs/Metroidvania3CImplementation.md`. Left mouse now requests native melee.
  This does not authorize the rest of P2 or exploration/save progression.
- Keep the existing runtime module and dependencies. Use the platform map's
  GameMode override; do not change existing maps, default entry points or input
  mappings owned by other modes.
