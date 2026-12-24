# Novosibirsk Open World

An Unreal Engine 5 C++ open-world project aiming to recreate Novosibirsk as a playable city.

## Current foundation

- UE 5.6 C++ project structure.
- Third-person character with camera lag, walking, sprinting and jumping.
- Configurable procedural city block-out: ground, street grid and randomized building volumes.
- Deterministic city layout using a seed, so the block-out is reproducible.

## Open the project

1. Install Unreal Engine 5.6 through the Epic Games Launcher.
2. Clone this repository.
3. Right-click `NovosibirskOpenWorld.uproject` and generate project files (Windows).
4. Open the project in Unreal Editor and allow the C++ modules to compile.
5. Add an actor of class `NSCityGenerator` to an empty level to generate the first city block-out. Set the GameMode to `NSGameMode` and add a PlayerStart.

## Controls

- WASD: move
- Mouse: look
- Space: jump
- Left Shift: sprint

## Roadmap

1. Playable city block-out and streaming boundaries.
2. Real Novosibirsk street/building data import with attribution and source tracking.
3. Enterable buildings with reusable interior kits.
4. Vehicle framework using Chaos Vehicles.
5. Traffic, pedestrians, police, missions, save/load and world events.

## Important scope note

This repository is the initial source foundation, not a finished GTA-scale game. The procedural buildings are placeholder volumes, not surveyed real buildings or furnished interiors. Accurate city geometry and interiors will be added in later milestones.
