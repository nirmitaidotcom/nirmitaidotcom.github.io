# Doggu at home

The homepage loads this simulation at `#demo`. Visitors can send Doggu to the kitchen, sofa, desk, dock or an open spot on the floor. Add parcel chooses a suitable position along the remaining path. When Doggu is idle, it places a parcel near the middle of the room. Remove it to clear the path. Follow Doggu zooms in on the same scene.

## How it works

The C++ module uses a known map of furniture footprints in metres. It tests a 43 cm radius around Doggu along each candidate segment, including turns. It rebuilds a visibility graph and runs Dijkstra’s algorithm on a destination or obstacle change. A missing route stops the robot. Motion is simulated with limited turning rate, acceleration and braking. The distance and speed displays are simulated values. There are no camera or range sensor inputs.

The room is an orthographic Blender render. The height map stores the visible surface height in centimetres for occlusion. The browser projects points with the same camera and composites the route and live C++ renders of Doggu and the parcel. Doggu shares its procedural geometry with the homepage and the inspection lab.

## Build and check

Run these commands from the repository root with a wasm32-capable clang++, wasm-ld and Node.js installed. The build also accepts CXX and WASM_LD.

```sh
sh navigation/build.sh
node navigation/check.mjs
```

To regenerate the room, use Blender 5.3 and cwebp. The intermediate PNG is only needed for conversion.

```sh
blender -b --factory-startup --python-exit-code 1 -P navigation/room.py
cwebp -q 93 -m 6 navigation/room.png -o navigation/room.webp
```

Keep changes to the furniture in sync with the colliders in `planner.h`. The simulation’s positive Z axis is Blender’s negative Y axis. After changing the camera, update the matching projections in `home.cpp` and `home.js`. Serve the repository over HTTP for local previews.
