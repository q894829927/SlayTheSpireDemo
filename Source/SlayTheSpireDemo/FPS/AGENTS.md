# Independent FPS gameplay

Applies to this subtree. Scope and acceptance: `docs/FPSFirstPlayable.md`.

This is the separately authorized real-time FPS domain. CharacterMovement owns
movement; FPS Gameplay owns weapon timing, ammo, reload and hits. It does not use
the card BattleActionQueue or platform combat types. Animation and HUD observe
Gameplay; animation callbacks cannot commit ammo or damage. Use simulation time,
not frame counts. Only the FPS map selects this mode and its input context.

Use copied Epic template assets under `/Game/SlayTheSpireDemo/FPS/`; do not edit
engine templates or other modes' meshes/skeletons. Root validation policy applies.
