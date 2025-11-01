# WaveRider95 Visual Effects Hierarchy

## Scene Structure with Beams

```
a-scene
├── Camera Rig (WASD movement)
│   ├── Camera (mouse look)
│   │   └── Cursor Ring (cyan raycaster beam)
│   ├── Left Hand Controller
│   │   ├── Laser Controls (cyan line)
│   │   ├── Teleport Controls (parabolic arc)
│   │   └── Raycaster (invisible)
│   └── Right Hand Controller
│       ├── Laser Controls (cyan line)
│       ├── Hyper Beam (green cylinder)
│       └── Raycaster (invisible)
│
├── Synth Core
│   ├── Wave Display (16 animated lines)
│   ├── Oscillators (3 rotating shapes)
│   └── Spectrum Display (8 bars)
│
├── Navigation Points (3 teleport cylinders)
│   ├── SYNTH waypoint
│   ├── MIXER waypoint
│   └── STAGE waypoint
│
└── Dynamic Effects
    ├── Teleport Effect (cyan cylinder)
    └── Preset Burst (yellow sphere)
```

## Beam Activation Flow

### Desktop Mode:
1. Mouse cursor creates invisible raycaster
2. Hover over .interactive elements
3. Click to interact

### VR Mode:
1. Both controllers emit cyan laser lines (always on)
2. Left trigger: Creates teleport arc
3. Right trigger: Activates green hyper beam
4. Both controllers have invisible raycasters

## Visual Feedback System

### Interaction States:
- **Idle**: Base state
- **Hover**: Scale to 1.1x
- **Click**: Pulse animation
- **Active**: Visible beam/effect

### Beam Colors by Function:
- **Cyan (#0ff)**: Navigation, selection
- **Green (#0f0)**: Weapon/action beam
- **Yellow (#ff0)**: Feedback effects
- **Invisible**: Raycaster collision detection

## Performance Impact:
- Static beams: Low impact (simple geometry)
- Dynamic effects: Temporary, auto-removed
- Raycasters: Minimal CPU usage
- Animations: Throttled update rates