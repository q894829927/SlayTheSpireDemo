# Independent network movement demo

Scope and acceptance: `docs/NetMovementDemo.md`. This is a separately authorized
real-time multiplayer domain. CharacterMovement owns movement and prediction;
CombatComponent owns server-authoritative attacks, action identity and hits.
Do not route this domain through card or platform gameplay.

Use SavedMove flags for movement intent. Extra serialized move data requires an
actual movement simulation input that existing CMC data cannot reconstruct.
Combat requests and attack identity belong to combat. The first version uses
server-confirmed attacks, not predicted combat or GAS.

Animation and HUD observe gameplay. Montage root motion feeds CMC; hit authority
stays on the server. All action exits release restrictions without forcing a
falling character into Walking. Scope assets and input to the dedicated map.
Root validation and commit policies apply.
