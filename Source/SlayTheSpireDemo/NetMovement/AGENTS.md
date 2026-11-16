# Independent network movement demo

Scope and acceptance: `docs/NetMovementDemo.md`. The user narrowed this demo to
character movement and network prediction on 2026-11-16. CharacterMovement owns
movement and prediction. Do not add attacks, damage, health or hit reactions to
this demo. Do not route it through card or platform gameplay.

Use SavedMove flags for movement intent. Extra serialized move data requires an
actual movement simulation input that existing CMC data cannot reconstruct.
Simulated proxies consume replicated movement mode, crouch state and velocity;
never apply owner-input entry/exit decisions to their empty local intent.

Animation and HUD observe movement. Preserve actual grounded/falling state when
leaving a custom mode. Scope assets and input to the dedicated map. Sliding uses
the complete FootOut animations retargeted to the owned Manny skeleton; the user
explicitly requested no frame cropping. Ctrl starts a slide from rest, walking
or sprinting; it must not fall back to stationary crouching. A held input must
not repeatedly apply the entry impulse. Validate actual animation and capsule
displacement in PIE; numeric/replication checks alone do not establish visual quality.
Root validation and commit policies apply.

FootOut retargeting must preserve the scaled target's horizontal foot positions;
copy only source foot height in Blend to Source. Validate entire clips, including
the Loop tail and seam, rather than relying on the short gameplay slide alone.
