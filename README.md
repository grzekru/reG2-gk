# reG2-gk

A fork of [reG2](https://github.com/reG2-project/reG2) developed with **Linux** in mind.
Plan routes on foot or by car, including rooftop jumps and safe drops. Start or replay missions from the pause menu, get short hints during jobs, and track missing GTA2 tokens and Kill Frenzy challenges across all three districts.

Built and tested on Linux x86-64. [Build and run](#build-and-run-on-linux-x86-64)

Press **M** to open the city map. Click to set a waypoint, or move the crosshair and press **Enter**.
Select the waypoint again to clear it. Without a waypoint, GPS follows the first active mission target.

| Across the Funabashi bridge | On foot in Downtown |
| :---: | :---: |
| [![Translucent turquoise arrows on the bridge deck](docs/images/gk/bridge.png)](docs/images/gk/bridge.png) | [![Yellow arrows across the pavement and the matching minimap route](docs/images/gk/footpath.png)](docs/images/gk/footpath.png) |
| **City map** | **Options → Display** |
| [![A route through Downtown to a waypoint in the southwest](docs/images/gk/city-map.png)](docs/images/gk/city-map.png) | [![GPS Map, GPS Street and GPS Distance switches in the Display menu](docs/images/gk/settings.png)](docs/images/gk/settings.png) |
| **Token hunt and available missions** | **Completed missions** |
| [![Token hunt and available phone jobs in Downtown](docs/images/gk/missions.png)](docs/images/gk/missions.png) | [![Completed Downtown jobs grouped by gang](docs/images/gk/replay.png)](docs/images/gk/replay.png) |
| **Rooftop jumps** | **Route distance and token progress** |
| [![Double arrows mark the takeoff point](docs/images/gk/jump.png)](docs/images/gk/jump.png) | [![GPS distance in the bottom-right corner and a token pickup notice](docs/images/gk/distance.png)](docs/images/gk/distance.png) |

| **Mission hints** | **Kill Frenzy Hunt** |
| :---: | :---: |
| [![Cop Car Crush! with the current objective, vehicle and location above the GPS distance](docs/images/gk/mission-hints.png)](docs/images/gk/mission-hints.png) | [![Kill Frenzy Hunt](docs/images/gk/frenzy.png)](docs/images/gk/frenzy.png) |

### Missions and challenges

- **Esc → Missions** lets you start a gang phone job from your current location in single player. Choose **Available** jobs to advance the campaign or pick a job under **Replay Completed** to play it again. The game restores your campaign when a replay ends. To leave early, choose **Esc → Return to Campaign**.
- **Esc → Missions → Collect GTA2 Tokens** tracks the nearest missing token in the current district. The blue arrow and GPS stay on that token until you collect it, then switch to the next one. Choose **Stop Token Hunt** or place a manual waypoint to stop tracking. Each district has 50 tokens. A brief notification shows your district total after every pickup.
- **[Esc → Missions → Kill Frenzy Hunt](docs/images/gk/frenzy.png)** guides you to the nearest available skull or challenge vehicle. The arrow pauses during the challenge and moves on after a win. Each district has 20 challenges. Failed attempts respawn during the hunt, even with **Frenzy Respawn** off. Leave the area to let a vehicle return. Earlier failures already locked in a save stay unavailable. Choose **Stop Frenzy Hunt**, start the token hunt or set a waypoint to stop tracking.
- **No Respect Required** under **Options → Game → Difficulty** lets you accept gang phone jobs at any respect level in single player. It defaults to on. Gang attitudes, respect scores and mission order still apply.
- **Options → Display → [Mission Hints](docs/images/gk/mission-hints.png)** shows the mission title and current objective in the bottom-right corner. Some steps include an extra instruction, such as when to sound the horn or which guards to shoot. Vehicle objectives can show the model name, gang colours and roof emblem. Hints are on by default.
- **Mission retry** fixes a pause menu crash that could occur before the first frame after reloading a checkpoint.

### Map and display

- **[City map search](docs/images/gk/map-search.png)** opens with **M → F**. Type a name such as `rocket launcher`, `tank` or `frenzy`. Press **Enter** to finish typing. Hover over a marker to see its name and level, then click to route to that exact location. Click again to clear the waypoint.
- **[Map filters](docs/images/gk/map-icons.png)** work in unexplored areas too. Click a row or press **1–7** to toggle uncollected tokens, weapons, power-ups, Kill Frenzy skulls and vehicles, parked cars, services or phones. **0** clears the search and shows all categories outside text entry. **Tab** switches between filters and the legend. A small skull marks vehicles that start a Kill Frenzy.
- The city map shows fixed parking spots and pickup generators even while a vehicle or pickup is away. Other pickups appear while present. Selecting a marker ends an active token or frenzy hunt.
- **[Vehicle spawns](docs/images/gk/vehicles.png)** mark fixed parking spots for police cars, ambulances, fire trucks and tanks on the city map and minimap. Zoom in to separate nearby vehicles of the same type. The markers stay in place when a vehicle leaves.
- **Options → Display → Car Names** lets you hide the banner that appears when entering a vehicle. Radio station names and mission hints stay visible.
- **Options → Display → Location Names** controls the street and district banner at the top of the screen. Turn it off to hide the banner while keeping mission messages and map labels.

### GPS navigation

- **GPS MAP** draws the route on the minimap and city map. The minimap and all three GPS switches start on.
- **GPS STREET** draws translucent arrows directly on the ground. All three GPS switches work independently under **Options → Display**.
- **GPS DISTANCE** shows the remaining route length in small text in the bottom-right corner. It counts map blocks along the route, including turns, jumps and elevation changes.
- **Driving and walking** use different routes. On foot, GPS takes the shortest survivable route, including jumps and drops. Drivers follow marked traffic directions and prefer roads. Car jumps are used only when a continuous route cannot reach the target. Pedestrians can [walk diagonally](docs/images/gk/diagonal.png) across open ground and wide ramps. Turquoise arrows mark driving on roads. Yellow arrows mark off-road driving and walking. Jumps have a second orange chevron.
- **Rooftop jumps** appear in orange on walking routes, including diagonal jumps and jumps from ramps. Jump at the front of the double arrow. For a gap, take off just before the edge.
- **[Car jumps](docs/images/gk/car-jump.png)** are a fallback for elevated targets, including manual waypoints on rooftops. If a ramp leads across a gap to the target, GPS can prompt you to get a fast car. Follow the straight run-up and build up speed before the double arrow. GPS can link successive ramps and shows how many car jumps remain. Selected runs in the original cities also cover angled landings and tokens caught in midair. The entire route and distance remain visible while driving. GPS recalculates for walking when you get out. Keep accelerating across the intermediate platform. The route assumes a clear approach and sufficient speed.
- **Mobile RV Park token** in Residential (14.5, 76.5). In a GT-A1, start at (17.5, 46.5) on the elevated highway and accelerate south. The first roof launches the car onto the second. Get out, walk west and step north onto the ledge. If you stop on the first roof, jump southwest from its western corner onto the narrow roof, walk south and drop east onto the ledge.
- **[Ledge drops](docs/images/gk/drop.png)** let you take short downhill routes on foot. Double red arrows warn of a two-level drop that may cost health. GPS reserves 32 HP per two-level drop and requires at least 1 HP left after all drops on the route.
- **[Xenoton walkway](docs/images/gk/xenoton.png)** connects the last two rooftops in Residential. Walk south from (154, 79) to the token at (154, 82). The two new tiles sit above the pavement and leave the original map file untouched.
- **Bridges and ramps** use the map's elevation data. A waypoint selects the highest reachable surface at that location. Mission targets use their own elevation. GPS updates the route when gates open or close. **GPS: PARTIAL ROUTE** means the arrows stop short of the requested destination or level. The distance then refers to the displayed route.
- **Route tracking** follows your progress in adjacent lanes. With the same destination and travel mode, GPS recalculates when you stray five blocks from the remaining route.

### Build and run on Linux x86-64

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

Set `GTA2_DIR` to the folder containing `data/`. Both Classic and Enhanced start with classic controls. To aim with the mouse, select **Twin Stick** under **Options → Controls**. Existing settings are preserved.

### Tests and route coverage

The [GPS audit](docs/gps-audit.csv) lists 773 targets across the three districts. Each search starts at the district spawn on foot with 100 HP. A route counts as complete when it reaches the target tile within 0.51 blocks of the target height. The planner found 147 of 150 tokens and 598 of 623 other destinations in the initial map state. **Gate** marks 12 more routes found in a separate simulation with gates open, including two tokens. Game scripts control whether those gates open. **Partial** marks 16 unresolved routes, including one token. These results test pathfinding. Only selected jumps were driven or walked in the engine.

Run the routing and mission hint tests with a C++17 compiler.

```sh
c++ -std=c++17 port/tests/gps.cpp -o build_linux/test-gps
./build_linux/test-gps
c++ -std=c++17 port/tests/mission_hints.cpp -o build_linux/test-hints
./build_linux/test-hints
```

Based on [reG2 0.10.1](https://github.com/reG2-project/reG2/commit/486d1a4e873ebf49690ac65ba759cf874f39b658).
