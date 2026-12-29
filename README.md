# OPERATION: BODYCAM (Unreal Engine 5.5)

Bodycam tactical FPS in Unreal Engine 5.5.4. C++ game: wide-angle (110 FOV)
bodycam pawn with bob/sway/recoil, procedural abandoned-neighborhood level
(5 enterable houses, containers, wrecked cars, street cover), 9 enemy AI
(patrol/chase/strafe/burst fire), shooting with headshots, ammo/reload,
health, mission HUD (REC overlay, HP, ammo, kills, AREA CLEARED).

Controls: WASD move, mouse look, LMB fire, R reload, Space jump.

## Develop (Linux server)
UE 5.5.4 is installed on the GPU server at `/root/game-factory/unreal-engine`.
Build editor target:
`Engine/Build/BatchFiles/Linux/Build.sh OperationBodycamEditor Linux Development -Project=<path>/OperationBodycam.uproject`

## Windows build (GitHub Actions)
GitHub-hosted runners do not include Unreal Engine and Epic's EULA does not
permit redistributing/downloading the engine in CI without an Epic account,
so packaging runs on a **self-hosted Windows runner** with UE 5.5 + VS2022
C++ workload installed. See `.github/workflows/build-windows.yml` header for
runner registration and the `UE_ROOT` / `UE_SELF_HOSTED` repository variables.
On push to `main` it packages Win64 Shipping via UAT BuildCookRun and uploads
the `OPERATION_BODYCAM-Windows` artifact (double-click .exe inside).
