#include "WebcamAmbientLightCapturer.h"
#include <logger.h>
#include <vector>
#include <algorithm>

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")

WebcamAmbientLightCapturer::WebcamAmbientLightCapturer()
{
    HRESULT hr = MFStartup(MF_VERSION);
    if (SUCCEEDED(hr))
    {
        m_mfStarted = true;
    }
    else
    {
        Logger::error(L"[WebcamAmbientLightCapturer] MFStartup failed: 0x{:08X}", hr);
    }
}

WebcamAmbientLightCapturer::~WebcamAmbientLightCapturer()
{
    if (m_mfStarted)
    {
        MFShutdown();
    }
}

bool WebcamAmbientLightCapturer::IsCameraAvailable()
{
    IMFAttributes* pConfig = nullptr;
    HRESULT hr = MFCreateAttributes(&pConfig, 1);
    if (FAILED(hr))
        return false;

    hr = pConfig->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE, MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID);
    if (FAILED(hr))
    {
        pConfig->Release();
        return false;
    }

    IMFActivate** ppDevices = nullptr;
    UINT32 count = 0;
    hr = MFEnumDeviceSources(pConfig, &ppDevices, &count);

    bool available = false;
    if (SUCCEEDED(hr) && count > 0)
    {
        available = true;
        for (UINT32 i = 0; i < count; i++)
            ppDevices[i]->Release();
        CoTaskMemFree(ppDevices);
    }

    pConfig->Release();
    return available;
}

int WebcamAmbientLightCapturer::CaptureAmbientLight()
{
    if (!m_mfStarted)
    {
        Logger::error(L"[WebcamAmbientLightCapturer] MF not started, cannot capture.");
        return -1;
    }

    int averageLuminance = -1;

    IMFAttributes* pConfig = nullptr;
    IMFActivate** ppDevices = nullptr;
    IMFMediaSource* pSource = nullptr;
    IMFSourceReader* pReader = nullptr;

    HRESULT hr = MFCreateAttributes(&pConfig, 1);
    if (FAILED(hr))
        goto cleanup;

    hr = pConfig->SetGUID(MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE, MF_DEVSOURCE_ATTRIBUTE_SOURCE_TYPE_VIDCAP_GUID);
    if (FAILED(hr))
        goto cleanup;

    UINT32 deviceCount = 0;
    hr = MFEnumDeviceSources(pConfig, &ppDevices, &deviceCount);
    if (FAILED(hr) || deviceCount == 0)
    {
        if (ppDevices)
        {
            for (UINT32 i = 0; i < deviceCount; i++)
                ppDevices[i]->Release();
            CoTaskMemFree(ppDevices);
            ppDevices = nullptr;
        }
        Logger::info(L"[WebcamAmbientLightCapturer] No video capture devices found.");
        goto cleanup;
    }

    hr = ppDevices[0]->ActivateObject(IID_PPV_ARGS(&pSource));
    for (UINT32 i = 0; i < deviceCount; i++)
        ppDevices[i]->Release();
    CoTaskMemFree(ppDevices);
    ppDevices = nullptr;

    if (FAILED(hr))
    {
        Logger::error(L"[WebcamAmbientLightCapturer] Failed to activate default camera: 0x{:08X}", hr);
        goto cleanup;
    }

    hr = MFCreateSourceReaderFromMediaSource(pSource, nullptr, &pReader);
    pSource->Release();
    pSource = nullptr;

    if (FAILED(hr))
    {
        Logger::error(L"[WebcamAmbientLightCapturer] Failed to create source reader: 0x{:08X}", hr);
        goto cleanup;
    }

    IMFMediaType* pType = nullptr;
    hr = MFCreateMediaType(&pType);
    if (FAILED(hr))
        goto cleanup;

    pType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    pType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12);

    hr = MFSetAttributeSize(pType, MF_MT_FRAME_SIZE, 320, 240);
    if (FAILED(hr))
    {
        pType->Release();
        goto cleanup;
    }

    hr = pReader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, nullptr, pType);
    pType->Release();

    if (FAILED(hr))
    {
        Logger::warn(L"[WebcamAmbientLightCapturer] Could not set NV12 at 320x240; trying with current media type.");
    }

    IMFSample* pSample = nullptr;
    DWORD dwStreamIndex, dwFlags;
    LONGLONG llTimestamp;

    hr = pReader->ReadSample(
        MF_SOURCE_READER_FIRST_VIDEO_STREAM,
        0,
        &dwStreamIndex,
        &dwFlags,
        &llTimestamp,
        &pSample);

    if (FAILED(hr) || !pSample)
    {
        Logger::error(L"[WebcamAmbientLightCapturer] ReadSample failed: 0x{:08X}", hr);
        goto cleanup;
    }

    if (dwFlags & MF_SOURCE_READERF_ENDOFSTREAM)
    {
        pSample->Release();
        Logger::warn(L"[WebcamAmbientLightCapturer] End of stream reached.");
        goto cleanup;
    }

    IMFMediaBuffer* pBuffer = nullptr;
    hr = pSample->ConvertToContiguousBuffer(&pBuffer);
    pSample->Release();
    pSample = nullptr;

    if (FAILED(hr))
    {
        Logger::error(L"[WebcamAmbientLightCapturer] ConvertToContiguousBuffer failed: 0x{:08X}", hr);
        goto cleanup;
    }

    BYTE* pData = nullptr;
    DWORD maxLength = 0, currentLength = 0;
    hr = pBuffer->Lock(&pData, &maxLength, &currentLength);

    if (SUCCEEDED(hr) && pData && currentLength > 0)
    {
        DWORD yPlaneSize = 320 * 240;
        if (currentLength >= yPlaneSize)
        {
            unsigned long long sum = 0;
            for (DWORD i = 0; i < yPlaneSize; i++)
            {
                sum += pData[i];
            }
            averageLuminance = static_cast<int>(sum / yPlaneSize);
        }
        else
        {
            unsigned long long sum = 0;
            for (DWORD i = 0; i < currentLength; i++)
            {
                sum += pData[i];
            }
            averageLuminance = static_cast<int>(sum / currentLength);
        }
    }

    pBuffer->Unlock();
    pBuffer->Release();

cleanup:
    if (pReader)
        pReader->Release();
    if (pSource)
        pSource->Release();
    if (pConfig)
        pConfig->Release();

    return averageLuminance;
}
