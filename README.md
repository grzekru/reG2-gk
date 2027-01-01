# reG2-gk

A Linux-focused fork of [reG2](https://github.com/reG2-project/reG2) with four headline features for single-player campaigns.

- **[Tilt camera](#tilt-camera)** — Press `V` to follow your car or character from behind. Adjust the angle as you play.
- **[Full English dubbing](#full-english-dubbing)** — Hear 1,251 lines across Downtown, Residential and Industrial, with a distinct voice for every gang boss.
- **[GPS navigation](#gps-navigation)** — Follow street arrows by car or on foot, including routes over ramps and rooftop jumps.
- **[Missions menu](#missions-menu-and-challenges)** — Start or replay gang jobs and hunt for hidden Wang Cars, GTA2 tokens and Kill Frenzies.

Built and tested on Linux x86-64. [Features](#features-and-changes) · [Screenshots](#screenshots) · [Build and run](#build-and-run-on-linux-x86-64)

## Features and changes

### Tilt camera

Press `V` to switch between the new **Tilt** view (called **Chase** in the English menu) and your last overhead mode. The camera follows your turns and stays behind the car when you reverse. At speed it pulls back to show more road. The angle stays fixed under bridges and beside buildings, so a roof can briefly hide your character.

Open **Options → Camera** to choose **Original**, **Centred**, **Locked** or **Chase**. The game remembers your mode, tilt and separate zoom levels for walking and driving.

| Control | Action |
| --- | --- |
| `V` | Switch between Chase and the last overhead mode |
| `[` / `]` | Decrease or increase tilt by 1° in Chase, from 0° to 45° with a default of 32° |
| `-` / `=` | Zoom out or in for your current travel mode |
| Left / Right on foot | Strafe when both Chase and Mouse Turn are active. Add forward or back to move diagonally |

**Camera → On Foot → Mouse Turn** lets you steer by moving the mouse horizontally. With Mouse Turn off, Classic controls keep left and right for turning even in Chase. Overhead views retain the usual movement controls. **Turn Speed** ranges from 25% to 200% and defaults to 100%. Neither setting changes vehicle steering or turret controls. With Twin Stick, aiming independently pauses camera rotation.

[See Tilt in the Residential District](#screenshots)

### Full English dubbing

Every single-player mission features English voice acting generated with ElevenLabs v4. Gang bosses call in jobs, react to arrests and comment on your performance. Subtitles follow the dialogue, including when you replay a message.

- **1,251 lines of dialogue** across [Downtown](voices/wil/en/) (390), [Residential](voices/ste/en/) (338) and [Industrial](voices/bil/en/) (523).
- **Offline playback** works out of the box on Linux. The build copies the [voice packs](docs/voice-packs.md) beside the executable.
- **Options → Sound → Dubbing** adjusts voice volume independently. Music and effects fade to 20% during speech, then return to their previous levels. Set Dubbing to 0 for subtitles only.
- **Uninterrupted mission endings** let you hear the last line in Downtown while the pink exit marker stays visible.

### Missions menu and challenges

- **Esc → Missions** lets you start a gang phone job from your current location in single player. The menu lists unfinished jobs first, completed jobs second and hunts last. Choose **Available** to advance the campaign or **Replay Completed** to revisit a job. The game restores your campaign when a replay ends. To leave early, choose **Esc → Return to Campaign**.
- **Esc → Missions → Collect GTA2 Tokens** selects the missing token with the shortest complete GPS route in the current district. After a pickup or a reroute, one background search compares routes for your current travel mode. Only one search runs at a time. The previous route stays visible until the blue arrow and GPS switch together. If no complete route exists, the hunt shows a partial route to a nearby token. Choose **Stop Token Hunt** or place a manual waypoint to stop tracking. Each district has 50 tokens. A brief notification shows your district total after every pickup.
- **Esc → Missions → Find Wang Cars** guides you to the eight hidden cars in Residential. Enter the marked car to collect it. GPS picks the next car by route distance. Each car is saved separately. Collected cars stay gone when you reload. After all eight pickups, the dealership permanently unlocks eight reward vehicles. Empty spaces refill with the original cars and weapons once out of view. Loading your save also restores the lineup. Search for `wang cars` or `wong cars` on the map to see the remaining cars. After completing the collection, the Cars layer shows all eight numbered reward bays. Select a bay to route GPS to its parking space. Choose **Stop Wang Cars Hunt** or place a manual waypoint to stop tracking.
- **Collection autosaves** save your district progress after the 50th GTA2 token or the eighth Wang car, even with no hunt active. With **Autosave** enabled, wait for the saving indicator while on solid ground or stopped in a car.
- **Esc → Missions → Kill Frenzy Hunt** guides you to the nearest available skull or challenge vehicle. The arrow pauses during the challenge and moves on after a win. Each district has 20 challenges. Failed attempts respawn during the hunt, even with **Frenzy Respawn** off. Leave the area to let a vehicle return. Earlier failures already locked in a save stay unavailable. Choose **Stop Frenzy Hunt**, start the token hunt or set a waypoint to stop tracking.
- **No Respect Required** under **Options → Game → Difficulty** lets you accept gang phone jobs at any respect level in single player. It defaults to on. Gang attitudes, respect scores and mission order still apply.
- **Options → Display → Mission Hints** shows a coloured mission title and the current objective in small text in the bottom-right corner. Some steps include an extra instruction, such as when to sound the horn or which guards to shoot. Vehicle objectives can show the model name, gang colours and roof emblem. Hints are on by default.
- **Mission retry** fixes a pause menu crash that could occur before the first frame after reloading a checkpoint.

### Map and display

- **F3** starts and stops an MP4 recording with game audio on desktop builds. Each rendered frame is recorded at the game’s render resolution with its actual timing (variable frame rate). Install FFmpeg with libx264 on your PATH. A red camera appears while recording. The game shows the file path after saving to the game folder’s `recordings/` directory. Leaving the game or resizing the window ends the recording.
- **F8** toggles the free camera in single player. Fly with WASD or the arrow keys relative to the view. Use E/Q or the mouse wheel to change altitude and hold Shift for faster travel. Move the mouse or use J/L to turn and I/K to tilt from straight down to the horizon. Use +/− to zoom independently of altitude. Home resets rotation, tilt and zoom in place. The game keeps running. Ambient pedestrians and traffic spawn around the street you are looking at, within the usual population limits. Press F8 again to return to your player and the previous camera mode.
- **Options → Tweaks → Car Alarm +1 Star** adds one wanted star when you trigger a car alarm, up to the current limit. Off by default.
- **Options → Tweaks → 6 Wanted Stars** allows up to six wanted stars on every single-player map. It starts off, keeping each map’s original limit.
- **Options → Display → Debug** shows your X, Y and Z coordinates and live counts of pedestrians, cars and their sum. Counts include off-screen objects and parked cars, excluding players, vehicle occupants and trains. Debug starts off.
- **Waypoints** work with the mouse or keyboard. Press **M** to open the city map. Click a location or move the crosshair and press **Enter**. Select the same waypoint again to clear it. Without a waypoint, GPS follows the first active mission target.
- **City map search** opens with **M → F**. Type a name such as `rocket launcher`, `tank` or `frenzy`. Press **Enter** to finish typing. Hover over a marker to see its name and level, then click to route to that exact location. Click again to clear the waypoint.
- **Map filters** work in unexplored areas too. Click a row or press **1–7** to toggle uncollected tokens, weapons, power-ups, Kill Frenzy skulls and vehicles, parked cars, services or phones. **0** clears the search and shows all categories outside text entry. **Tab** switches between filters and the legend. A small skull marks vehicles that start a Kill Frenzy.
- Map icons appear from the start, including in unexplored areas. The city map shows fixed parking spots and pickup generators even while a vehicle or pickup is away. Other pickups appear while present. Selecting a marker ends an active token or frenzy hunt.
- **Vehicle spawns** mark fixed parking spots for police cars, ambulances, fire trucks and tanks on the city map and minimap. Zoom in to separate nearby vehicles of the same type. The markers stay in place when a vehicle leaves.
- **Options → Display → Car Names** lets you hide the banner that appears when entering a vehicle. Radio station names and mission hints stay visible.
- **Options → Display → Location Names** controls the street and district banner at the top of the screen. Turn it off to hide the banner while keeping mission messages and map labels.

### GPS navigation

- **GPS MAP** draws the route on the minimap and city map. All three GPS switches start on. Enable the minimap under **Options → Display** to see it alongside the street arrows.
- **GPS STREET** draws translucent arrows directly on the ground. All three GPS switches work independently under **Options → Display**.
- **GPS DISTANCE** shows the remaining route length in small text in the bottom-right corner. It counts map blocks along the route, including turns, jumps and elevation changes.
- **Route colours** distinguish road driving (turquoise) from off-road driving and walking (yellow). A second orange chevron marks a jump. The walking section remains visible while you drive. GPS switches to walking mode when you get out.
- **Driving directions** follow traffic arrows. You can cross opposing lanes to turn around. Driving off road costs eight times as much per block as driving on a road, with no extra charge for changing surfaces. Each turn adds one block to the routing cost.
- **Remote control** centres the map and starts driving directions at the vehicle you control, including the RC taxi in Taxi Traitor Test! GPS returns to your character when remote control ends.
- **Vehicle drops** can shorten a detour from a roof or bridge. GPS adds no penalty for dropping to a lower level. It checks the landing area for obstacles, traffic direction and room to drive straight before turning. There is no height limit for cars. Approach the edge slowly, as landing distance depends on speed.
- **Walking routes** allow diagonal steps across open ground and wide ramps. Each jump adds one block to the routing cost. Neither jump nor turn costs increase the distance shown on the HUD. For a rooftop jump, take off at the front of the double arrow. At some corners the arrow sits off centre to help you clear a wall.
- **Rail crossings** on foot can span up to four consecutive track tiles. GPS looks for a straight crossing with clear ground on both sides. Keep moving across the rails. Stopping on live rails can still electrocute you, and trains still pose a danger.
- **Car jumps** can shorten a drive even when a continuous road route exists. GPS uses the length of the run-up and flight without adding a penalty for the number of jumps or the landing lane. GPS can prompt you to get a fast car, mark a run-up and count successive jumps. Selected routes also cover angled landings and tokens caught in midair.
- **Ledge drops** let you take short downhill routes on foot. Double red arrows warn of a two-level drop that may cost health. GPS reserves 32 HP per two-level drop and requires at least 1 HP left after all drops on the route.
- **Xenoton walkway** fixes the “Impossible Badge” bug in Residential by adding the two missing walkway tiles between the rooftops. You can now reach the token on foot. The original map file stays unchanged.
- **Bridges and ramps** use the map's elevation data. A click on empty map space targets the highest surface at that location. Selecting a marker uses its own height. Mission targets use their own elevation. GPS updates the route when gates open or close. **GPS: PARTIAL ROUTE** means the arrows stop short of the requested destination or level. The distance then refers to the displayed route.
- **Background routing** uses a single worker for waypoints, mission targets, Kill Frenzies, tokens and Wang Cars. The previous route stays visible while GPS recalculates.
- **Route tracking** follows your progress in adjacent lanes. With the same destination and travel mode, GPS recalculates when you stray five blocks from the remaining route.

### Controls and defaults

- **Camera zoom** in single player works on foot and in vehicles. Press **+** (or **=**) to zoom in and **−** to zoom out. The numeric keypad works too. Camera Zoom (on foot) and Car Zoom (in vehicles) are saved independently. Both range from −15 to +5. Zero restores the standard scale. Zooming out raises the camera while keeping the original field of view. Speed can still pull the camera back while driving. Custom bindings take priority.
- **New installations** start in English with Enhanced graphics, a 120 FPS limit, VSync off and the day-night cycle. Autosave, job retries and frenzy respawns are enabled. Car and location banners start hidden.
- **Classic controls** start with Mouse Turn enabled. Select **Options → Controls → Twin Stick** and disable Mouse Turn for mouse aiming. The camera starts overhead with zoom at −5 on foot and in vehicles.
- **Sound** starts at 88 of 127 for effects and music, and 127 for dubbing.
- **Existing settings** are preserved when you update the game.

## Screenshots

Select a screenshot to open it at full size.

**Tilt camera at 38° approaching a footbridge in Residential**

<a href="docs/images/gk/tilt.png"><img src="docs/images/gk/tilt.png" alt="Chase view behind a sports car approaching a pedestrian bridge beside the water in Residential" width="100%"></a>

**City map**

<a href="docs/images/gk/city-map.png"><img src="docs/images/gk/city-map.png" alt="GPS route through Downtown" width="100%"></a>

**Map filters**

<a href="docs/images/gk/map-icons.png"><img src="docs/images/gk/map-icons.png" alt="Pickup and vehicle markers with category filters" width="100%"></a>

**Search**

<a href="docs/images/gk/map-search.png"><img src="docs/images/gk/map-search.png" alt="City map with markers filtered by name" width="100%"></a>

**Vehicle spawns**

<a href="docs/images/gk/vehicles.png"><img src="docs/images/gk/vehicles.png" alt="Fixed spawn locations for emergency vehicles and tanks" width="100%"></a>

**Driving over Funabashi Bridge**

<a href="docs/images/gk/bridge.png"><img src="docs/images/gk/bridge.png" alt="Turquoise arrows on the bridge deck" width="100%"></a>

**Walking in Downtown**

<a href="docs/images/gk/footpath.png"><img src="docs/images/gk/footpath.png" alt="Yellow pavement arrows and the matching minimap route" width="100%"></a>

**Diagonal walking**

<a href="docs/images/gk/diagonal.png"><img src="docs/images/gk/diagonal.png" alt="Diagonal arrows across open ground" width="100%"></a>

**Rooftop jumps**

<a href="docs/images/gk/jump.png"><img src="docs/images/gk/jump.png" alt="Double arrows at the takeoff point" width="100%"></a>

**Car jumps**

<a href="docs/images/gk/car-jump.png"><img src="docs/images/gk/car-jump.png" alt="A driving route across a gap" width="100%"></a>

**Ledge drops**

<a href="docs/images/gk/drop.png"><img src="docs/images/gk/drop.png" alt="A pedestrian descent to a lower level" width="100%"></a>

**Xenoton walkway**

<a href="docs/images/gk/xenoton.png"><img src="docs/images/gk/xenoton.png" alt="Two added tiles between the rooftops" width="100%"></a>

**Distance and token progress**

<a href="docs/images/gk/distance.png"><img src="docs/images/gk/distance.png" alt="GPS distance and token pickup counter" width="100%"></a>

**Available missions**

<a href="docs/images/gk/missions.png"><img src="docs/images/gk/missions.png" alt="Downtown phone jobs and token hunt" width="100%"></a>

**Mission replay**

<a href="docs/images/gk/replay.png"><img src="docs/images/gk/replay.png" alt="Completed jobs grouped by gang" width="100%"></a>

**Mission hints**

<a href="docs/images/gk/mission-hints.png"><img src="docs/images/gk/mission-hints.png" alt="Cop Car Crush! with the current objective and vehicle" width="100%"></a>

**Kill Frenzy Hunt**

<a href="docs/images/gk/frenzy.png"><img src="docs/images/gk/frenzy.png" alt="Guidance to a Kill Frenzy challenge" width="100%"></a>

**Display options**

<a href="docs/images/gk/settings.png"><img src="docs/images/gk/settings.png" alt="GPS Map, GPS Street and GPS Distance switches" width="100%"></a>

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

Run the camera projection, routing, background token search and mission hint tests with a C++17 compiler.

```sh
c++ -std=c++17 port/tests/chase_view.cpp -o build_linux/test-chase
./build_linux/test-chase
c++ -std=c++17 port/tests/gps.cpp -o build_linux/test-gps
./build_linux/test-gps
c++ -std=c++17 -pthread port/tests/token_gps.cpp -o build_linux/test-token-gps
./build_linux/test-token-gps
c++ -std=c++17 port/tests/mission_hints.cpp -o build_linux/test-hints
./build_linux/test-hints
```

Based on [reG2 0.10.1](https://github.com/reG2-project/reG2/commit/486d1a4e873ebf49690ac65ba759cf874f39b658).
