#pragma once

// D3D12 Device Removed Extended Data: after a device loss, the log gets the
// faulting GPU address with the objects that lived there and the command lists
// the GPU had not finished. Set LO_D3D12_DRED=1 before launch
// to request breadcrumbs and page fault tracking independently of logging.
#ifdef _WIN32
struct ID3D12Device;
#endif

namespace gpu::dred
{
#ifdef _WIN32
    // Before the D3D12 device is created; later calls have no effect on it.
    void ConfigureBeforeDeviceCreation();
    bool Enabled();
    // Once per process, and only for a removed device.
    void LogRemovedDevice(ID3D12Device* device);
#else
    inline bool Enabled() { return false; }
#endif
}
