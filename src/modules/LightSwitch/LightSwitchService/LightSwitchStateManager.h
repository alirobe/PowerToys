#pragma once
#include "LightSwitchSettings.h"
#include "WebcamAmbientLightCapturer.h"
#include <optional>

// Represents runtime-only information (not saved in settings.json)
struct LightSwitchState
{
    ScheduleMode lastAppliedMode = ScheduleMode::Off;
    bool isManualOverride = false;
    bool isSystemLightActive = false;
    bool isAppsLightActive = false;
    bool isNightLightActive = false;
    int lastEvaluatedDay = -1;
    int lastTickMinutes = -1;

    // Derived, runtime-resolved times
    int effectiveLightMinutes = 0; // the boundary we actually act on
    int effectiveDarkMinutes = 0; // includes offsets if needed

    // Webcam ambient light state
    int lastWebcamCheckMinutes = -1;
    int lastWebcamSwitchTimes[2] = { -1, -1 };
    int webcamSwitchCount = 0;
    int webcamAmbientLightLevel = -1;
};

// The controller that reacts to settings changes, time ticks, and manual overrides.
class LightSwitchStateManager
{
public:
    LightSwitchStateManager();

    // Called when settings.json changes or stabilizes.
    void OnSettingsChanged();

    // Called every minute (from service worker tick).
    void OnTick();

    // Called when manual override is toggled (via shortcut or system change).
    void OnManualOverride();

    // Called when night light changes in windows settings
    void OnNightLightChange();

    // Initial sync at startup to align internal state with system theme
    void SyncInitialThemeState();

    // Accessor for current state (optional, for debugging or telemetry)
    const LightSwitchState& GetState() const { return _state; }

private:
    LightSwitchState _state;
    std::mutex _stateMutex;
    std::unique_ptr<WebcamAmbientLightCapturer> _webcamCapturer;

    void EvaluateAndApplyIfNeeded();
    bool CoordinatesAreValid(const std::wstring& lat, const std::wstring& lon);
    int CheckWebcamAmbientLight();

    // Notify PowerDisplay module about theme change to apply display profiles
    void NotifyPowerDisplay(bool isLight);

    bool WouldExceedSwitchLimit(int nowMinutes);
    void RecordWebcamSwitch(int nowMinutes);
};
