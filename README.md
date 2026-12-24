# Novosibirsk Open World

An Unreal Engine 5.6 C++ open-world project aiming to recreate Novosibirsk as a playable city.

## Current foundation

- UE 5.6 C++ project structure.
- Third-person character with camera lag, walking, sprinting and jumping.
- Reproducible procedural placeholder city when no map extract is installed.
- OpenStreetMap GeoJSON pipeline for real road geometry and building footprints.
- Runtime importer projects WGS84 coordinates into local Unreal coordinates, builds road surfaces and places building-volume proxies.
- Buildings use OSM height/level tags when available, with safe defaults otherwise.

## Import real Novosibirsk map data

1. Install Python 3.10+ (the downloader uses only the Python standard library).
2. From the repository root run:
   `python Tools/DownloadNovosibirskOSM.py`
3. The script downloads the central Novosibirsk extract and writes `Content/Data/Novosibirsk.geojson`.
4. Open `NovosibirskOpenWorld.uproject` in Unreal Engine 5.6, compile the C++ modules and press Play.
5. If the GeoJSON exists, the game loads the OSM road network and building footprints. Without it, the procedural placeholder city is used.

To request a different area, pass a bounding box in the order south, west, north, east:
`python Tools/DownloadNovosibirskOSM.py --bbox 54.96 82.85 55.10 83.02`

The default extract covers a substantial central-city area, not the entire Novosibirsk metropolitan area. Larger extracts can take longer and may be rate-limited by public Overpass servers.

## Controls

- WASD: move
- Mouse: look
- Space: jump
- Left Shift: sprint

## Roadmap

1. Expand OSM coverage to the complete city in manageable streamed tiles.
2. Replace rectangular building proxies with footprint-accurate meshes and detailed facades.
3. Add reusable enterable interiors, floors, stairs and elevators.
4. Add drivable vehicles with Chaos Vehicles, damage and traffic AI.
5. Add pedestrians, police, missions, save/load, weather and day/night systems.

## Data attribution and limitations

Map geometry is downloaded from OpenStreetMap. © OpenStreetMap contributors, available under the Open Database License (ODbL). Keep attribution with redistributed map extracts and review ODbL obligations before publishing a derivative database.

The first importer intentionally uses lightweight building-volume proxies based on OSM footprint bounds; it does not yet reproduce exact polygon outlines, facade details, private interiors or every building in the city. OSM completeness varies by area. The project has not yet been compiled or run in an Unreal Engine installation.
