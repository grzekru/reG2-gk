# reG2-gk

A fork of [reG2](https://github.com/reG2-project/reG2) developed with **Linux** in mind.
Hear 1,251 lines of English dialogue across Downtown, Residential and Industrial. Plan routes on foot or by car, including rooftop jumps and safe drops. Start or replay missions from the pause menu, get short hints during jobs, and track missing GTA2 tokens and Kill Frenzy challenges across all three districts.

Built and tested on Linux x86-64. [Features](#features-and-changes) · [Screenshots](#screenshots) · [Build and run](#build-and-run-on-linux-x86-64)

## Features and changes

### Missions and challenges

- **Esc → Missions** lets you start a gang phone job from your current location in single player. The menu lists unfinished jobs first, completed jobs second and hunts last. Choose **Available** to advance the campaign or **Replay Completed** to revisit a job. The game restores your campaign when a replay ends. To leave early, choose **Esc → Return to Campaign**.
- **Esc → Missions → Collect GTA2 Tokens** selects the missing token with the shortest complete GPS route in the current district. After a pickup or a reroute, one background search compares routes for your current travel mode. Only one search runs at a time. The previous route stays visible until the blue arrow and GPS switch together. If no complete route exists, the hunt shows a partial route to a nearby token. Choose **Stop Token Hunt** or place a manual waypoint to stop tracking. Each district has 50 tokens. A brief notification shows your district total after every pickup.
- **Esc → Missions → Find Wang Cars** guides you to the eight hidden cars in Residential. Enter the marked car to collect it. GPS picks the next car by route distance. Each car is saved separately. Collected cars stay gone when you reload. After all eight pickups, the dealership permanently unlocks eight reward vehicles. Empty spaces refill with the original cars and weapons once out of view. Loading your save also restores the lineup. Search for `wang cars` or `wong cars` on the map to see the remaining cars. After completing the collection, the Cars layer shows all eight numbered reward bays. Select a bay to route GPS to its parking space. Choose **Stop Wang Cars Hunt** or place a manual waypoint to stop tracking.
- **Collection autosaves** save your district progress after the 50th GTA2 token or the eighth Wang car, even with no hunt active. With **Autosave** enabled, wait for the saving indicator while on solid ground or stopped in a car.
- **Esc → Missions → Kill Frenzy Hunt** guides you to the nearest available skull or challenge vehicle. The arrow pauses during the challenge and moves on after a win. Each district has 20 challenges. Failed attempts respawn during the hunt, even with **Frenzy Respawn** off. Leave the area to let a vehicle return. Earlier failures already locked in a save stay unavailable. Choose **Stop Frenzy Hunt**, start the token hunt or set a waypoint to stop tracking.
- **No Respect Required** under **Options → Game → Difficulty** lets you accept gang phone jobs at any respect level in single player. It defaults to on. Gang attitudes, respect scores and mission order still apply.
- **English dialogue** includes 1,251 lines recorded with ElevenLabs v4 across all three districts. Gang bosses have distinct voices, and subtitles follow the audio during calls, mission dialogue and replays. The Linux build copies the [recordings](voices/) beside the executable for offline playback. See [voice packs](docs/voice-packs.md) for installation and verification.
- **Downtown exit** keeps the pink marker visible without interrupting mission dialogue with the exit reminder.
- **Options → Sound → Dubbing** controls dialogue volume independently from sound effects and music. The default is 10 out of 10. During spoken lines, all other game audio fades to 20% of its usual level and returns smoothly when the line ends. Set Dubbing to 0 to keep the original subtitles and leave background audio unchanged.
- **Options → Display → Mission Hints** shows a coloured mission title and the current objective in small text in the bottom-right corner. Some steps include an extra instruction, such as when to sound the horn or which guards to shoot. Vehicle objectives can show the model name, gang colours and roof emblem. Hints are on by default.
- **Mission retry** fixes a pause menu crash that could occur before the first frame after reloading a checkpoint.

### Map and display

- **Waypoints** work with the mouse or keyboard. Press **M** to open the city map. Click a location or move the crosshair and press **Enter**. Select the same waypoint again to clear it. Without a waypoint, GPS follows the first active mission target.
- **City map search** opens with **M → F**. Type a name such as `rocket launcher`, `tank` or `frenzy`. Press **Enter** to finish typing. Hover over a marker to see its name and level, then click to route to that exact location. Click again to clear the waypoint.
- **Map filters** work in unexplored areas too. Click a row or press **1–7** to toggle uncollected tokens, weapons, power-ups, Kill Frenzy skulls and vehicles, parked cars, services or phones. **0** clears the search and shows all categories outside text entry. **Tab** switches between filters and the legend. A small skull marks vehicles that start a Kill Frenzy.
- Map icons appear from the start, including in unexplored areas. The city map shows fixed parking spots and pickup generators even while a vehicle or pickup is away. Other pickups appear while present. Selecting a marker ends an active token or frenzy hunt.
- **Vehicle spawns** mark fixed parking spots for police cars, ambulances, fire trucks and tanks on the city map and minimap. Zoom in to separate nearby vehicles of the same type. The markers stay in place when a vehicle leaves.
- **Options → Display → Car Names** lets you hide the banner that appears when entering a vehicle. Radio station names and mission hints stay visible.
- **Options → Display → Location Names** controls the street and district banner at the top of the screen. Turn it off to hide the banner while keeping mission messages and map labels.

### GPS navigation

- **GPS MAP** draws the route on the minimap and city map. The minimap and all three GPS switches start on.
- **GPS STREET** draws translucent arrows directly on the ground. All three GPS switches work independently under **Options → Display**.
- **GPS DISTANCE** shows the remaining route length in small text in the bottom-right corner. It counts map blocks along the route, including turns, jumps and elevation changes.
- **Route colours** distinguish road driving (turquoise) from off-road driving and walking (yellow). A second orange chevron marks a jump. The walking section remains visible while you drive. GPS switches to walking mode when you get out.
- **Driving directions** follow traffic arrows. You can cross opposing lanes to turn around. Driving off road costs eight times as much per block as driving on a road, with no extra charge for changing surfaces.
- **Remote control** centres the map and starts driving directions at the vehicle you control, including the RC taxi in Taxi Traitor Test! GPS returns to your character when remote control ends.
- **Vehicle drops** can shorten a detour from a roof or bridge. GPS adds no penalty for dropping to a lower level. It checks the landing area for obstacles, traffic direction and room to drive straight before turning. There is no height limit for cars. Approach the edge slowly, as landing distance depends on speed.
- **Walking routes** take the shortest survivable path, including diagonal steps across open ground and wide ramps. For a rooftop jump, take off at the front of the double arrow. At some corners the arrow sits off centre to help you clear a wall.
- **Car jumps** can shorten a drive even when a continuous road route exists. GPS uses the length of the run-up and flight without adding a penalty for the number of jumps or the landing lane. GPS can prompt you to get a fast car, mark a run-up and count successive jumps. Selected routes also cover angled landings and tokens caught in midair.
- **Ledge drops** let you take short downhill routes on foot. Double red arrows warn of a two-level drop that may cost health. GPS reserves 32 HP per two-level drop and requires at least 1 HP left after all drops on the route.
- **Xenoton walkway** fixes the “Impossible Badge” bug in Residential by adding the two missing walkway tiles between the rooftops. You can now reach the token on foot. The original map file stays unchanged.
- **Bridges and ramps** use the map's elevation data. A click on empty map space targets the highest surface at that location. Selecting a marker uses its own height. Mission targets use their own elevation. GPS updates the route when gates open or close. **GPS: PARTIAL ROUTE** means the arrows stop short of the requested destination or level. The distance then refers to the displayed route.
- **Background routing** uses a single worker for waypoints, mission targets, Kill Frenzies, tokens and Wang Cars. The previous route stays visible while GPS recalculates.
- **Route tracking** follows your progress in adjacent lanes. With the same destination and travel mode, GPS recalculates when you stray five blocks from the remaining route.

### Controls and defaults

- **Classic controls** are the default in both Classic and Enhanced. Mouse aiming starts off. Select **Options → Controls → Twin Stick** to enable it.
- **Existing settings** are preserved when you update the game.

## Screenshots

Select a screenshot to open it at full size.

| City map | Map filters |
| :---: | :---: |
| [![GPS route through Downtown](docs/images/gk/city-map.png)](docs/images/gk/city-map.png) | [![Pickup and vehicle markers with category filters](docs/images/gk/map-icons.png)](docs/images/gk/map-icons.png) |

| Search | Vehicle spawns |
| :---: | :---: |
| [![City map with markers filtered by name](docs/images/gk/map-search.png)](docs/images/gk/map-search.png) | [![Fixed spawn locations for emergency vehicles and tanks](docs/images/gk/vehicles.png)](docs/images/gk/vehicles.png) |

| Driving over Funabashi Bridge | Walking in Downtown |
| :---: | :---: |
| [![Turquoise arrows on the bridge deck](docs/images/gk/bridge.png)](docs/images/gk/bridge.png) | [![Yellow pavement arrows and the matching minimap route](docs/images/gk/footpath.png)](docs/images/gk/footpath.png) |

| Diagonal walking | Rooftop jumps |
| :---: | :---: |
| [![Diagonal arrows across open ground](docs/images/gk/diagonal.png)](docs/images/gk/diagonal.png) | [![Double arrows at the takeoff point](docs/images/gk/jump.png)](docs/images/gk/jump.png) |

| Car jumps | Ledge drops |
| :---: | :---: |
| [![A driving route across a gap](docs/images/gk/car-jump.png)](docs/images/gk/car-jump.png) | [![A pedestrian descent to a lower level](docs/images/gk/drop.png)](docs/images/gk/drop.png) |

| Xenoton walkway | Distance and token progress |
| :---: | :---: |
| [![Two added tiles between the rooftops](docs/images/gk/xenoton.png)](docs/images/gk/xenoton.png) | [![GPS distance and token pickup counter](docs/images/gk/distance.png)](docs/images/gk/distance.png) |

| Available missions | Mission replay |
| :---: | :---: |
| [![Downtown phone jobs and token hunt](docs/images/gk/missions.png)](docs/images/gk/missions.png) | [![Completed jobs grouped by gang](docs/images/gk/replay.png)](docs/images/gk/replay.png) |

| Mission hints | Kill Frenzy Hunt |
| :---: | :---: |
| [![Cop Car Crush! with the current objective and vehicle](docs/images/gk/mission-hints.png)](docs/images/gk/mission-hints.png) | [![Guidance to a Kill Frenzy challenge](docs/images/gk/frenzy.png)](docs/images/gk/frenzy.png) |

**Display options**

[![GPS Map, GPS Street and GPS Distance switches](docs/images/gk/settings.png)](docs/images/gk/settings.png)

## Build and run on Linux x86-64

Use your own GTA2 PC game data.
To play with these changes, build this fork with Clang, LLD, CMake, Ninja, SDL 3.4, OpenGL headers, libarchive and unshield.
See the [port build notes](port/README.md#setup-libraries) for dependency details.

```sh
git clone https://github.com/grzekru/reG2-gk.git
cd reG2-gk
cmake -S port -B build_linux -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/port/toolchain-linux64-clang.cmake" \
  -DCMAKE_BUILD_TYPE=Release -DGTA2_UPDATE_CHECK=OFF
cmake --build build_linux --target gta2
GTA2_DIR="/path/to/GTA2" ./build_linux/reg2
```

Set `GTA2_DIR` to the folder containing `data/`.

## Tests and route coverage

The [GPS audit](docs/gps-audit.csv) lists 773 targets across the three districts. Each search starts at the district spawn on foot with 100 HP. A route counts as complete when it reaches the target tile within 0.51 blocks of the target height. The planner found 147 of 150 tokens and 598 of 623 other destinations in the initial map state. **Gate** marks 12 more routes found in a separate simulation with gates open, including two tokens. Game scripts control whether those gates open. **Partial** marks 16 unresolved routes, including one token. These results test pathfinding. Only selected jumps were driven or walked in the engine.

Run the routing, background token search and mission hint tests with a C++17 compiler.

```sh
c++ -std=c++17 port/tests/gps.cpp -o build_linux/test-gps
./build_linux/test-gps
c++ -std=c++17 -pthread port/tests/token_gps.cpp -o build_linux/test-token-gps
./build_linux/test-token-gps
c++ -std=c++17 port/tests/mission_hints.cpp -o build_linux/test-hints
./build_linux/test-hints
```

Based on [reG2 0.10.1](https://github.com/reG2-project/reG2/commit/486d1a4e873ebf49690ac65ba759cf874f39b658).
