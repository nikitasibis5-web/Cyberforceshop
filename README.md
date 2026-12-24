# Novosibirsk Open World

An Unreal Engine 5 C++ open-world project aiming to recreate Novosibirsk as a playable city.

## Current foundation

- UE 5.6 C++ project structure.
- Third-person character with camera lag, walking, sprinting and jumping.
- A reproducible procedural city block-out: ground, street grid and randomized building volumes.
- The city generator is spawned automatically when the game starts.
- Deterministic layout using a seed, so the block-out is reproducible.

## Open the project

1. Install Unreal Engine 5.6 through the Epic Games Launcher.
2. Clone this repository.
3. Right-click `NovosibirskOpenWorld.uproject` and generate project files (Windows).
4. Open the project in Unreal Editor and allow the C++ modules to compile.
5. Create or open a level, add a PlayerStart, and press Play. The initial city block-out is generated automatically.

## Controls

- WASD: move
- Mouse: look
- Space: jump
- Left Shift: sprint

## Roadmap

1. Playable city block-out and world streaming boundaries.
2. Import real Novosibirsk street/building data with attribution and source tracking.
3. Enterable buildings with reusable interior kits.
4. Vehicle framework using Chaos Vehicles.
5. Traffic, pedestrians, police, missions, save/load and world events.

## Important scope note

This repository is the initial source foundation, not a finished GTA-scale game. The procedural buildings are placeholder volumes, not surveyed real buildings or furnished interiors. Accurate city geometry and interiors will be added in later milestones. The project has not yet been compiled or run in an Unreal Engine installation.
