///////////////////////////////////////////////////////////////////////////////
//
// Module Name:
//
//     dxgifactory.c
//
// Abstract:
//
//     Implementation of the IDXGIFactory COM proxy object which extends the
//     system-provided IDXGIFactory1/IDXGIFactory2 to IDXGIFactory7.
//
//     This file supersedes the old DXGI wrapper code (previously factory.c)
//     which was deficient.
//
// Author:
//
//     vxiiduu (01-Dec-2026)
//
// Environment:
//
//     Win32 mode
//
// Revision History:
//
//     vxiiduu               01-Dec-2026  Initial creation.
//
///////////////////////////////////////////////////////////////////////////////

#include "buildcfg.h"
#include "kxdxp.h"

REFIID SupportedDXGIFactoryIIDs[] = {
	&IID_IDXGIFactory,
	&IID_IDXGIFactory1,
	&IID_IDXGIFactory2,
	&IID_IDXGIFactory3,
	&IID_IDXGIFactory4,
	&IID_IDXGIFactory5,
	&IID_IDXGIFactory6,
	&IID_IDXGIFactory7,
};

///////////////////////////////////////////////////////////////////////////////
// IDXGIFactory methods
///////////////////////////////////////////////////////////////////////////////

STATIC ULONG STDMETHODCALLTYPE AddRef(PKXDX_DXGI_PROXY_FACTORY);

//
// IUnknown
//

STATIC HRESULT STDMETHODCALLTYPE QueryInterface(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	REFIID						RefIID,
	OUT	PPVOID						Object)
{
	HRESULT Result;
	BOOLEAN CallerRequestsDXGIFactory;
	ULONG Index;

	*Object = NULL;
	CallerRequestsDXGIFactory = FALSE;

	for (Index = 0; Index < ARRAYSIZE(SupportedDXGIFactoryIIDs); ++Index) {
		if (IsEqualIID(RefIID, SupportedDXGIFactoryIIDs[Index])) {
			CallerRequestsDXGIFactory = TRUE;
			break;
		}
	}

	if (CallerRequestsDXGIFactory ||
		IsEqualIID(RefIID, &IID_IUnknown) ||
		IsEqualIID(RefIID, &IID_IDXGIObject)) {

		AddRef(This);
		*Object = This;
		return S_OK;
	}

	Result = IDXGIFactory1_QueryInterface(This->InnerFactory1, RefIID, Object);

	if (FAILED(Result)) {
		ReportNoInterfaceError(RefIID, Result, L"IDXGIFactory1_QueryInterface failed");
	}

	return Result;
}

STATIC ULONG STDMETHODCALLTYPE AddRef(
	IN	PKXDX_DXGI_PROXY_FACTORY	This)
{
	return InterlockedIncrement(&This->RefCount);
}

STATIC ULONG STDMETHODCALLTYPE Release(
	IN	PKXDX_DXGI_PROXY_FACTORY	This)
{
	LONG NewRefCount;

	NewRefCount = InterlockedDecrement(&This->RefCount);

	if (NewRefCount == 0) {
		SafeRelease(This->InnerFactory1);
		SafeFree(This);
	}

	return NewRefCount;
}

//
// IDXGIObject
//

STATIC HRESULT STDMETHODCALLTYPE SetPrivateData(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	REFGUID						Name,
	IN	UINT						DataCb,
	IN	PCVOID						Data)
{
	return IDXGIFactory1_SetPrivateData(This->InnerFactory1, Name, DataCb, Data);
}

STATIC HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	REFGUID						Name,
	IN	CONST IUnknown				*Interface OPTIONAL)
{
	return IDXGIFactory1_SetPrivateDataInterface(This->InnerFactory1, Name, Interface);
}

STATIC HRESULT STDMETHODCALLTYPE GetPrivateData(
	IN		PKXDX_DXGI_PROXY_FACTORY	This,
	IN		REFGUID						Name,
	IN OUT	PULONG						DataCb,
	OUT		PVOID						Data)
{
	return IDXGIFactory1_GetPrivateData(This->InnerFactory1, Name, (PUINT) DataCb, Data);
}

// avoid conflict with GetParent in winuser.h
STATIC HRESULT STDMETHODCALLTYPE DxgiGetParent(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	REFIID						RefIID,
	OUT	PPVOID						Parent)
{
	return IDXGIFactory1_GetParent(This->InnerFactory1, RefIID, Parent);
}

