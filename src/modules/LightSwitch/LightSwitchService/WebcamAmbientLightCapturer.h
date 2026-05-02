#pragma once
#include <cstdint>
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

class WebcamAmbientLightCapturer
{
public:
    WebcamAmbientLightCapturer();
    ~WebcamAmbientLightCapturer();

    int CaptureAmbientLight();

    static bool IsCameraAvailable();

private:
    bool m_mfStarted = false;
};
