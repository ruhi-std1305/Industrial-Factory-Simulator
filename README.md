# 🏭 Intelligent Industrial Factory Safety & Automation Simulator

![C++](https://img.shields.io/badge/C%2B%2B-11-blue?logo=c%2B%2B)
![OpenGL](https://img.shields.io/badge/OpenGL-FreeGLUT-green)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey)

A real-time 2D/3D simulation of a smart factory floor, written in **C++ with OpenGL (FreeGLUT)**.
It combines production automation, quality inspection, worker safety, fire protection and live analytics in a single interactive dashboard.

![Simulator screenshot](docs/screenshot.png)

---

## ✨ Features

### 🤖 Production & Automation
- **Robot arm** with inverse kinematics picks products from Conveyor 1 and places them on Conveyor 2.
- **Three conveyors**: input line, sorting line, and a dedicated reject line.
- **Inspection scanner** weighs every product and flags defects (too light or too heavy).
- **Automatic sorting** into bins: `TYPE A`, `TYPE B`, `TYPE C` and `REJECT`, using trapdoor gates.
- **Autonomous forklift** carries finished goods to the warehouse racks, drives to the charger when its battery is low, and swaps the battery if it runs empty.
- **Jam handling**: a stuck product raises an alarm and queues products behind it.

### 🛡️ Safety Systems
- **Light curtain** around the restricted robot cell. The cell halts when a worker enters and stays locked until reset.
- **Proximity alert** when a worker approaches the robot cell.
- **Forklift collision detection** with automatic emergency stop, and the forklift yields when a worker is ahead.
- **Emergency stop** button and keyboard shortcut.
- **Fire protection**: smoke detector, fire alarm, machinery power cut and ceiling sprinklers.
- **Overheat protection**: warning at 70 °C, automatic shutdown at 85 °C, restart after cooling to 50 °C.
- **Andon tower**, rotating beacon, and an "accident-free" timer on the LED board.

### 📊 Monitoring & Analytics
- **Live dashboard**: production counts, quality rate, throughput, machine status and temperature bars.
- **Power monitor**: kW gauge with history graph.
- **Predictive maintenance**: estimates when a machine will overheat and shows a countdown. Service reminders appear after 120 s of runtime.
- **OEE analytics tab**: Availability × Performance × Quality, a production-per-10-seconds chart, and a live plant mini-map.
- **Event log** saved to `factory_log.txt` and a summary report saved to `factory_report.txt`.

### 🎬 Demo Scenarios (F1–F8)
Eight scripted demos with on-screen narration:

| Key | Scenario |
|-----|----------|
| F1 | Normal production |
| F2 | Defect detection |
| F3 | Overheating |
| F4 | Unsafe proximity (light curtain) |
| F5 | Emergency stop |
| F6 | Conveyor jam |
| F7 | Fire emergency |
| F8 | Forklift battery & auto-charging |

### 🎨 Visuals & Sound
- Switchable **2D / 3D** view (drag to rotate in 3D).
- **Day / night** mode with animated sky, clouds, stars and moon.
- Procedural textures, soft shadows, particle effects (smoke, sparks, steam, fire, water).
- Synthesized sound effects and alarms (Windows only).

---

## 🎮 Controls

| Key | Action | Key | Action |
|-----|--------|-----|--------|
| `SPACE` | Pause / resume | `E` | Emergency stop |
| `R` | Reset alarms / restart | `TAB` | Switch dashboard tab |
| `+` / `-` | Change speed | `F` | Inject cooling failure |
| `X` | Next product defective | `J` | Inject conveyor jam |
| `G` | Start a fire | `B` | Drop forklift battery to 15% |
| `M` | Perform maintenance | `N` | Day / night |
| `V` | 2D / 3D view | `P` | Save screenshot (BMP) |
| `T` | Save report | `K` | Sound on / off |
| `0` | Full system reset | `1`–`4` | Camera presets |
| `WASD` / Arrows | Walk the worker | `F1`–`F8` | Run demo scenario |
| `F9` | Stop demo | `ESC` | Exit |

**Mouse:** click the dashboard buttons and tabs, drag to pan (2D) or rotate (3D), scroll wheel to zoom.

---

## 🛠️ Build & Run

### Requirements
- A C++11 compiler (g++)
- FreeGLUT + OpenGL

### Windows (MSYS2 / MinGW)
```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-freeglut
g++ main.cpp -o factory.exe -lfreeglut -lopengl32 -lglu32
./factory.exe
```

### Linux (Ubuntu / Debian)
```bash
sudo apt install build-essential freeglut3-dev
g++ main.cpp -o factory -lglut -lGL -lGLU
./factory
```

### macOS
```bash
g++ main.cpp -o factory -framework GLUT -framework OpenGL -Wno-deprecated-declarations
./factory
```

> **Note:** Sound is implemented with the Windows `waveOut` API. On Linux and macOS the simulator runs normally but silently.

---

## 📁 Project Structure

The project is a single compilation unit. `main.cpp` includes the four parts in order. **Do not change the include order.**

```
Industrial-Factory-Simulator/
├── main.cpp              # includes the four parts below
├── part1_core.h          # constants, globals, draw helpers, textures, log, robot kinematics
├── part2_logic.h         # simulation, forklift, safety, fire, report, sound, scenarios, update loop
├── part3_render.h        # scene drawing (factory, machines, workers, particles, lighting)
├── part4_ui_main.h       # dashboard, banners, GLUT callbacks, main()
├── docs/
│   └── screenshot.png
└── README.md
```

Runtime files created next to the executable: `factory_log.txt`, `factory_report.txt`, `screenshot_XXX.bmp`.

---

## 👥 Team

| Part | Files | Developer |
|------|-------|-----------|
| 1 – Core & helpers | `part1_core.h` | **Suraia Tabassoom Ruhi** ([@ruhi-std1305](https://github.com/ruhi-std1305)) |
| 2 – Simulation logic | `part2_logic.h` | **Suraia Tabassoom Ruhi** ([@ruhi-std1305](https://github.com/ruhi-std1305)) |
| 3 – Scene rendering | `part3_render.h` | **Sumaia Tarannoom Mahi** ([@mahi-std2003](https://github.com/mahi-std2003))  |
| 4 – Dashboard, UI & main | `part4_ui_main.h`, `main.cpp` | **Sumaia Tarannoom Mahi** ([@mahi-std2003](https://github.com/mahi-std2003)) |

---

## 📌 Notes

- Developed as an academic project for Computer Graphics(CSE-4742) at **International Islamic University Chittagong**.
- All simulated events (collisions, alarms, overheats, jams, fires) are written to the log file with timestamps, so a run can be reviewed afterwards.
