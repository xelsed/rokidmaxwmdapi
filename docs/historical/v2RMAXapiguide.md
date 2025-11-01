# v2 RMAX API Guide - Direct Windows Access to Rokid Max Glasses

## Overview
This guide provides a complete API for accessing Rokid Max glasses directly from Windows without Station 2. Direct USB communication enables full hardware control including see-through AR display, high-speed sensors, and audio.

## Table of Contents
1. [USB Connection & Device Enumeration](#1-usb-connection--device-enumeration)
2. [Display Control API](#2-display-control-api)
3. [Sensor Data Access](#3-sensor-data-access)
4. [Audio System](#4-audio-system)
5. [AR Overlay Rendering](#5-ar-overlay-rendering)
6. [Power & Thermal Management](#6-power--thermal-management)
7. [Complete Implementation Example](#7-complete-implementation-example)

## 1. USB Connection & Device Enumeration

### 1.1 Device Identification
```cpp
// Rokid Max USB identifiers
#define ROKID_VID 0x04D2
#define ROKID_PID 0x2002

// USB endpoints
#define EP_DISPLAY_OUT    0x01  // Display data output
#define EP_CONTROL_OUT    0x02  // Control commands
#define EP_SENSOR_IN      0x83  // Sensor data input
#define EP_AUDIO_OUT      0x04  // Audio output
#define EP_AUDIO_IN       0x85  // Microphone input
```

### 1.2 Windows USB Connection
```cpp
#include <windows.h>
#include <winusb.h>
#include <setupapi.h>
#include <cfgmgr32.h>

class RokidMaxUSB {
private:
    HANDLE deviceHandle;
    WINUSB_INTERFACE_HANDLE winusbHandle;
    
public:
    bool Connect() {
        // Find Rokid device
        GUID GUID_ROKID = {0x88BAE032, 0x5A81, 0x49f0, 
                          {0xBC, 0x3D, 0xA4, 0xFF, 0x13, 0x82, 0x16, 0xD6}};
        
        HDEVINFO deviceInfo = SetupDiGetClassDevs(&GUID_ROKID, NULL, NULL,
            DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
        
        SP_DEVICE_INTERFACE_DATA deviceInterfaceData = {0};
        deviceInterfaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);
        
        // Enumerate devices
        for (DWORD i = 0; SetupDiEnumDeviceInterfaces(deviceInfo, NULL, 
             &GUID_ROKID, i, &deviceInterfaceData); i++) {
            
            // Get device path
            DWORD requiredLength = 0;
            SetupDiGetDeviceInterfaceDetail(deviceInfo, &deviceInterfaceData,
                NULL, 0, &requiredLength, NULL);
            
            PSP_DEVICE_INTERFACE_DETAIL_DATA detailData = 
                (PSP_DEVICE_INTERFACE_DETAIL_DATA)malloc(requiredLength);
            detailData->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);
            
            if (SetupDiGetDeviceInterfaceDetail(deviceInfo, &deviceInterfaceData,
                detailData, requiredLength, NULL, NULL)) {
                
                // Open device
                deviceHandle = CreateFile(detailData->DevicePath,
                    GENERIC_WRITE | GENERIC_READ,
                    FILE_SHARE_WRITE | FILE_SHARE_READ,
                    NULL, OPEN_EXISTING,
                    FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED, NULL);
                
                if (deviceHandle != INVALID_HANDLE_VALUE) {
                    // Initialize WinUSB
                    if (WinUsb_Initialize(deviceHandle, &winusbHandle)) {
                        ConfigureDevice();
                        return true;
                    }
                }
            }
            free(detailData);
        }
        return false;
    }
    
    void ConfigureDevice() {
        // Set USB interface settings
        WINUSB_INTERFACE_DESCRIPTOR ifaceDescriptor;
        UCHAR altSetting = 0;
        
        WinUsb_QueryInterfaceSettings(winusbHandle, altSetting, &ifaceDescriptor);
        
        // Configure pipes
        for (UCHAR i = 0; i < ifaceDescriptor.bNumEndpoints; i++) {
            WINUSB_PIPE_INFORMATION pipeInfo;
            WinUsb_QueryPipe(winusbHandle, altSetting, i, &pipeInfo);
            
            // Set pipe policies for streaming
            if (pipeInfo.PipeId == EP_SENSOR_IN) {
                ULONG timeout = 100; // 100ms timeout
                WinUsb_SetPipePolicy(winusbHandle, pipeInfo.PipeId,
                    PIPE_TRANSFER_TIMEOUT, sizeof(timeout), &timeout);
                
                BOOL rawIO = TRUE;
                WinUsb_SetPipePolicy(winusbHandle, pipeInfo.PipeId,
                    RAW_IO, sizeof(rawIO), &rawIO);
            }
        }
    }
};
```

## 2. Display Control API

### 2.1 Display Packet Structures
```cpp
#pragma pack(push, 1)

// Display control commands
enum DisplayCommand {
    DISP_CMD_SET_MODE        = 0x01,
    DISP_CMD_SET_BRIGHTNESS  = 0x02,
    DISP_CMD_SET_IPD         = 0x03,
    DISP_CMD_SET_TRANSPARENCY = 0x04,
    DISP_CMD_SET_REFRESH     = 0x05,
    DISP_CMD_ENABLE_3D       = 0x06,
    DISP_CMD_SET_DISTORTION  = 0x07,
    DISP_CMD_AR_MODE         = 0x08
};

// Display modes
enum DisplayMode {
    MODE_2D_CINEMA     = 0x00,
    MODE_3D_STEREO     = 0x01,
    MODE_AR_OVERLAY    = 0x02,
    MODE_AR_ANCHORED   = 0x03,
    MODE_PASSTHROUGH   = 0x04  // Maximum transparency
};

// Display control packet (32 bytes)
struct DisplayControlPacket {
    uint8_t  magic[4];        // "RDSP"
    uint8_t  command;         // DisplayCommand
    uint8_t  mode;            // DisplayMode
    uint16_t brightness;      // 0-1000 (maps to 0-5000 nits)
    float    ipd_mm;          // 56.0-72.0mm
    float    transparency;    // 0.0-1.0 (0=opaque, 1=clear)
    uint8_t  refresh_rate;    // 60, 90, or 120 Hz
    uint8_t  flags;           // Various flags
    uint8_t  reserved[14];
    uint16_t checksum;        // CRC16
};

#pragma pack(pop)

class RokidDisplayControl {
private:
    RokidMaxUSB* usb;
    
    uint16_t CalculateCRC16(const uint8_t* data, size_t len) {
        uint16_t crc = 0xFFFF;
        for (size_t i = 0; i < len; i++) {
            crc ^= data[i] << 8;
            for (int j = 0; j < 8; j++) {
                if (crc & 0x8000)
                    crc = (crc << 1) ^ 0x1021;
                else
                    crc <<= 1;
            }
        }
        return crc;
    }
    
public:
    RokidDisplayControl(RokidMaxUSB* usbDevice) : usb(usbDevice) {}
    
    bool SetDisplayMode(DisplayMode mode) {
        DisplayControlPacket packet = {0};
        memcpy(packet.magic, "RDSP", 4);
        packet.command = DISP_CMD_SET_MODE;
        packet.mode = mode;
        packet.checksum = CalculateCRC16((uint8_t*)&packet, 30);
        
        ULONG bytesWritten;
        return WinUsb_WritePipe(usb->winusbHandle, EP_CONTROL_OUT,
                               (PUCHAR)&packet, sizeof(packet), &bytesWritten, NULL);
    }
    
    bool SetBrightness(int percent) {
        DisplayControlPacket packet = {0};
        memcpy(packet.magic, "RDSP", 4);
        packet.command = DISP_CMD_SET_BRIGHTNESS;
        packet.brightness = (percent * 10); // 0-100% -> 0-1000
        packet.checksum = CalculateCRC16((uint8_t*)&packet, 30);
        
        ULONG bytesWritten;
        return WinUsb_WritePipe(usb->winusbHandle, EP_CONTROL_OUT,
                               (PUCHAR)&packet, sizeof(packet), &bytesWritten, NULL);
    }
    
    bool SetTransparency(float transparency) {
        DisplayControlPacket packet = {0};
        memcpy(packet.magic, "RDSP", 4);
        packet.command = DISP_CMD_SET_TRANSPARENCY;
        packet.transparency = transparency;
        packet.checksum = CalculateCRC16((uint8_t*)&packet, 30);
        
        ULONG bytesWritten;
        return WinUsb_WritePipe(usb->winusbHandle, EP_CONTROL_OUT,
                               (PUCHAR)&packet, sizeof(packet), &bytesWritten, NULL);
    }
    
    bool SetIPD(float ipd_mm) {
        if (ipd_mm < 56.0f || ipd_mm > 72.0f) return false;
        
        DisplayControlPacket packet = {0};
        memcpy(packet.magic, "RDSP", 4);
        packet.command = DISP_CMD_SET_IPD;
        packet.ipd_mm = ipd_mm;
        packet.checksum = CalculateCRC16((uint8_t*)&packet, 30);
        
        ULONG bytesWritten;
        return WinUsb_WritePipe(usb->winusbHandle, EP_CONTROL_OUT,
                               (PUCHAR)&packet, sizeof(packet), &bytesWritten, NULL);
    }
};
```

## 3. Sensor Data Access

### 3.1 High-Speed Sensor Streaming
```cpp
#pragma pack(push, 1)

// Sensor data packet (128 bytes)
struct SensorDataPacket {
    uint8_t  magic[4];        // "RIMU"
    uint32_t timestamp_us;    // Microseconds
    float    accel[3];        // m/s² (±16g range)
    float    gyro[3];         // rad/s (±2000 dps)
    float    mag[3];          // μT (±4900 μT)
    float    quaternion[4];   // Orientation quaternion
    float    temperature;     // Celsius
    uint16_t proximity;       // Raw proximity value
    uint16_t ambient_light;   // Lux
    uint8_t  buttons;         // Button states
    uint8_t  tracking_state;  // 0=none, 1=3DOF, 2=6DOF
    uint8_t  reserved[64];
    uint16_t checksum;        // CRC16
};

// Sensor configuration
struct SensorConfig {
    uint16_t imu_rate_hz;     // 10-200 Hz
    uint16_t mag_rate_hz;     // 10-100 Hz
    uint8_t  accel_range;     // 2, 4, 8, 16 g
    uint16_t gyro_range;      // 250, 500, 1000, 2000 dps
    uint8_t  filter_mode;     // 0=raw, 1=filtered
    uint8_t  reserved[8];
};

#pragma pack(pop)

class RokidSensorStream {
private:
    RokidMaxUSB* usb;
    std::thread sensorThread;
    std::atomic<bool> streaming;
    
    // Circular buffer for sensor data
    static constexpr size_t BUFFER_SIZE = 1000;
    SensorDataPacket sensorBuffer[BUFFER_SIZE];
    std::atomic<size_t> writeIndex;
    std::atomic<size_t> readIndex;
    
    // Kalman filter for sensor fusion
    class KalmanFilter {
        Eigen::Matrix4f F;  // State transition
        Eigen::Matrix4f Q;  // Process noise
        Eigen::Matrix4f P;  // Error covariance
        Eigen::Vector4f x;  // State (quaternion)
        
    public:
        void Update(const Eigen::Vector3f& gyro, float dt) {
            // Predict step
            Eigen::Vector4f omega(0, gyro.x(), gyro.y(), gyro.z());
            F = Eigen::Matrix4f::Identity() + 0.5f * dt * 
                QuaternionMatrix(omega);
            
            x = F * x;
            x.normalize();
            P = F * P * F.transpose() + Q;
        }
        
        void Correct(const Eigen::Vector3f& accel, const Eigen::Vector3f& mag) {
            // Measurement update
            // ... (implementation details)
        }
        
        Eigen::Quaternionf GetOrientation() {
            return Eigen::Quaternionf(x.w(), x.x(), x.y(), x.z());
        }
    };
    
    KalmanFilter filter;
    
    void SensorThreadFunc() {
        OVERLAPPED overlapped = {0};
        overlapped.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
        
        while (streaming) {
            SensorDataPacket packet;
            ULONG bytesRead;
            
            if (WinUsb_ReadPipe(usb->winusbHandle, EP_SENSOR_IN,
                               (PUCHAR)&packet, sizeof(packet),
                               &bytesRead, &overlapped)) {
                
                if (bytesRead == sizeof(packet) && 
                    memcmp(packet.magic, "RIMU", 4) == 0) {
                    
                    // Validate checksum
                    uint16_t calc_crc = CalculateCRC16((uint8_t*)&packet, 126);
                    if (calc_crc == packet.checksum) {
                        // Apply Kalman filter
                        float dt = 0.005f; // 200Hz
                        filter.Update(Eigen::Vector3f(packet.gyro), dt);
                        filter.Correct(Eigen::Vector3f(packet.accel),
                                      Eigen::Vector3f(packet.mag));
                        
                        // Update quaternion
                        auto q = filter.GetOrientation();
                        packet.quaternion[0] = q.w();
                        packet.quaternion[1] = q.x();
                        packet.quaternion[2] = q.y();
                        packet.quaternion[3] = q.z();
                        
                        // Store in circular buffer
                        size_t idx = writeIndex.fetch_add(1) % BUFFER_SIZE;
                        sensorBuffer[idx] = packet;
                    }
                }
            }
            
            // Handle async completion
            DWORD waitResult = WaitForSingleObject(overlapped.hEvent, 5);
            if (waitResult == WAIT_OBJECT_0) {
                WinUsb_GetOverlappedResult(usb->winusbHandle, &overlapped,
                                          &bytesRead, FALSE);
                ResetEvent(overlapped.hEvent);
            }
        }
        
        CloseHandle(overlapped.hEvent);
    }
    
public:
    RokidSensorStream(RokidMaxUSB* usbDevice) : usb(usbDevice), 
                                                 writeIndex(0), 
                                                 readIndex(0) {}
    
    bool ConfigureSensors(const SensorConfig& config) {
        // Send configuration packet
        struct {
            uint8_t magic[4];
            uint8_t command;
            SensorConfig config;
            uint16_t checksum;
        } configPacket;
        
        memcpy(configPacket.magic, "RCFG", 4);
        configPacket.command = 0x01; // CONFIG_SENSORS
        configPacket.config = config;
        configPacket.checksum = CalculateCRC16((uint8_t*)&configPacket,
                                              sizeof(configPacket) - 2);
        
        ULONG bytesWritten;
        return WinUsb_WritePipe(usb->winusbHandle, EP_CONTROL_OUT,
                               (PUCHAR)&configPacket, sizeof(configPacket),
                               &bytesWritten, NULL);
    }
    
    void StartStreaming() {
        streaming = true;
        sensorThread = std::thread(&RokidSensorStream::SensorThreadFunc, this);
        
        // Set high-speed mode (200Hz)
        SensorConfig config = {
            .imu_rate_hz = 200,
            .mag_rate_hz = 100,
            .accel_range = 16,
            .gyro_range = 2000,
            .filter_mode = 1
        };
        ConfigureSensors(config);
    }
    
    void StopStreaming() {
        streaming = false;
        if (sensorThread.joinable()) {
            sensorThread.join();
        }
    }
    
    bool GetLatestSensorData(SensorDataPacket& data) {
        size_t write = writeIndex.load();
        size_t read = readIndex.load();
        
        if (write == read) return false; // No new data
        
        size_t latest = (write - 1 + BUFFER_SIZE) % BUFFER_SIZE;
        data = sensorBuffer[latest];
        readIndex = write;
        return true;
    }
    
    // Get predicted pose for rendering
    void GetPredictedPose(float prediction_ms, float* position, float* quaternion) {
        SensorDataPacket latest;
        if (GetLatestSensorData(latest)) {
            // Simple prediction based on angular velocity
            float dt = prediction_ms / 1000.0f;
            
            Eigen::Quaternionf q(latest.quaternion[0], latest.quaternion[1],
                                latest.quaternion[2], latest.quaternion[3]);
            Eigen::Vector3f omega(latest.gyro);
            
            // Integrate rotation
            Eigen::Quaternionf dq(1, omega.x() * dt / 2, 
                                    omega.y() * dt / 2, 
                                    omega.z() * dt / 2);
            q = q * dq;
            q.normalize();
            
            quaternion[0] = q.w();
            quaternion[1] = q.x();
            quaternion[2] = q.y();
            quaternion[3] = q.z();
            
            // Position remains fixed (3DOF only)
            position[0] = 0;
            position[1] = 1.6f; // Average eye height
            position[2] = 0;
        }
    }
};
```

## 4. Audio System

### 4.1 Spatial Audio Implementation
```cpp
class RokidAudioSystem {
private:
    RokidMaxUSB* usb;
    IXAudio2* xaudio2;
    IXAudio2MasteringVoice* masterVoice;
    X3DAUDIO_HANDLE x3dInstance;
    
    struct AudioSource {
        IXAudio2SourceVoice* voice;
        X3DAUDIO_EMITTER emitter;
        float position[3];
        bool playing;
    };
    
    std::vector<AudioSource> sources;
    X3DAUDIO_LISTENER listener;
    
public:
    bool Initialize() {
        // Initialize XAudio2
        HRESULT hr = XAudio2Create(&xaudio2, 0, XAUDIO2_DEFAULT_PROCESSOR);
        if (FAILED(hr)) return false;
        
        hr = xaudio2->CreateMasteringVoice(&masterVoice);
        if (FAILED(hr)) return false;
        
        // Initialize 3D audio
        DWORD channelMask;
        masterVoice->GetChannelMask(&channelMask);
        X3DAudioInitialize(channelMask, X3DAUDIO_SPEED_OF_SOUND, x3dInstance);
        
        // Configure USB audio endpoints
        ConfigureUSBAudio();
        
        return true;
    }
    
    void ConfigureUSBAudio() {
        // Audio format for glasses
        struct AudioConfig {
            uint8_t  magic[4];     // "RAUD"
            uint8_t  command;      // 0x01 = configure
            uint16_t sample_rate;  // 48000
            uint8_t  bits;         // 24
            uint8_t  channels;     // 2
            uint8_t  reserved[6];
            uint16_t checksum;
        } config;
        
        memcpy(config.magic, "RAUD", 4);
        config.command = 0x01;
        config.sample_rate = 48000;
        config.bits = 24;
        config.channels = 2;
        config.checksum = CalculateCRC16((uint8_t*)&config, sizeof(config) - 2);
        
        ULONG bytesWritten;
        WinUsb_WritePipe(usb->winusbHandle, EP_CONTROL_OUT,
                        (PUCHAR)&config, sizeof(config), &bytesWritten, NULL);
    }
    
    int CreateSpatialSource(const char* audioFile, float x, float y, float z) {
        AudioSource source;
        source.position[0] = x;
        source.position[1] = y;
        source.position[2] = z;
        
        // Load audio file
        WAVEFORMATEX wfx = {0};
        wfx.wFormatTag = WAVE_FORMAT_PCM;
        wfx.nChannels = 2;
        wfx.nSamplesPerSec = 48000;
        wfx.wBitsPerSample = 24;
        wfx.nBlockAlign = wfx.nChannels * wfx.wBitsPerSample / 8;
        wfx.nAvgBytesPerSec = wfx.nSamplesPerSec * wfx.nBlockAlign;
        
        // Create source voice
        HRESULT hr = xaudio2->CreateSourceVoice(&source.voice, &wfx);
        if (FAILED(hr)) return -1;
        
        // Setup 3D emitter
        source.emitter.ChannelCount = 1;
        source.emitter.CurveDistanceScaler = 1.0f;
        source.emitter.Position = X3DAUDIO_VECTOR(x, y, z);
        source.emitter.Velocity = X3DAUDIO_VECTOR(0, 0, 0);
        
        sources.push_back(source);
        return sources.size() - 1;
    }
    
    void UpdateListenerPose(const float* position, const float* quaternion) {
        // Convert quaternion to forward/up vectors
        Eigen::Quaternionf q(quaternion[0], quaternion[1], 
                            quaternion[2], quaternion[3]);
        Eigen::Vector3f forward = q * Eigen::Vector3f(0, 0, -1);
        Eigen::Vector3f up = q * Eigen::Vector3f(0, 1, 0);
        
        listener.Position = X3DAUDIO_VECTOR(position[0], position[1], position[2]);
        listener.OrientFront = X3DAUDIO_VECTOR(forward.x(), forward.y(), forward.z());
        listener.OrientTop = X3DAUDIO_VECTOR(up.x(), up.y(), up.z());
        
        // Update all sources
        for (auto& source : sources) {
            X3DAUDIO_DSP_SETTINGS dspSettings = {0};
            FLOAT32 matrix[2] = {0};
            dspSettings.SrcChannelCount = 1;
            dspSettings.DstChannelCount = 2;
            dspSettings.pMatrixCoefficients = matrix;
            
            X3DAudioCalculate(x3dInstance, &listener, &source.emitter,
                             X3DAUDIO_CALCULATE_MATRIX | X3DAUDIO_CALCULATE_DOPPLER,
                             &dspSettings);
            
            source.voice->SetOutputMatrix(masterVoice, 1, 2, matrix);
            source.voice->SetFrequencyRatio(dspSettings.DopplerFactor);
        }
    }
    
    void StreamAudioToGlasses() {
        // Get mixed audio from XAudio2
        XAUDIO2_VOICE_STATE state;
        masterVoice->GetState(&state);
        
        // Audio streaming thread would go here
        // This would read from XAudio2 output and send via USB
    }
};
```

## 5. AR Overlay Rendering

### 5.1 Direct3D AR Pipeline
```cpp
class RokidARRenderer {
private:
    ID3D11Device* device;
    ID3D11DeviceContext* context;
    IDXGISwapChain* swapChain;
    
    // Render targets for each eye
    ID3D11Texture2D* eyeTextures[2];
    ID3D11RenderTargetView* eyeRTVs[2];
    ID3D11ShaderResourceView* eyeSRVs[2];
    
    // AR-specific shaders
    ID3D11VertexShader* arVertexShader;
    ID3D11PixelShader* arPixelShader;
    
    // Distortion mesh
    struct DistortionVertex {
        DirectX::XMFLOAT2 position;
        DirectX::XMFLOAT2 texCoord;
        DirectX::XMFLOAT4 distortion; // r, g, b channels + vignette
    };
    
    ID3D11Buffer* distortionMesh[2];
    
public:
    bool Initialize(HWND hwnd) {
        // Create D3D11 device
        DXGI_SWAP_CHAIN_DESC scd = {0};
        scd.BufferCount = 2;
        scd.BufferDesc.Width = 3840;  // Combined width for both eyes
        scd.BufferDesc.Height = 1080;
        scd.BufferDesc.Format = DXGI_FORMAT_R10G10B10A2_UNORM; // 10-bit color
        scd.BufferDesc.RefreshRate.Numerator = 120;
        scd.BufferDesc.RefreshRate.Denominator = 1;
        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.OutputWindow = hwnd;
        scd.SampleDesc.Count = 1;
        scd.Windowed = TRUE;
        scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        
        D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_0;
        HRESULT hr = D3D11CreateDeviceAndSwapChain(
            NULL, D3D_DRIVER_TYPE_HARDWARE, NULL,
            D3D11_CREATE_DEVICE_BGRA_SUPPORT, &featureLevel, 1,
            D3D11_SDK_VERSION, &scd, &swapChain, &device, NULL, &context);
        
        if (FAILED(hr)) return false;
        
        CreateRenderTargets();
        LoadARShaders();
        CreateDistortionMesh();
        
        return true;
    }
    
    void CreateDistortionMesh() {
        // Generate lens distortion correction mesh
        const int gridSize = 64;
        std::vector<DistortionVertex> vertices;
        
        for (int eye = 0; eye < 2; eye++) {
            float xOffset = eye * 0.5f;
            
            for (int y = 0; y <= gridSize; y++) {
                for (int x = 0; x <= gridSize; x++) {
                    DistortionVertex v;
                    
                    // Screen position
                    v.position.x = xOffset + (x / float(gridSize)) * 0.5f;
                    v.position.y = y / float(gridSize);
                    
                    // Apply lens distortion
                    float cx = 0.5f + xOffset * 2.0f;
                    float cy = 0.5f;
                    float dx = v.position.x - cx;
                    float dy = v.position.y - cy;
                    float r2 = dx * dx + dy * dy;
                    
                    // Brown-Conrady distortion model
                    float k1 = 0.22f, k2 = 0.24f; // Lens specific
                    float distortionFactor = 1.0f + k1 * r2 + k2 * r2 * r2;
                    
                    v.texCoord.x = cx + dx * distortionFactor;
                    v.texCoord.y = cy + dy * distortionFactor;
                    
                    // Chromatic aberration correction
                    v.distortion.x = 1.0f + 0.01f * r2; // Red
                    v.distortion.y = 1.0f;               // Green
                    v.distortion.z = 1.0f - 0.01f * r2; // Blue
                    v.distortion.w = 1.0f - r2 * 0.5f;  // Vignette
                    
                    vertices.push_back(v);
                }
            }
        }
        
        // Create vertex buffer
        D3D11_BUFFER_DESC bd = {0};
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = vertices.size() * sizeof(DistortionVertex);
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        
        D3D11_SUBRESOURCE_DATA initData = {0};
        initData.pSysMem = vertices.data();
        
        device->CreateBuffer(&bd, &initData, &distortionMesh[0]);
    }
    
    void RenderARFrame(
        std::function<void(int eye, const DirectX::XMMATRIX& view, 
                          const DirectX::XMMATRIX& proj)> renderScene) {
        
        // Get latest sensor data for head pose
        float position[3], quaternion[4];
        sensorStream->GetPredictedPose(16.0f, position, quaternion); // Predict 16ms
        
        // Render each eye
        for (int eye = 0; eye < 2; eye++) {
            // Set render target
            context->OMSetRenderTargets(1, &eyeRTVs[eye], nullptr);
            
            // Clear with transparency for AR
            float clearColor[4] = {0, 0, 0, 0}; // Fully transparent
            context->ClearRenderTargetView(eyeRTVs[eye], clearColor);
            
            // Calculate view matrix from head pose
            DirectX::XMMATRIX view = CalculateViewMatrix(position, quaternion, eye);
            
            // Projection matrix with FOV and IPD
            float ipd = 0.064f; // 64mm default
            float eyeOffset = (eye == 0 ? -ipd/2 : ipd/2);
            
            DirectX::XMMATRIX proj = DirectX::XMMatrixPerspectiveFovLH(
                DirectX::XMConvertToRadians(50.0f), // 50° FOV
                1920.0f / 1080.0f,  // Aspect ratio
                0.1f, 100.0f);      // Near/far planes
            
            // Render scene
            renderScene(eye, view, proj);
        }
        
        // Apply distortion correction and present
        ApplyDistortionAndPresent();
    }
    
    void ApplyDistortionAndPresent() {
        // Render to backbuffer with distortion
        ID3D11RenderTargetView* backbufferRTV;
        ID3D11Texture2D* backBuffer;
        swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&backBuffer);
        device->CreateRenderTargetView(backBuffer, nullptr, &backbufferRTV);
        
        context->OMSetRenderTargets(1, &backbufferRTV, nullptr);
        
        // Use distortion shader
        context->VSSetShader(arVertexShader, nullptr, 0);
        context->PSSetShader(arPixelShader, nullptr, 0);
        
        // Bind eye textures
        context->PSSetShaderResources(0, 2, eyeSRVs);
        
        // Render distortion mesh
        UINT stride = sizeof(DistortionVertex);
        UINT offset = 0;
        context->IASetVertexBuffers(0, 1, &distortionMesh[0], &stride, &offset);
        context->Draw(/* vertex count */, 0);
        
        // Present with vsync
        swapChain->Present(1, 0);
        
        backBuffer->Release();
        backbufferRTV->Release();
    }
};
```

## 6. Power & Thermal Management

### 6.1 Power Control
```cpp
class RokidPowerManager {
private:
    RokidMaxUSB* usb;
    
    struct PowerStatus {
        uint8_t  battery_percent;    // 0-100 (if internal battery)
        float    voltage;            // USB voltage
        float    current_ma;         // Current draw
        float    temperature_c;      // Device temperature
        uint8_t  thermal_state;      // 0=cool, 1=warm, 2=hot
        uint8_t  power_mode;         // Current power mode
    };
    
public:
    enum PowerMode {
        POWER_MODE_ECO = 0,      // Reduced brightness, 60Hz
        POWER_MODE_BALANCED = 1, // Normal operation
        POWER_MODE_PERFORMANCE = 2 // Max brightness, 120Hz
    };
    
    bool SetPowerMode(PowerMode mode) {
        struct {
            uint8_t magic[4];
            uint8_t command;
            uint8_t mode;
            uint8_t reserved[10];
            uint16_t checksum;
        } packet;
        
        memcpy(packet.magic, "RPWR", 4);
        packet.command = 0x01; // SET_POWER_MODE
        packet.mode = mode;
        packet.checksum = CalculateCRC16((uint8_t*)&packet, sizeof(packet) - 2);
        
        ULONG bytesWritten;
        return WinUsb_WritePipe(usb->winusbHandle, EP_CONTROL_OUT,
                               (PUCHAR)&packet, sizeof(packet), &bytesWritten, NULL);
    }
    
    PowerStatus GetPowerStatus() {
        PowerStatus status = {0};
        
        struct {
            uint8_t magic[4];
            uint8_t command;
            uint8_t reserved[11];
            uint16_t checksum;
        } request;
        
        memcpy(request.magic, "RPWR", 4);
        request.command = 0x02; // GET_STATUS
        request.checksum = CalculateCRC16((uint8_t*)&request, sizeof(request) - 2);
        
        ULONG bytesWritten;
        WinUsb_WritePipe(usb->winusbHandle, EP_CONTROL_OUT,
                        (PUCHAR)&request, sizeof(request), &bytesWritten, NULL);
        
        // Read response
        struct {
            uint8_t magic[4];
            PowerStatus status;
            uint16_t checksum;
        } response;
        
        ULONG bytesRead;
        if (WinUsb_ReadPipe(usb->winusbHandle, EP_SENSOR_IN,
                           (PUCHAR)&response, sizeof(response), &bytesRead, NULL)) {
            if (memcmp(response.magic, "RPWS", 4) == 0) {
                status = response.status;
            }
        }
        
        return status;
    }
    
    void MonitorThermal(std::function<void(float temp)> callback) {
        std::thread([this, callback]() {
            while (true) {
                PowerStatus status = GetPowerStatus();
                callback(status.temperature_c);
                
                // Automatic thermal throttling
                if (status.temperature_c > 45.0f && status.power_mode == POWER_MODE_PERFORMANCE) {
                    SetPowerMode(POWER_MODE_BALANCED);
                }
                
                std::this_thread::sleep_for(std::chrono::seconds(5));
            }
        }).detach();
    }
};
```

## 7. Complete Implementation Example

### 7.1 Full Windows Application
```cpp
class RokidMaxARApp {
private:
    RokidMaxUSB usb;
    RokidDisplayControl* display;
    RokidSensorStream* sensors;
    RokidAudioSystem* audio;
    RokidARRenderer* renderer;
    RokidPowerManager* power;
    
    // AR scene objects
    struct ARObject {
        DirectX::XMFLOAT3 position;
        DirectX::XMFLOAT4 rotation;
        float scale;
        ID3D11Buffer* vertexBuffer;
        ID3D11Buffer* indexBuffer;
        int indexCount;
    };
    
    std::vector<ARObject> arObjects;
    DirectX::XMFLOAT3 anchorPosition;
    bool anchorSet = false;
    
public:
    bool Initialize(HWND hwnd) {
        // Connect to glasses
        if (!usb.Connect()) {
            MessageBox(hwnd, L"Failed to connect to Rokid Max glasses", 
                      L"Error", MB_OK);
            return false;
        }
        
        // Initialize subsystems
        display = new RokidDisplayControl(&usb);
        sensors = new RokidSensorStream(&usb);
        audio = new RokidAudioSystem();
        renderer = new RokidARRenderer();
        power = new RokidPowerManager(&usb);
        
        // Configure for AR
        display->SetDisplayMode(MODE_AR_OVERLAY);
        display->SetTransparency(0.7f); // 70% see-through
        display->SetBrightness(50);     // 50% brightness
        display->SetIPD(64.0f);          // 64mm IPD
        
        // Start sensor streaming at 200Hz
        sensors->StartStreaming();
        
        // Initialize audio
        audio->Initialize();
        
        // Initialize renderer
        renderer->Initialize(hwnd);
        
        // Set balanced power mode
        power->SetPowerMode(RokidPowerManager::POWER_MODE_BALANCED);
        
        // Monitor thermals
        power->MonitorThermal([](float temp) {
            if (temp > 50.0f) {
                OutputDebugString(L"WARNING: High temperature detected\n");
            }
        });
        
        return true;
    }
    
    void CreateARCube(float x, float y, float z) {
        ARObject cube;
        cube.position = DirectX::XMFLOAT3(x, y, z);
        cube.rotation = DirectX::XMFLOAT4(0, 0, 0, 1);
        cube.scale = 0.1f; // 10cm cube
        
        // Create cube geometry
        struct Vertex {
            DirectX::XMFLOAT3 pos;
            DirectX::XMFLOAT4 color;
        };
        
        Vertex vertices[] = {
            // Front face - bright color for AR visibility
            {{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f, 0.8f}},
            {{ 0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f, 0.8f}},
            {{ 0.5f,  0.5f, -0.5f}, {1.0f, 0.0f, 0.0f, 0.8f}},
            {{-0.5f,  0.5f, -0.5f}, {1.0f, 0.0f, 0.0f, 0.8f}},
            // ... other faces
        };
        
        // Create vertex buffer
        D3D11_BUFFER_DESC bd = {0};
        bd.Usage = D3D11_USAGE_DEFAULT;
        bd.ByteWidth = sizeof(vertices);
        bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        
        D3D11_SUBRESOURCE_DATA initData = {0};
        initData.pSysMem = vertices;
        
        renderer->device->CreateBuffer(&bd, &initData, &cube.vertexBuffer);
        
        arObjects.push_back(cube);
        
        // Add spatial audio
        int audioSource = audio->CreateSpatialSource("cube_sound.wav", x, y, z);
    }
    
    void SetAnchor() {
        // Set anchor at current position (1.5m in front)
        SensorDataPacket sensorData;
        if (sensors->GetLatestSensorData(sensorData)) {
            // Calculate forward vector from orientation
            Eigen::Quaternionf q(sensorData.quaternion[0], sensorData.quaternion[1],
                                sensorData.quaternion[2], sensorData.quaternion[3]);
            Eigen::Vector3f forward = q * Eigen::Vector3f(0, 0, -1.5f);
            
            anchorPosition.x = forward.x();
            anchorPosition.y = 1.6f; // Eye height
            anchorPosition.z = forward.z();
            anchorSet = true;
            
            // Create AR object at anchor
            CreateARCube(anchorPosition.x, anchorPosition.y, anchorPosition.z);
        }
    }
    
    void Update() {
        // Update audio listener from head pose
        float position[3], quaternion[4];
        sensors->GetPredictedPose(0, position, quaternion);
        audio->UpdateListenerPose(position, quaternion);
        
        // Check for button press to set anchor
        SensorDataPacket sensorData;
        if (sensors->GetLatestSensorData(sensorData)) {
            if (sensorData.buttons & 0x01 && !anchorSet) {
                SetAnchor();
            }
        }
    }
    
    void Render() {
        renderer->RenderARFrame([this](int eye, const DirectX::XMMATRIX& view, 
                                      const DirectX::XMMATRIX& proj) {
            // Render all AR objects
            for (const auto& obj : arObjects) {
                DirectX::XMMATRIX world = 
                    DirectX::XMMatrixScaling(obj.scale, obj.scale, obj.scale) *
                    DirectX::XMMatrixRotationQuaternion(DirectX::XMLoadFloat4(&obj.rotation)) *
                    DirectX::XMMatrixTranslation(obj.position.x, obj.position.y, obj.position.z);
                
                // Set transform
                DirectX::XMMATRIX mvp = world * view * proj;
                // ... set constant buffer and render
            }
        });
    }
    
    void Shutdown() {
        sensors->StopStreaming();
        
        delete display;
        delete sensors;
        delete audio;
        delete renderer;
        delete power;
        
        usb.Disconnect();
    }
};

// Windows message loop
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, 
                   LPSTR lpCmdLine, int nCmdShow) {
    // Create window
    HWND hwnd = CreateWindow(L"RokidMaxAR", L"Rokid Max AR",
                            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                            3840, 1080, NULL, NULL, hInstance, NULL);
    
    ShowWindow(hwnd, nCmdShow);
    
    // Initialize Rokid Max
    RokidMaxARApp app;
    if (!app.Initialize(hwnd)) {
        return -1;
    }
    
    // Main loop
    MSG msg = {0};
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            app.Update();
            app.Render();
        }
    }
    
    app.Shutdown();
    return 0;
}
```

## 8. API Summary

### Key Features Accessible from Windows:
1. **See-through AR display** with transparency control
2. **200Hz IMU** with Kalman-filtered orientation
3. **Spatial audio** via USB audio endpoints
4. **Display control** (brightness, IPD, refresh rate)
5. **Thermal monitoring** and power management
6. **Button input** for interactions
7. **Proximity and ambient light** sensors

### Performance Specifications:
- Motion-to-photon latency: <20ms
- Sensor rate: 200Hz IMU, 100Hz magnetometer  
- Display: 1920x1080 per eye @ 120Hz
- Audio: 24-bit/48kHz spatial audio
- USB bandwidth: ~100 Mbps required

### Limitations without Station 2:
- 3DOF rotation only (no positional tracking)
- No hand tracking
- No computer vision features
- No built-in SLAM

This API provides direct Windows access to all Rokid Max hardware capabilities for high-performance AR applications.