//
// IDXGIFactory
//

STATIC HRESULT STDMETHODCALLTYPE EnumAdapters(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	ULONG						Index,
	OUT	IDXGIAdapter				**Adapter)
{
	HRESULT Result;
	IDXGIAdapter *InnerAdapter;
	PKXDX_DXGI_PROXY_ADAPTER ProxyAdapter;

	if (!ARGUMENT_PRESENT(Adapter)) {
		return DXGI_ERROR_INVALID_CALL;
	}

	*Adapter = NULL;
	Result = IDXGIFactory1_EnumAdapters(This->InnerFactory1, Index, &InnerAdapter);

	if (FAILED(Result)) {
		return Result;
	}

	Result = WrapDXGIAdapter(InnerAdapter, This, &ProxyAdapter);
	ASSERT (SUCCEEDED(Result));

	if (FAILED(Result)) {
		// the real DXGI adapter will leak through in this case, acceptable in
		// an error
		*Adapter = InnerAdapter;
		return S_OK;
	}

	SafeRelease(InnerAdapter);
	*Adapter = (IDXGIAdapter *) ProxyAdapter;
	return S_OK;
}

STATIC HRESULT STDMETHODCALLTYPE MakeWindowAssociation(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	HWND						Window,
	IN	UINT						Flags)
{
	return IDXGIFactory1_MakeWindowAssociation(This->InnerFactory1, Window, Flags);
}

STATIC HRESULT STDMETHODCALLTYPE GetWindowAssociation(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	OUT	HWND						*Window)
{
	return IDXGIFactory1_GetWindowAssociation(This->InnerFactory1, Window);
}

STATIC HRESULT STDMETHODCALLTYPE CreateSwapChain(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	IUnknown					*Device,
	IN	DXGI_SWAP_CHAIN_DESC		*Desc,
	OUT	IDXGISwapChain				**SwapChain)
{
	return IDXGIFactory1_CreateSwapChain(This->InnerFactory1, Device, Desc, SwapChain);
}

STATIC HRESULT STDMETHODCALLTYPE CreateSoftwareAdapter(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	HMODULE						Module,
	OUT	IDXGIAdapter				**Adapter)
{
	HRESULT Result;
	IDXGIAdapter *InnerAdapter;
	PKXDX_DXGI_PROXY_ADAPTER ProxyAdapter;

	if (!ARGUMENT_PRESENT(Adapter)) {
		return DXGI_ERROR_INVALID_CALL;
	}

	*Adapter = NULL;
	Result = IDXGIFactory1_CreateSoftwareAdapter(This->InnerFactory1, Module, &InnerAdapter);

	if (FAILED(Result)) {
		return Result;
	}

	Result = WrapDXGIAdapter(InnerAdapter, This, &ProxyAdapter);
	ASSERT (SUCCEEDED(Result));

	if (FAILED(Result)) {
		*Adapter = InnerAdapter;
		return S_OK;
	}

	SafeRelease(InnerAdapter);
	*Adapter = (IDXGIAdapter *) ProxyAdapter;
	return S_OK;
}

//
// IDXGIFactory1
//

STATIC HRESULT STDMETHODCALLTYPE EnumAdapters1(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	ULONG						Index,
	OUT	IDXGIAdapter1				**Adapter)
{
	HRESULT Result;
	IDXGIAdapter1 *InnerAdapter;
	PKXDX_DXGI_PROXY_ADAPTER ProxyAdapter;

	if (!ARGUMENT_PRESENT(Adapter)) {
		return DXGI_ERROR_INVALID_CALL;
	}

	*Adapter = NULL;
	Result = IDXGIFactory1_EnumAdapters1(This->InnerFactory1, Index, &InnerAdapter);

	if (FAILED(Result)) {
		return Result;
	}

	Result = WrapDXGIAdapter((IDXGIAdapter *) InnerAdapter, This, &ProxyAdapter);
	ASSERT (SUCCEEDED(Result));

	if (FAILED(Result)) {
		*Adapter = InnerAdapter;
		return S_OK;
	}

	SafeRelease(InnerAdapter);
	*Adapter = (IDXGIAdapter1 *) ProxyAdapter;
	return S_OK;
}

