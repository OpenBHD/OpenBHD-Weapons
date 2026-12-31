HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObject) override {
    return d->QueryInterface(riid, ppvObject);
}
ULONG STDMETHODCALLTYPE AddRef() override { return d->AddRef(); }
ULONG STDMETHODCALLTYPE Release() override {
    auto refs = d->Release();
    if (!refs)
        delete this;
    return refs;
}
HRESULT STDMETHODCALLTYPE RegisterSoftwareDevice(void *pInitializeFunction) override {
    return d->RegisterSoftwareDevice(pInitializeFunction);
}
UINT STDMETHODCALLTYPE GetAdapterCount() override { return d->GetAdapterCount(); }
HRESULT STDMETHODCALLTYPE GetAdapterIdentifier(UINT Adapter, DWORD Flags,
                                               D3DADAPTER_IDENTIFIER8 *pIdentifier) override {
    return d->GetAdapterIdentifier(Adapter, Flags, pIdentifier);
}
UINT STDMETHODCALLTYPE GetAdapterModeCount(UINT Adapter) override {
    return d->GetAdapterModeCount(Adapter);
}
HRESULT STDMETHODCALLTYPE EnumAdapterModes(UINT Adapter, UINT Mode,
                                           D3DDISPLAYMODE *pMode) override {
    return d->EnumAdapterModes(Adapter, Mode, pMode);
}
HRESULT STDMETHODCALLTYPE GetAdapterDisplayMode(UINT Adapter, D3DDISPLAYMODE *pMode) override {
    return d->GetAdapterDisplayMode(Adapter, pMode);
}
HRESULT STDMETHODCALLTYPE CheckDeviceType(UINT Adapter, D3DDEVTYPE CheckType,
                                          D3DFORMAT DisplayFormat, D3DFORMAT BackBufferFormat,
                                          WINBOOL Windowed) override {
    return d->CheckDeviceType(Adapter, CheckType, DisplayFormat, BackBufferFormat, Windowed);
}
HRESULT STDMETHODCALLTYPE CheckDeviceFormat(UINT Adapter, D3DDEVTYPE DeviceType,
                                            D3DFORMAT AdapterFormat, DWORD Usage,
                                            D3DRESOURCETYPE RType, D3DFORMAT CheckFormat) override {
    return d->CheckDeviceFormat(Adapter, DeviceType, AdapterFormat, Usage, RType, CheckFormat);
}
HRESULT STDMETHODCALLTYPE CheckDeviceMultiSampleType(UINT Adapter, D3DDEVTYPE DeviceType,
                                                     D3DFORMAT SurfaceFormat, WINBOOL Windowed,
                                                     D3DMULTISAMPLE_TYPE MultiSampleType) override {
    return d->CheckDeviceMultiSampleType(Adapter, DeviceType, SurfaceFormat, Windowed,
                                         MultiSampleType);
}
HRESULT STDMETHODCALLTYPE CheckDepthStencilMatch(UINT Adapter, D3DDEVTYPE DeviceType,
                                                 D3DFORMAT AdapterFormat,
                                                 D3DFORMAT RenderTargetFormat,
                                                 D3DFORMAT DepthStencilFormat) override {
    return d->CheckDepthStencilMatch(Adapter, DeviceType, AdapterFormat, RenderTargetFormat,
                                     DepthStencilFormat);
}
HRESULT STDMETHODCALLTYPE GetDeviceCaps(UINT Adapter, D3DDEVTYPE DeviceType,
                                        D3DCAPS8 *pCaps) override {
    return d->GetDeviceCaps(Adapter, DeviceType, pCaps);
}
HMONITOR STDMETHODCALLTYPE GetAdapterMonitor(UINT Adapter) override {
    return d->GetAdapterMonitor(Adapter);
}
HRESULT STDMETHODCALLTYPE
CreateDevice(UINT Adapter, D3DDEVTYPE DeviceType, HWND hFocusWindow, DWORD BehaviorFlags,
             D3DPRESENT_PARAMETERS *pPresentationParameters,
             struct IDirect3DDevice8 **ppReturnedDeviceInterface) override {
    auto hr = d->CreateDevice(Adapter, DeviceType, hFocusWindow, BehaviorFlags,
                              pPresentationParameters, ppReturnedDeviceInterface);
    if (SUCCEEDED(hr))
        *ppReturnedDeviceInterface = new Device(*ppReturnedDeviceInterface);
    return hr;
}
