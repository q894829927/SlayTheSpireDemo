# Independent network movement demo

Scope and acceptance: `docs/NetMovementDemo.md`. The user narrowed this demo to
character movement and network prediction on 2026-11-16. CharacterMovement owns
movement and prediction. Do not add attacks, damage, health or hit reactions to
this demo. Do not route it through card or platform gameplay.

Use SavedMove flags for movement intent. Extra serialized move data requires an
actual movement simulation input that existing CMC data cannot reconstruct.

Animation and HUD observe movement. Preserve actual grounded/falling state when
leaving a custom mode. Scope assets and input to the dedicated map. The current
fixed slide pose has not passed the user's animation acceptance; do not report
movement/replication tests as completion of its animation or feel.
Root validation and commit policies apply.
