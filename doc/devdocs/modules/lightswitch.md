# Light Switch

[Public Overview – Microsoft Learn](https://learn.microsoft.com/en-us/windows/powertoys/light-switch)

## Quick Links

* [All Issues](https://github.com/microsoft/PowerToys/issues?q=is%3Aissue%20state%3Aopen%20label%3AProduct-LightSwitch)
* [Bugs](https://github.com/microsoft/PowerToys/issues?q=is%3Aissue%20state%3Aopen%20label%3AProduct-LightSwitch%20label%3AIssue-Bug)
* [Pull Requests](https://github.com/microsoft/PowerToys/pulls?q=is%3Apr+is%3Aopen+label%3AProduct-LightSwitch)

## Overview

The **Light Switch** module lets users automatically transition between light and dark mode using a timed schedule, geolocation-based sunrise/sunset, Windows Night Light tracking, or a keyboard shortcut. In Sunset to Sunrise mode, webcam refinement can override to dark mode when a room is darker than expected (e.g. curtains closed).

## Features

* Set custom times to start and stop dark mode.
* Use geolocation to determine local sunrise and sunset times.
* Follow Windows Night Light state to trigger theme changes.
* In Sunset to Sunrise mode, optionally use the webcam to check room brightness during daylight and override to dark when the room is dim (curtains closed, dark weather).
* Apply offsets in sunrise mode (e.g., 15 minutes before sunset).
* Quickly toggle between modes with a keyboard shortcut (`Ctrl+Shift+Win+D` by default).
* Anti-flapping bias (configurable) prevents excessive switching when using webcam refinement.
* Integration with PowerDisplay for automatic monitor profile switching based on theme.
* Choose whether theme changes apply to:

  * Apps only
  * System only
  * Both apps and system

## Architecture

### Main Components

* **Shortcut/Hotkey**
  Listens for a hotkey event. Calling `onHotkey()` flips the theme flags.

  > **Note:** Using the shortcut overrides the current schedule until the next transition event.

* **LightSwitchService.cpp**
  is the heart beat of the module. Controls ticking every minute and depending on user actions (manual override, settings changing, etc) triggers the state manager to perform the corresponding operation.
  
* **LightSwitchStateManager.cpp**
  handles updating the state based on the signals sent by LightSwitchService.
  
* **SettingsXAML/LightSwitch**
  Provides the settings UI for configuring schedules, syncing location, webcam refinement settings, PowerDisplay profile integration, and customizing shortcuts.

* **Settings.UI/ViewModels/LightSwitchViewModel.cs**
  Handles updates to the settings file and communicates changes to the front end.

* **modules/LightSwitch/Tests**
  Contains UI tests that verify interactions between the settings UI, system state, and `settings.json`.

### Data Flow

1. User configures settings in the UI (default: manual mode, light mode from 06:00–18:00).
2. Every minute, the service checks the time.

   * For time-based modes (Fixed Hours, Sunset to Sunrise), if it matches a threshold, the service applies the theme and returns to sleep.
   * For Night Light mode, a registry observer watches the Night Light key and triggers theme changes reactively.
   * For Sunset to Sunrise mode with webcam refinement enabled, the service checks the webcam during daylight hours at configurable intervals. If the room luminance is below threshold, it overrides to dark mode (e.g. curtains closed). The webcam is never accessed at night, preserving both privacy and correctness.
3. At **midnight**, when in *Sunrise to Sunset* mode, the service updates daily sunrise and sunset times.
4. If the machine was asleep during a scheduled event, the service applies the correct settings at the next check.
5. For webcam refinement, an anti-flapping mechanism prevents more than a configurable number of switches per hour (default: 2).

## User Interface

The module's settings are exposed in the PowerToys Settings UI. Options include:

* Shortcut customization
* Mode selection (Off, Fixed Hours, Sunset to Sunrise, Follow Night Light)
* Manual start/stop times (manual mode only)
* Automatic sunrise/sunset calculation (location-based)
* Time offsets (sunrise mode)
* Webcam refinement (Sunset to Sunrise mode): ambient light threshold (0-255), check interval (minutes, default 5), max switches per hour (anti-flapping, default 2)
* Target scope (system, apps, or both)
* PowerDisplay profile integration (automatically apply monitor profiles with theme changes)

## Development Environment Setup

### Prerequisites

* Visual Studio 2019 or later
* Windows 10 SDK
* PowerToys repository cloned from GitHub

### Building and Testing

1. Clone the repo:

   ```sh
   git clone https://github.com/microsoft/PowerToys.git
   ```
2. Initialize submodules:

   ```sh
   git submodule update --init --recursive
   ```
3. Build the solution:

   ```sh
   msbuild -restore -p:RestorePackagesConfig=true -p:Platform=ARM64 -m PowerToys.slnx
   ```

   > Note: This may take some time.
4. Set `runner` as the startup project and press **F5**.
5. Enable Light Switch in PowerToys Settings.
6. To debug the service:

   * Press `Ctrl+Alt+P` or go to **Debug > Attach to Process**.
   * Select `LightSwitchService.exe` and click **Attach**.
   * You can now set breakpoints in the service files.
7. To debug the Settings UI:

   * Set the startup project to `PowerToys.Settings` and press **F5**.
   * Note: Light Switch settings will not persist in this mode (they depend on the service executable).
   * Alternatively, you can attach `PowerToys.Settings.exe` to the debugger while `runner` is running to test the full flow with breakpoints.
