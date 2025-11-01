# Rokid AR Glasses Product Line Clarification

## Important Correction
There are multiple Rokid AR glass products with different display technologies. Our previous documentation focused on Rokid Max 2, but there are other models with true transparent AR displays.

## Rokid Product Lines

### 1. **Rokid Max/Max 2 Series** (Entertainment Focus)
- **Display Type**: Micro-OLED with birdbath optics
- **Transparency**: Not truly transparent - uses darkened lenses like sunglasses
- **Use Case**: Entertainment, gaming, productivity (virtual monitors)
- **FOV**: 50° diagonal
- **Key Feature**: 215" virtual screen, 120Hz refresh rate
- **Weight**: 75g

### 2. **Rokid Vision 2** (True AR)
- **Display Type**: Diffractive optical waveguide
- **Transparency**: 85% light transmittance - truly see-through
- **Use Case**: Augmented reality applications
- **FOV**: 40° diagonal
- **Key Feature**: Slim glasses-like form factor
- **Note**: Requires external compute device

### 3. **Rokid Glass 2** (Enterprise)
- **Display Type**: Optical see-through (OST)
- **Transparency**: True optical transparency
- **Use Case**: Enterprise, industrial applications
- **Features**: Built-in processing, voice control

### 4. **Rokid X-Craft** (Enterprise)
- **Display Type**: Waveguide see-through display
- **Transparency**: >80% light transmittance
- **FOV**: 40°
- **Use Case**: Industrial AR applications

## Key Technology Differences

### Waveguide Technology (Vision 2, X-Craft)
- Light travels through thin transparent structures
- Maintains high transparency (80-85%)
- Allows for true AR overlay on real world
- More complex and expensive
- Slimmer form factor

### Micro-OLED/Birdbath (Max Series)
- Uses reflective optics with micro displays
- Lower transparency (tinted like sunglasses)
- Better for video content and virtual screens
- Higher brightness and contrast
- More affordable

### Optical See-Through (Glass 2)
- Balanced approach between transparency and display quality
- Good for enterprise applications
- Integrated processing capabilities

## Implementation Implications

For our current project focusing on Rokid Max 2:
1. **No true AR transparency** - The display is more like a heads-up display
2. **Focus on virtual screen applications** - Gaming, productivity, entertainment
3. **External processing required** - Station 2 provides compute power
4. **High-quality display** - 1920x1080 per eye, 120Hz

For true AR applications with transparent displays:
1. Would need to target Rokid Vision 2 or X-Craft
2. Different SDK and APIs for waveguide displays
3. Lower FOV but higher transparency
4. Different use cases and applications

## Gaps Update

Our previous "gaps" documentation remains accurate for Rokid Max 2, but we should note:
- **Passthrough AR**: Not a gap for Max 2 - it's not designed for true AR
- **Transparency control**: Max 2 uses tinted lenses, not electronically adjustable
- **Waveguide features**: Not applicable to Max 2

The Max 2 is positioned as an entertainment/productivity device (virtual monitors, gaming) rather than a true AR device with transparent displays.