HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObject) override {
    return d->QueryInterface(riid, ppvObject);
}
ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&references); }
ULONG STDMETHODCALLTYPE Release() override {
    auto refs = InterlockedDecrement(&references);
    if (!refs) {
        reset();
        d->Release();
        delete this;
    };
    return refs;
}
HRESULT STDMETHODCALLTYPE TestCooperativeLevel() override { return d->TestCooperativeLevel(); }
UINT STDMETHODCALLTYPE GetAvailableTextureMem() override { return d->GetAvailableTextureMem(); }
HRESULT STDMETHODCALLTYPE ResourceManagerDiscardBytes(DWORD Bytes) override {
    return d->ResourceManagerDiscardBytes(Bytes);
}
HRESULT STDMETHODCALLTYPE GetDirect3D(IDirect3D8 **ppD3D8) override {
    return d->GetDirect3D(ppD3D8);
}
HRESULT STDMETHODCALLTYPE GetDeviceCaps(D3DCAPS8 *pCaps) override {
    return d->GetDeviceCaps(pCaps);
}
HRESULT STDMETHODCALLTYPE GetDisplayMode(D3DDISPLAYMODE *pMode) override {
    return d->GetDisplayMode(pMode);
}
HRESULT STDMETHODCALLTYPE
GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS *pParameters) override {
    return d->GetCreationParameters(pParameters);
}
HRESULT STDMETHODCALLTYPE SetCursorProperties(UINT XHotSpot, UINT YHotSpot,
                                              IDirect3DSurface8 *pCursorBitmap) override {
    return d->SetCursorProperties(XHotSpot, YHotSpot, pCursorBitmap);
}
void STDMETHODCALLTYPE SetCursorPosition(UINT XScreenSpace, UINT YScreenSpace,
                                         DWORD Flags) override {
    return d->SetCursorPosition(XScreenSpace, YScreenSpace, Flags);
}
WINBOOL STDMETHODCALLTYPE ShowCursor(WINBOOL bShow) override { return d->ShowCursor(bShow); }
HRESULT STDMETHODCALLTYPE CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS *pPresentationParameters,
                                                    IDirect3DSwapChain8 **pSwapChain) override {
    return d->CreateAdditionalSwapChain(pPresentationParameters, pSwapChain);
}
HRESULT STDMETHODCALLTYPE Reset(D3DPRESENT_PARAMETERS *pPresentationParameters) override {
    reset();
    return d->Reset(pPresentationParameters);
}
HRESULT STDMETHODCALLTYPE Present(const RECT *src_rect, const RECT *dst_rect,
                                  HWND dst_window_override, const RGNDATA *dirty_region) override {
    present();
    return d->Present(src_rect, dst_rect, dst_window_override, dirty_region);
}
HRESULT STDMETHODCALLTYPE GetBackBuffer(UINT BackBuffer, D3DBACKBUFFER_TYPE Type,
                                        IDirect3DSurface8 **ppBackBuffer) override {
    return d->GetBackBuffer(BackBuffer, Type, ppBackBuffer);
}
HRESULT STDMETHODCALLTYPE GetRasterStatus(D3DRASTER_STATUS *pRasterStatus) override {
    return d->GetRasterStatus(pRasterStatus);
}
void STDMETHODCALLTYPE SetGammaRamp(DWORD flags, const D3DGAMMARAMP *ramp) override {
    return d->SetGammaRamp(flags, ramp);
}
void STDMETHODCALLTYPE GetGammaRamp(D3DGAMMARAMP *pRamp) override { return d->GetGammaRamp(pRamp); }
HRESULT STDMETHODCALLTYPE CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage,
                                        D3DFORMAT Format, D3DPOOL Pool,
                                        IDirect3DTexture8 **ppTexture) override {
    return d->CreateTexture(Width, Height, Levels, Usage, Format, Pool, ppTexture);
}
HRESULT STDMETHODCALLTYPE CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels,
                                              DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
                                              IDirect3DVolumeTexture8 **ppVolumeTexture) override {
    return d->CreateVolumeTexture(Width, Height, Depth, Levels, Usage, Format, Pool,
                                  ppVolumeTexture);
}
HRESULT STDMETHODCALLTYPE CreateCubeTexture(UINT EdgeLength, UINT Levels, DWORD Usage,
                                            D3DFORMAT Format, D3DPOOL Pool,
                                            IDirect3DCubeTexture8 **ppCubeTexture) override {
    return d->CreateCubeTexture(EdgeLength, Levels, Usage, Format, Pool, ppCubeTexture);
}
HRESULT STDMETHODCALLTYPE CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool,
                                             IDirect3DVertexBuffer8 **ppVertexBuffer) override {
    return d->CreateVertexBuffer(Length, Usage, FVF, Pool, ppVertexBuffer);
}
HRESULT STDMETHODCALLTYPE CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format,
                                            D3DPOOL Pool,
                                            IDirect3DIndexBuffer8 **ppIndexBuffer) override {
    return d->CreateIndexBuffer(Length, Usage, Format, Pool, ppIndexBuffer);
}
HRESULT STDMETHODCALLTYPE CreateRenderTarget(UINT Width, UINT Height, D3DFORMAT Format,
                                             D3DMULTISAMPLE_TYPE MultiSample, WINBOOL Lockable,
                                             IDirect3DSurface8 **ppSurface) override {
    return d->CreateRenderTarget(Width, Height, Format, MultiSample, Lockable, ppSurface);
}
HRESULT STDMETHODCALLTYPE CreateDepthStencilSurface(UINT Width, UINT Height, D3DFORMAT Format,
                                                    D3DMULTISAMPLE_TYPE MultiSample,
                                                    IDirect3DSurface8 **ppSurface) override {
    return d->CreateDepthStencilSurface(Width, Height, Format, MultiSample, ppSurface);
}
HRESULT STDMETHODCALLTYPE CreateImageSurface(UINT Width, UINT Height, D3DFORMAT Format,
                                             IDirect3DSurface8 **ppSurface) override {
    return d->CreateImageSurface(Width, Height, Format, ppSurface);
}
HRESULT STDMETHODCALLTYPE CopyRects(IDirect3DSurface8 *src_surface, const RECT *src_rects,
                                    UINT rect_count, IDirect3DSurface8 *dst_surface,
                                    const POINT *dst_points) override {
    return d->CopyRects(src_surface, src_rects, rect_count, dst_surface, dst_points);
}
HRESULT STDMETHODCALLTYPE UpdateTexture(IDirect3DBaseTexture8 *pSourceTexture,
                                        IDirect3DBaseTexture8 *pDestinationTexture) override {
    return d->UpdateTexture(pSourceTexture, pDestinationTexture);
}
HRESULT STDMETHODCALLTYPE GetFrontBuffer(IDirect3DSurface8 *pDestSurface) override {
    return d->GetFrontBuffer(pDestSurface);
}
HRESULT STDMETHODCALLTYPE SetRenderTarget(IDirect3DSurface8 *pRenderTarget,
                                          IDirect3DSurface8 *pNewZStencil) override {
    return d->SetRenderTarget(pRenderTarget, pNewZStencil);
}
HRESULT STDMETHODCALLTYPE GetRenderTarget(IDirect3DSurface8 **ppRenderTarget) override {
    return d->GetRenderTarget(ppRenderTarget);
}
HRESULT STDMETHODCALLTYPE GetDepthStencilSurface(IDirect3DSurface8 **ppZStencilSurface) override {
    return d->GetDepthStencilSurface(ppZStencilSurface);
}
HRESULT STDMETHODCALLTYPE BeginScene() override { return d->BeginScene(); }
HRESULT STDMETHODCALLTYPE EndScene() override { camera.finish(d);return d->EndScene(); }
HRESULT STDMETHODCALLTYPE Clear(DWORD rect_count, const D3DRECT *rects, DWORD flags, D3DCOLOR color,
                                float z, DWORD stencil) override {
    clear(flags, color);
    return d->Clear(rect_count, rects, flags, color, z, stencil);
}
HRESULT STDMETHODCALLTYPE SetTransform(D3DTRANSFORMSTATETYPE state,
                                       const D3DMATRIX *matrix) override {
    return d->SetTransform(state, matrix);
}
HRESULT STDMETHODCALLTYPE GetTransform(D3DTRANSFORMSTATETYPE State, D3DMATRIX *pMatrix) override {
    return d->GetTransform(State, pMatrix);
}
HRESULT STDMETHODCALLTYPE MultiplyTransform(D3DTRANSFORMSTATETYPE state,
                                            const D3DMATRIX *matrix) override {
    return d->MultiplyTransform(state, matrix);
}
HRESULT STDMETHODCALLTYPE SetViewport(const D3DVIEWPORT8 *viewport) override {
    return d->SetViewport(viewport);
}
HRESULT STDMETHODCALLTYPE GetViewport(D3DVIEWPORT8 *pViewport) override {
    return d->GetViewport(pViewport);
}
HRESULT STDMETHODCALLTYPE SetMaterial(const D3DMATERIAL8 *material) override {
    return d->SetMaterial(material);
}
HRESULT STDMETHODCALLTYPE GetMaterial(D3DMATERIAL8 *pMaterial) override {
    return d->GetMaterial(pMaterial);
}
HRESULT STDMETHODCALLTYPE SetLight(DWORD index, const D3DLIGHT8 *light) override {
    return d->SetLight(index, light);
}
HRESULT STDMETHODCALLTYPE GetLight(DWORD Index, D3DLIGHT8 *pLight) override {
    return d->GetLight(Index, pLight);
}
HRESULT STDMETHODCALLTYPE LightEnable(DWORD Index, WINBOOL Enable) override {
    return d->LightEnable(Index, Enable);
}
HRESULT STDMETHODCALLTYPE GetLightEnable(DWORD Index, WINBOOL *pEnable) override {
    return d->GetLightEnable(Index, pEnable);
}
HRESULT STDMETHODCALLTYPE SetClipPlane(DWORD index, const float *plane) override {
    return d->SetClipPlane(index, plane);
}
HRESULT STDMETHODCALLTYPE GetClipPlane(DWORD Index, float *pPlane) override {
    return d->GetClipPlane(Index, pPlane);
}
HRESULT STDMETHODCALLTYPE SetRenderState(D3DRENDERSTATETYPE State, DWORD Value) override {
    return d->SetRenderState(State, Value);
}
HRESULT STDMETHODCALLTYPE GetRenderState(D3DRENDERSTATETYPE State, DWORD *pValue) override {
    return d->GetRenderState(State, pValue);
}
HRESULT STDMETHODCALLTYPE BeginStateBlock() override { return d->BeginStateBlock(); }
HRESULT STDMETHODCALLTYPE EndStateBlock(DWORD *pToken) override { return d->EndStateBlock(pToken); }
HRESULT STDMETHODCALLTYPE ApplyStateBlock(DWORD Token) override {
    return d->ApplyStateBlock(Token);
}
HRESULT STDMETHODCALLTYPE CaptureStateBlock(DWORD Token) override {
    return d->CaptureStateBlock(Token);
}
HRESULT STDMETHODCALLTYPE DeleteStateBlock(DWORD Token) override {
    return d->DeleteStateBlock(Token);
}
HRESULT STDMETHODCALLTYPE CreateStateBlock(D3DSTATEBLOCKTYPE Type, DWORD *pToken) override {
    return d->CreateStateBlock(Type, pToken);
}
HRESULT STDMETHODCALLTYPE SetClipStatus(const D3DCLIPSTATUS8 *clip_status) override {
    return d->SetClipStatus(clip_status);
}
HRESULT STDMETHODCALLTYPE GetClipStatus(D3DCLIPSTATUS8 *pClipStatus) override {
    return d->GetClipStatus(pClipStatus);
}
HRESULT STDMETHODCALLTYPE GetTexture(DWORD Stage, IDirect3DBaseTexture8 **ppTexture) override {
    return d->GetTexture(Stage, ppTexture);
}
HRESULT STDMETHODCALLTYPE SetTexture(DWORD Stage, IDirect3DBaseTexture8 *pTexture) override {
    return d->SetTexture(Stage, pTexture);
}
HRESULT STDMETHODCALLTYPE GetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type,
                                               DWORD *pValue) override {
    return d->GetTextureStageState(Stage, Type, pValue);
}
HRESULT STDMETHODCALLTYPE SetTextureStageState(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type,
                                               DWORD Value) override {
    return d->SetTextureStageState(Stage, Type, Value);
}
HRESULT STDMETHODCALLTYPE ValidateDevice(DWORD *pNumPasses) override {
    return d->ValidateDevice(pNumPasses);
}
HRESULT STDMETHODCALLTYPE GetInfo(DWORD DevInfoID, void *pDevInfoStruct,
                                  DWORD DevInfoStructSize) override {
    return d->GetInfo(DevInfoID, pDevInfoStruct, DevInfoStructSize);
}
HRESULT STDMETHODCALLTYPE SetPaletteEntries(UINT palette_idx,
                                            const PALETTEENTRY *entries) override {
    return d->SetPaletteEntries(palette_idx, entries);
}
HRESULT STDMETHODCALLTYPE GetPaletteEntries(UINT PaletteNumber, PALETTEENTRY *pEntries) override {
    return d->GetPaletteEntries(PaletteNumber, pEntries);
}
HRESULT STDMETHODCALLTYPE SetCurrentTexturePalette(UINT PaletteNumber) override {
    return d->SetCurrentTexturePalette(PaletteNumber);
}
HRESULT STDMETHODCALLTYPE GetCurrentTexturePalette(UINT *PaletteNumber) override {
    return d->GetCurrentTexturePalette(PaletteNumber);
}
HRESULT STDMETHODCALLTYPE DrawPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex,
                                        UINT PrimitiveCount) override {
    return draw("Primitive", PrimitiveCount,
                [=]() { return d->DrawPrimitive(PrimitiveType, StartVertex, PrimitiveCount); });
}
HRESULT STDMETHODCALLTYPE DrawIndexedPrimitive(D3DPRIMITIVETYPE PrimitiveType, UINT minIndex,
                                               UINT NumVertices, UINT startIndex,
                                               UINT primCount) override {
    return draw("IndexedPrimitive", primCount, [=]() {
        return d->DrawIndexedPrimitive(PrimitiveType, minIndex, NumVertices, startIndex, primCount);
    });
}
HRESULT STDMETHODCALLTYPE DrawPrimitiveUP(D3DPRIMITIVETYPE primitive_type, UINT primitive_count,
                                          const void *data, UINT stride) override {
    return draw("PrimitiveUP", primitive_count, [=]() {
        return d->DrawPrimitiveUP(primitive_type, primitive_count, data, stride);
    });
}
HRESULT STDMETHODCALLTYPE DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE primitive_type,
                                                 UINT min_vertex_idx, UINT vertex_count,
                                                 UINT primitive_count, const void *index_data,
                                                 D3DFORMAT index_format, const void *data,
                                                 UINT stride) override {
    return draw("IndexedPrimitiveUP", primitive_count, [=]() {
        return d->DrawIndexedPrimitiveUP(primitive_type, min_vertex_idx, vertex_count,
                                         primitive_count, index_data, index_format, data, stride);
    });
}
HRESULT STDMETHODCALLTYPE ProcessVertices(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount,
                                          IDirect3DVertexBuffer8 *pDestBuffer,
                                          DWORD Flags) override {
    return d->ProcessVertices(SrcStartIndex, DestIndex, VertexCount, pDestBuffer, Flags);
}
HRESULT STDMETHODCALLTYPE CreateVertexShader(const DWORD *declaration, const DWORD *byte_code,
                                             DWORD *shader, DWORD usage) override {
    return d->CreateVertexShader(declaration, byte_code, shader, usage);
}
HRESULT STDMETHODCALLTYPE SetVertexShader(DWORD Handle) override {
    return d->SetVertexShader(Handle);
}
HRESULT STDMETHODCALLTYPE GetVertexShader(DWORD *pHandle) override {
    return d->GetVertexShader(pHandle);
}
HRESULT STDMETHODCALLTYPE DeleteVertexShader(DWORD Handle) override {
    return d->DeleteVertexShader(Handle);
}
HRESULT STDMETHODCALLTYPE SetVertexShaderConstant(DWORD reg_idx, const void *data,
                                                  DWORD count) override {
    return d->SetVertexShaderConstant(reg_idx, data, count);
}
HRESULT STDMETHODCALLTYPE GetVertexShaderConstant(DWORD Register, void *pConstantData,
                                                  DWORD ConstantCount) override {
    return d->GetVertexShaderConstant(Register, pConstantData, ConstantCount);
}
HRESULT STDMETHODCALLTYPE GetVertexShaderDeclaration(DWORD Handle, void *pData,
                                                     DWORD *pSizeOfData) override {
    return d->GetVertexShaderDeclaration(Handle, pData, pSizeOfData);
}
HRESULT STDMETHODCALLTYPE GetVertexShaderFunction(DWORD Handle, void *pData,
                                                  DWORD *pSizeOfData) override {
    return d->GetVertexShaderFunction(Handle, pData, pSizeOfData);
}
HRESULT STDMETHODCALLTYPE SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer8 *pStreamData,
                                          UINT Stride) override {
    return d->SetStreamSource(StreamNumber, pStreamData, Stride);
}
HRESULT STDMETHODCALLTYPE GetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer8 **ppStreamData,
                                          UINT *pStride) override {
    return d->GetStreamSource(StreamNumber, ppStreamData, pStride);
}
HRESULT STDMETHODCALLTYPE SetIndices(IDirect3DIndexBuffer8 *pIndexData,
                                     UINT BaseVertexIndex) override {
    return d->SetIndices(pIndexData, BaseVertexIndex);
}
HRESULT STDMETHODCALLTYPE GetIndices(IDirect3DIndexBuffer8 **ppIndexData,
                                     UINT *pBaseVertexIndex) override {
    return d->GetIndices(ppIndexData, pBaseVertexIndex);
}
HRESULT STDMETHODCALLTYPE CreatePixelShader(const DWORD *byte_code, DWORD *shader) override {
    return d->CreatePixelShader(byte_code, shader);
}
HRESULT STDMETHODCALLTYPE SetPixelShader(DWORD Handle) override {
    return d->SetPixelShader(Handle);
}
HRESULT STDMETHODCALLTYPE GetPixelShader(DWORD *pHandle) override {
    return d->GetPixelShader(pHandle);
}
HRESULT STDMETHODCALLTYPE DeletePixelShader(DWORD Handle) override {
    return d->DeletePixelShader(Handle);
}
HRESULT STDMETHODCALLTYPE SetPixelShaderConstant(DWORD reg_idx, const void *data,
                                                 DWORD count) override {
    return d->SetPixelShaderConstant(reg_idx, data, count);
}
HRESULT STDMETHODCALLTYPE GetPixelShaderConstant(DWORD Register, void *pConstantData,
                                                 DWORD ConstantCount) override {
    return d->GetPixelShaderConstant(Register, pConstantData, ConstantCount);
}
HRESULT STDMETHODCALLTYPE GetPixelShaderFunction(DWORD Handle, void *pData,
                                                 DWORD *pSizeOfData) override {
    return d->GetPixelShaderFunction(Handle, pData, pSizeOfData);
}
HRESULT STDMETHODCALLTYPE DrawRectPatch(UINT handle, const float *segment_count,
                                        const D3DRECTPATCH_INFO *patch_info) override {
    return d->DrawRectPatch(handle, segment_count, patch_info);
}
HRESULT STDMETHODCALLTYPE DrawTriPatch(UINT handle, const float *segment_count,
                                       const D3DTRIPATCH_INFO *patch_info) override {
    return d->DrawTriPatch(handle, segment_count, patch_info);
}
HRESULT STDMETHODCALLTYPE DeletePatch(UINT Handle) override { return d->DeletePatch(Handle); }
