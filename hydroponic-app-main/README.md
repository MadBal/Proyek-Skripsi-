# Hydroponic Controller

A Flutter-based mobile application for monitoring and controlling hydroponic systems remotely via MQTT and Firebase.

## Features

- **Real-time Monitoring** - View pH, TDS, temperature, water capacity, and plant phase
- **Control Panel** - Control nutrient valve, water valve, and operating mode
- **Data Visualization** - Charts for analyzing sensor data over time
- **Multi-device Support** - Works on Android, iOS, and Web
- **MQTT Integration** - Real-time communication with hydroponic hardware
- **Firebase Backend** - Cloud data storage and synchronization
- **Dark/Light Theme** - Toggle between themes based on preference

## Tech Stack

| Category | Technology |
|----------|------------|
| Framework | Flutter 3.x |
| Language | Dart |
| State Management | Provider |
| Communication | MQTT (mqtt_client) |
| Backend | Firebase (Realtime Database) |
| Charts | fl_chart |
| Local Storage | SharedPreferences |

## Project Structure

```
lib/
├── main.dart                          # App entry point
├── data/
│   ├── models/
│   │   └── hydroponic_data.dart       # Data model for sensor readings
│   └── services/
│       ├── mqtt_service.dart          # MQTT connection & messaging
│       ├── firebase_service.dart      # Firebase database operations
│       └── local_storage_service.dart # Local data persistence
└── presentation/
    ├── core/
    │   ├── main_screen.dart           # Main navigation shell
    │   ├── app_theme.dart             # Theme configuration
    │   └── theme_provider.dart        # Theme state management
    └── screens/
        ├── monitoring/                # Real-time sensor data
        ├── control/                   # System control panel
        ├── graphics/                  # Data visualization
        └── settings/                  # App configuration
```

## MQTT Configuration

### Default Broker Settings

| Parameter | Default Value |
|-----------|---------------|
| Broker | broker.emqx.io |
| Port | 1883 |
| Username | hydrogreen_user |
| Password | (configurable) |

### MQTT Topics

| Topic | Direction | Description |
|-------|-----------|-------------|
| `hydroponic/iqbal/status` | Subscribe | Sensor data from hardware |
| `hydroponic/iqbal/cmd` | Publish | Control commands to hardware |

### Expected Data Format (JSON)

```json
{
  "ph": 6.5,
  "tds": 800,
  "suhu": 25.0,
  "kapasitas": 80,
  "fase": "Vegetatif",
  "mode": "Auto",
  "namaTanaman": "Selada",
  "valveNtr": "ON",
  "valveWtr": "OFF",
  "timestamp": "2024-01-15T10:30:00Z"
}
```

## Firebase Setup

1. Create a Firebase project at [console.firebase.google.com](https://console.firebase.google.com)
2. Add Android/iOS/Web app to your Firebase project
3. Download `google-services.json` (Android) or `GoogleService-Info.plist` (iOS)
4. Enable **Realtime Database** in Firebase Console
5. Configure security rules (allow read/write for development)

## Getting Started

### Prerequisites

- Flutter SDK 3.x
- Dart SDK 3.x
- Android Studio / VS Code with Flutter extension

### Installation

```bash
# Clone the repository
git clone <repository-url>
cd hydroponic_controller

# Install dependencies
flutter pub get

# Run the app
flutter run
```

### Build Commands

```bash
# Debug build
flutter build apk --debug

# Release build (Android)
flutter build apk --release

# iOS build
flutter build ios --release

# Web build
flutter build web
```

## Configuration

### App Settings (In-App)

- **MQTT Broker**: Configure broker URL and port
- **MQTT Credentials**: Username and password
- **Theme**: Light/Dark mode toggle
- **Plant Name**: Set current plant being monitored

### Android Configuration

Update `android/app/build.gradle`:
```gradle
defaultConfig {
    applicationId "com.example.hydroponic_controller"
    minSdkVersion 21
    targetSdkVersion 34
}
```

### iOS Configuration

Minimum deployment target: iOS 12.0

## Screens

1. **Monitoring Screen** - Displays real-time sensor data (pH, TDS, Temperature, Capacity)
2. **Control Screen** - Manual control for valves and operating modes
3. **Graphics Screen** - Historical data charts using fl_chart
4. **Settings Screen** - MQTT configuration and app preferences

## Dependencies

See `pubspec.yaml` for complete dependency list:

- `mqtt_client: ^10.11.1` - MQTT client
- `firebase_core: ^4.3.0` - Firebase initialization
- `firebase_database: ^12.1.1` - Realtime database
- `provider: ^6.1.5` - State management
- `fl_chart: ^1.1.1` - Charts
- `shared_preferences: ^2.5.3` - Local storage

## Troubleshooting

### MQTT Connection Issues
- Verify broker URL and port
- Check network/internet connectivity
- Ensure MQTT credentials are correct
- Check firewall settings

### Firebase Issues
- Verify `google-services.json` is in correct location
- Check Firebase project configuration
- Ensure Realtime Database is enabled

### Build Errors
- Run `flutter clean` and `flutter pub get`
- Verify Flutter and Dart SDK versions
- Check Android SDK configuration

## License

This project is for educational and personal use.
