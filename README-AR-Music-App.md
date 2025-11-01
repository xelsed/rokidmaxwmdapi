# 🎵 AR Music Immersion - Rokid Max2 WebXR Experience

An immersive WebXR AR music visualization app that makes you feel like you're inside algorithmic music with full gesture controls.

## Features

### 🎨 Immersive Visualizations
- **Particle Storm** - Thousands of audio-reactive particles swirling around you
- **Sound Waves** - Dynamic wave fields that flow with the music
- **Fractal Bloom** - Evolving geometric patterns that pulse with beats
- **Sacred Geometry** - Platonic solids rotating in musical harmony
- **Tunnel Vision** - Journey through infinite audio-driven tunnels

### 🎵 Algorithmic Music Generation
- **FM Synthesis** - Rich harmonic content with modulation
- **Procedural Melodies** - AI-generated musical sequences
- **Dynamic Bass Lines** - Adaptive bass patterns
- **Drum Machine** - Kick, snare, and hihat patterns
- **Real-time Effects** - Reverb, delay, chorus, distortion

### 🤲 AR Gesture Controls
- **Volume Control** - Wave hands up/down to adjust volume
- **Filter Sweep** - Pinch and twist to control audio filters  
- **Visualization Switch** - Point forward to cycle visualizations
- **Beat Triggers** - Air tap floating drum pads
- **Effect Manipulation** - Grab virtual knobs and sliders
- **Audio Capture** - Grab air to freeze musical moments

### 🥽 Rokid Max2 Optimized
- **120Hz Display** - Smooth motion-to-photon rendering
- **Hand Tracking** - Natural gesture recognition via WebXR
- **Spatial Audio** - 3D positioned sounds with head tracking
- **See-through AR** - Real world integration with transparency control
- **Performance Optimized** - Runs smoothly on Station 2

## Quick Start

1. **Open on Rokid Max2 with Station 2**:
   ```bash
   # Serve the HTML file locally
   python3 -m http.server 8000
   # Or open ar-music-immersion.html directly
   ```

2. **Enter AR Mode**:
   - Click "Enter AR Mode" button
   - Allow camera/sensor permissions
   - Put on Rokid Max2 glasses

3. **Generate Music**:
   - Click "Generate New Track" 
   - Press "Play/Pause" to start
   - Watch visualizations react to music

4. **Use Gesture Controls**:
   - Wave hands up/down for volume
   - Point forward to switch visualizations
   - Pinch and twist for filter control
   - Air tap the floating drum pads

## Controls Reference

### Traditional UI Controls
- **Master Volume** - Overall output level
- **Visualization Style** - Select visualization type
- **Generate New Track** - Create algorithmic music
- **Play/Pause** - Transport control
- **Bass/Treble Boost** - EQ adjustment
- **Reverb** - Spatial effect amount

### AR Gesture Controls
| Gesture | Action |
|---------|--------|
| Wave Up | Increase Volume |
| Wave Down | Decrease Volume |
| Pinch + Twist CW | Increase Filter Frequency |
| Pinch + Twist CCW | Decrease Filter Frequency |
| Point Forward | Switch Visualization |
| Double Tap | Generate New Music |
| Clap | Play/Pause |
| Grab Air | Capture Audio Moment |
| Spread Fingers | Visual Explosion Effect |

### Virtual AR Controls
- **Volume Slider** - 3D floating volume control (left side)
- **Filter Ring** - Circular frequency control (right side) 
- **Visualization Orbs** - Floating spheres to select viz type
- **Beat Pads** - 3D drum pads for kick/snare/hihat
- **Spatial Mixer** - Virtual mixing panel with effect knobs

## Technical Details

### Audio Engine
- **Tone.js** - Professional web audio synthesis
- **Analysis** - Real-time FFT for visualization data
- **Effects Chain** - Modular audio processing
- **Spatial Audio** - 3D positioned sound sources

### Graphics Engine  
- **Three.js** - WebGL 3D rendering
- **Shader Effects** - Custom GLSL for audio reactivity
- **Particle Systems** - GPU-accelerated visual effects
- **AR Integration** - WebXR for mixed reality

### Performance
- **120 FPS** - Optimized for Rokid Max2's high refresh rate
- **Low Latency** - <20ms audio-to-visual synchronization
- **Efficient Rendering** - Level-of-detail and culling optimizations
- **Memory Management** - Garbage collection minimization

## Customization

### Adding New Visualizations
```javascript
// In ar-music-immersion.html
createMyVisualization() {
    const geometry = new THREE.IcosahedronGeometry(1, 2);
    const material = new THREE.MeshPhongMaterial({
        color: 0x00ffff,
        wireframe: true
    });
    
    const mesh = new THREE.Mesh(geometry, material);
    this.visualizers.myViz = mesh;
    this.scene.add(mesh);
}
```

### Custom Gesture Actions
```javascript
// In ar-gesture-controls.js
this.gestureActions = {
    'my_gesture': () => this.customAction(),
    // ... other gestures
};

customAction() {
    // Your custom gesture response
    console.log('Custom gesture triggered!');
}
```

### Music Generation Parameters
```javascript
// Modify in generateMusic() function
const scales = [
    ['C4', 'D4', 'E4', 'F4', 'G4', 'A4', 'B4'], // Major
    ['C4', 'D4', 'Eb4', 'F4', 'G4', 'Ab4', 'Bb4'], // Natural Minor
    // Add your own scales
];
```

## Troubleshooting

### AR Not Working
- Ensure HTTPS connection (required for WebXR)
- Check browser WebXR support (Chrome/Edge recommended)
- Verify Rokid Max2 drivers are installed
- Grant camera/sensor permissions

### Audio Issues
- Check browser autoplay policies
- Ensure audio context is started (click interaction required)
- Verify Tone.js loaded correctly
- Check system audio settings

### Performance Issues
- Lower particle count in particle system
- Reduce shader complexity
- Disable complex visualizations
- Check GPU drivers

### Hand Tracking Problems
- Ensure good lighting conditions
- Keep hands visible to cameras
- Calibrate hand tracking if available
- Fall back to simulated gestures for testing

## File Structure

```
rokidmaxwmdapi/
├── ar-music-immersion.html     # Main application
├── ar-gesture-controls.js      # Hand tracking & gestures
├── README-AR-Music-App.md      # This documentation
└── ... (other rokid API files)
```

## Dependencies

- **Three.js r128** - 3D graphics library
- **Tone.js 14.7.77** - Web audio synthesis
- **WebXR** - AR/VR browser API (built-in)

## Browser Compatibility

- ✅ Chrome 90+ (recommended)
- ✅ Edge 90+
- ⚠️ Firefox (limited WebXR support)
- ❌ Safari (no WebXR support)

## Future Enhancements

- [ ] MIDI controller integration
- [ ] Real-time audio input processing
- [ ] Multiplayer AR music sessions
- [ ] AI-powered adaptive music generation
- [ ] Custom instrument synthesis
- [ ] Visual programming interface
- [ ] Audio recording and export
- [ ] Cloud synchronization

## License

MIT License - Feel free to modify and distribute!

---

🎵 **Experience music like never before with AR Music Immersion on Rokid Max2!** 🥽