STATIC BOOL STDMETHODCALLTYPE IsCurrent(
	IN	PKXDX_DXGI_PROXY_FACTORY	This)
{
	return IDXGIFactory1_IsCurrent(This->InnerFactory1);
}

//
// IDXGIFactory2
//
// For these methods, we need to check whether the underlying OS supports IDXGIFactory2.
// If not, we'll just stub them. Users are recommended to install the Platform Update
// for Windows 7.
//
// Support for non-Platform Update systems is limited and no testing is performed with
// this configuration.
//

STATIC BOOL STDMETHODCALLTYPE IsWindowedStereoEnabled(
	IN	PKXDX_DXGI_PROXY_FACTORY	This)
{
	if (This->NativeOSFactoryLevel >= 2) {
		return IDXGIFactory2_IsWindowedStereoEnabled(This->InnerFactory2);
	}

	return FALSE;
}

STATIC HRESULT STDMETHODCALLTYPE CreateSwapChainForHwnd(
	IN	PKXDX_DXGI_PROXY_FACTORY				This,
	IN	IUnknown								*Device,
	IN	HWND									Window,
	IN	PCDXGI_SWAP_CHAIN_DESC1					Desc,
	IN	CONST DXGI_SWAP_CHAIN_FULLSCREEN_DESC	*FullscreenDesc OPTIONAL,
	IN	IDXGIOutput								*RestrictToOutput OPTIONAL,
	OUT	IDXGISwapChain1							**SwapChain)
{
	if (This->NativeOSFactoryLevel >= 2) {
		return IDXGIFactory2_CreateSwapChainForHwnd(
			This->InnerFactory2,
			Device,
			Window,
			Desc,
			FullscreenDesc,
			RestrictToOutput,
			SwapChain);
	}

	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC HRESULT STDMETHODCALLTYPE CreateSwapChainForCoreWindow(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	IUnknown					*Device,
	IN	IUnknown					*Window,
	IN	PCDXGI_SWAP_CHAIN_DESC1		Desc,
	IN	IDXGIOutput					*RestrictToOutput OPTIONAL,
	OUT	IDXGISwapChain1				**SwapChain)
{
	if (This->NativeOSFactoryLevel >= 2) {
		return IDXGIFactory2_CreateSwapChainForCoreWindow(
			This->InnerFactory2,
			Device,
			Window,
			Desc,
			RestrictToOutput,
			SwapChain);
	}

	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC HRESULT STDMETHODCALLTYPE GetSharedResourceAdapterLuid(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	HANDLE						Resource,
	OUT	PLUID						Luid)
{
	if (This->NativeOSFactoryLevel >= 2) {
		return IDXGIFactory2_GetSharedResourceAdapterLuid(
			This->InnerFactory2,
			Resource,
			Luid);
	}

	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC HRESULT STDMETHODCALLTYPE RegisterStereoStatusWindow(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	HWND						Window,
	IN	UINT						Message,
	OUT	PULONG						Cookie)
{
	if (This->NativeOSFactoryLevel >= 2) {
		return IDXGIFactory2_RegisterStereoStatusWindow(
			This->InnerFactory2,
			Window,
			Message,
			Cookie);
	}

	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC HRESULT STDMETHODCALLTYPE RegisterStereoStatusEvent(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	HANDLE						EventHandle,
	OUT	PULONG						Cookie)
{
	if (This->NativeOSFactoryLevel >= 2) {
		return IDXGIFactory2_RegisterStereoStatusEvent(
			This->InnerFactory2,
			EventHandle,
			Cookie);
	}

	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC VOID STDMETHODCALLTYPE UnregisterStereoStatus(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	ULONG						Cookie)
{
	if (This->NativeOSFactoryLevel >= 2) {
		IDXGIFactory2_UnregisterStereoStatus(
			This->InnerFactory2,
			Cookie);
		
		return;
	}

	KexLogUnimplementedFunctionEvent();
	return;
}

STATIC HRESULT STDMETHODCALLTYPE RegisterOcclusionStatusWindow(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	HWND						Window,
	IN	UINT						Message,
	OUT	PULONG						Cookie)
{
	if (This->NativeOSFactoryLevel >= 2) {
		return IDXGIFactory2_RegisterOcclusionStatusWindow(
			This->InnerFactory2,
			Window,
			Message,
			Cookie);
	}

	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC HRESULT STDMETHODCALLTYPE RegisterOcclusionStatusEvent(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	HANDLE						EventHandle,
	OUT	PULONG						Cookie)
{
	if (This->NativeOSFactoryLevel >= 2) {
		return IDXGIFactory2_RegisterOcclusionStatusEvent(
			This->InnerFactory2,
			EventHandle,
			Cookie);
	}

	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC VOID STDMETHODCALLTYPE UnregisterOcclusionStatus(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	ULONG						Cookie)
{
	if (This->NativeOSFactoryLevel >= 2) {
		IDXGIFactory2_UnregisterOcclusionStatus(
			This->InnerFactory2,
			Cookie);

		return;
	}

	KexLogUnimplementedFunctionEvent();
	return;
}

STATIC HRESULT STDMETHODCALLTYPE CreateSwapChainForComposition(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	IUnknown					*Device,
	IN	PCDXGI_SWAP_CHAIN_DESC1		Desc,
	IN	IDXGIOutput					*RestrictToOutput OPTIONAL,
	OUT	IDXGISwapChain1				**SwapChain)
{
	if (This->NativeOSFactoryLevel >= 2) {
		return IDXGIFactory2_CreateSwapChainForComposition(
			This->InnerFactory2,
			Device,
			Desc,
			RestrictToOutput,
			SwapChain);
	}

	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

//
// IDXGIFactory3
//

STATIC ULONG STDMETHODCALLTYPE GetCreationFlags(
	IN	PKXDX_DXGI_PROXY_FACTORY	This)
{
	return 0;
}

//
// IDXGIFactory4
//

STATIC HRESULT STDMETHODCALLTYPE EnumAdapterByLuid(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	LUID						AdapterLuid,
	IN	REFIID						RefIID,
	OUT	PPVOID						Adapter)
{
	HRESULT Result;
	ULONG Index;

	if (!ARGUMENT_PRESENT(Adapter)) {
		// as per Win10 decompilation
		return DXGI_ERROR_INVALID_CALL;
	}

	*Adapter = NULL;
	Index = 0;

	//
	// Use a normal EnumAdapters to go through all the available adapters until we find
	// one with LUID that matches what the caller specified.
	//

	while (TRUE) {
		HRESULT Result2;
		DXGI_ADAPTER_DESC Desc;
		IDXGIAdapter *CurrentAdapter;

		Result = EnumAdapters(This, Index++, &CurrentAdapter);

		if (FAILED(Result)) {
			break;
		}

		Result2 = IDXGIAdapter_GetDesc(CurrentAdapter, &Desc);

		if (SUCCEEDED(Result2) && RtlEqualLuid(&Desc.AdapterLuid, &AdapterLuid)) {
			Result = IDXGIAdapter_QueryInterface(
				CurrentAdapter,
				RefIID,
				Adapter);

			SafeRelease(CurrentAdapter);
			return Result;
		}

		SafeRelease(CurrentAdapter);
	}

	return DXGI_ERROR_NOT_FOUND;
}

STATIC HRESULT STDMETHODCALLTYPE EnumWarpAdapter(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	REFIID						RefIID,
	OUT	PPVOID						Adapter)
{
	//
	// This is not supported at the moment because this is documented as returning
	// a DXGI adapter that "can be provided to D3D12CreateDevice". Since D3D12 is not
	// yet implemented by VxKex, I don't see any way this could be useful.
	//

	KexLogUnimplementedFunctionEvent();
	KexDebugCheckpoint();
	return DXGI_ERROR_UNSUPPORTED;
}

//
// IDXGIFactory5
//

STATIC HRESULT STDMETHODCALLTYPE CheckFeatureSupport(
	IN		PKXDX_DXGI_PROXY_FACTORY	This,
	IN		DXGI_FEATURE				Feature,
	IN OUT	PVOID						FeatureSupportData,
	IN		ULONG						FeatureSupportDataSize)
{
	//
	// This function is implemented exactly like this in Win10 with the exception of
	// the TRUE vs. FALSE value passed out of FeatureSupportData.
	//

	if (Feature != DXGI_FEATURE_PRESENT_ALLOW_TEARING) {
		return DXGI_ERROR_INVALID_CALL;
	}

	if (FeatureSupportDataSize != sizeof(BOOL)) {
		return DXGI_ERROR_INVALID_CALL;
	}

	// Win10 returns TRUE unconditionally, but we'll just return FALSE.
	// Not sure if this is 100% correct but maybe some apps will go down a better path
	// with it FALSE.
	*(PBOOL) FeatureSupportData = FALSE;

	return S_OK;
}

//
// IDXGIFactory6
//

typedef struct {
	ULONG EnumerationIndex;	// the index to pass to EnumAdapters to get this adapter
	SIZE_T DedicatedVram;	// in bytes
} TYPEDEF_TYPE_NAME(VRAM_INDEX_PAIR);

// for qsort in EnumAdapterByGpuPreference
STATIC INT CDECL CompareVramIndexPairByVram(
	IN	PCVOID	Object1,
	IN	PCVOID	Object2)
{
	PCVRAM_INDEX_PAIR Pair1;
	PCVRAM_INDEX_PAIR Pair2;

	Pair1 = (PCVRAM_INDEX_PAIR) Object1;
	Pair2 = (PCVRAM_INDEX_PAIR) Object2;

	if (Pair1->DedicatedVram < Pair2->DedicatedVram) {
		return -1;
	} else if (Pair1->DedicatedVram > Pair2->DedicatedVram) {
		return 1;
	} else {
		return 0;
	}
}

//
// This is basically intended to list adapters in order of performance (either ascending or
// descending). i.e. list integrated GPUs first, or discrete.
//
STATIC HRESULT STDMETHODCALLTYPE EnumAdapterByGpuPreference(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	ULONG						Index,
	IN	DXGI_GPU_PREFERENCE			Preference,
	IN	REFIID						RefIID,
	OUT	PPVOID						Adapter)
{
	HRESULT Result;
	ULONG Index2;
	VRAM_INDEX_PAIR Pairs[128];
	ULONG NumberOfPairs;

	if (!ARGUMENT_PRESENT(Adapter)) {
		return DXGI_ERROR_INVALID_CALL;
	}

	*Adapter = NULL;

	//
	// If the GPU preference is unspecified, it's the same as enumerating adapters normally.
	//

	if (Preference == DXGI_GPU_PREFERENCE_UNSPECIFIED) {
		IDXGIAdapter *EnumeratedAdapter;

		Result = EnumAdapters(This, Index, &EnumeratedAdapter);

		if (FAILED(Result)) {
			return Result;
		}

		Result = IDXGIAdapter_QueryInterface(EnumeratedAdapter, RefIID, Adapter);
		SafeRelease(EnumeratedAdapter);

		return Result;
	}

	if (Preference != DXGI_GPU_PREFERENCE_MINIMUM_POWER &&
		Preference != DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE) {

		// Invalid Enum value.
		return DXGI_ERROR_INVALID_CALL;
	}

	//
	// Otherwise, gather all adapters and sort by VRAM. We will consider VRAM quantity as
	// a measure of how "high performance" a GPU is, although it's not a perfect heuristic.
	//
	// Adapters manufactured by Microsoft are excluded, because those are likely to be
	// software or basic display adapters.
	//

	NumberOfPairs = 0;

	for (Index2 = 0; Index2 < ARRAYSIZE(Pairs); ++Index2) {
		IDXGIAdapter *EnumeratedAdapter;
		DXGI_ADAPTER_DESC Desc;

		Result = EnumAdapters(This, Index2, &EnumeratedAdapter);

		if (FAILED(Result)) {
			break;
		}

		Result = IDXGIAdapter_GetDesc(EnumeratedAdapter, &Desc);
		SafeRelease(EnumeratedAdapter);

		if (FAILED(Result)) {
			continue;
		}

		if (Desc.VendorId == 0x1414) {
			// Microsoft. Skip
			continue;
		}

		Pairs[NumberOfPairs].EnumerationIndex	= Index2;
		Pairs[NumberOfPairs].DedicatedVram		= Desc.DedicatedVideoMemory;
		++NumberOfPairs;
	}

	if (Index >= NumberOfPairs) {
		// Caller has exceeded the maximum index.
		return DXGI_ERROR_NOT_FOUND;
	}

	//
	// Sort the list by the amount of VRAM.
	// The list will end up sorted lowest VRAM first.
	//

	qsort(Pairs, NumberOfPairs, sizeof(Pairs[0]), CompareVramIndexPairByVram);

	//
	// Now index into the list by Index and obtain the EnumerationIndex that will be
	// passed to EnumAdapters:
	//

	if (Preference == DXGI_GPU_PREFERENCE_MINIMUM_POWER) {
		return EnumAdapterByGpuPreference(
			This,
			Pairs[Index].EnumerationIndex,
			DXGI_GPU_PREFERENCE_UNSPECIFIED,
			RefIID,
			Adapter);
	} else if (Preference == DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE) {
		// Return list in reverse order (highest vram first).
		return EnumAdapterByGpuPreference(
			This,
			Pairs[NumberOfPairs - 1 - Index].EnumerationIndex,
			DXGI_GPU_PREFERENCE_UNSPECIFIED,
			RefIID,
			Adapter);
	} else {
		NOT_REACHED;
	}
}

//
// IDXGIFactory7
//

STATIC HRESULT STDMETHODCALLTYPE RegisterAdaptersChangedEvent(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	HANDLE						Event,
	OUT	PULONG						Cookie)
{
	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC HRESULT STDMETHODCALLTYPE UnregisterAdaptersChangedEvent(
	IN	PKXDX_DXGI_PROXY_FACTORY	This,
	IN	ULONG						Cookie)
{
	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

///////////////////////////////////////////////////////////////////////////////
// Wrapper creation
///////////////////////////////////////////////////////////////////////////////

//
// InnerFactory: an IDXGIFactory which can be QI up to IDXGIFactory1 or
// IDXGIFactory2. The caller is responsible for releasing InnerFactory when it
// is no longer needed because this function takes its own reference to the
// object.
//
// ProxyFactory: outputs an IDXGIFactory7-compatible COM proxy object.
//
HRESULT WrapDXGIFactory(
	IN	IDXGIFactory				*InnerFactory,
	OUT	PPKXDX_DXGI_PROXY_FACTORY	ProxyFactory)
{
	STATIC CONST KXDX_DXGI_PROXY_FACTORY_VTBL Vtbl = {
		QueryInterface,
		AddRef,
		Release,
		SetPrivateData,
		SetPrivateDataInterface,
		GetPrivateData,
		DxgiGetParent,
		EnumAdapters,
		MakeWindowAssociation,
		GetWindowAssociation,
		CreateSwapChain,
		CreateSoftwareAdapter,
		EnumAdapters1,
		IsCurrent,
		IsWindowedStereoEnabled,
		CreateSwapChainForHwnd,
		CreateSwapChainForCoreWindow,
		GetSharedResourceAdapterLuid,
		RegisterStereoStatusWindow,
		RegisterStereoStatusEvent,
		UnregisterStereoStatus,
		RegisterOcclusionStatusWindow,
		RegisterOcclusionStatusEvent,
		UnregisterOcclusionStatus,
		CreateSwapChainForComposition,
		GetCreationFlags,
		EnumAdapterByLuid,
		EnumWarpAdapter,
		CheckFeatureSupport,
		EnumAdapterByGpuPreference,
		RegisterAdaptersChangedEvent,
		UnregisterAdaptersChangedEvent,
	};

	HRESULT Result;
	PKXDX_DXGI_PROXY_FACTORY Proxy;

	*ProxyFactory = NULL;
	Proxy = SafeAlloc(KXDX_DXGI_PROXY_FACTORY, 1);

	if (Proxy == NULL) {
		return E_OUTOFMEMORY;
	}

	KexRtlZeroMemory(Proxy, sizeof(*Proxy));
	Proxy->lpVtbl				= &Vtbl;
	Proxy->RefCount				= 1;
	Proxy->NativeOSFactoryLevel	= 2;

	Result = IDXGIFactory_QueryInterface(
		InnerFactory,
		&IID_IDXGIFactory2,
		(PPVOID) &Proxy->InnerFactory2);

	if (FAILED(Result)) {
		Proxy->NativeOSFactoryLevel = 1;

		Result = IDXGIFactory_QueryInterface(
			InnerFactory,
			&IID_IDXGIFactory1,
			(PPVOID) &Proxy->InnerFactory1);

		// IDXGIFactory1 should always succeed on Win7 even without Platform Update.
		ASSERT (SUCCEEDED(Result));
	}

	if (FAILED(Result)) {
		// SafeFree sets Proxy to NULL
		SafeFree(Proxy);
	}

	*ProxyFactory = Proxy;
	return Result;
}