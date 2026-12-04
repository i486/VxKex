///////////////////////////////////////////////////////////////////////////////
//
// Module Name:
//
//     dxgiadapter.c
//
// Abstract:
//
//     IDXGIAdapter proxy COM object which extends IDXGIAdapter1/IDXGIAdapter2
//     up to IDXGIAdapter4 level.
//
//     This file supersedes the old DXGI adapter wrapper.
//
// Author:
//
//     vxiiduu (02-Dec-2026)
//
// Environment:
//
//     User mode
//
// Revision History:
//
//     vxiiduu               02-Dec-2026  Initial creation.
//
///////////////////////////////////////////////////////////////////////////////

#include "buildcfg.h"
#include "kxdxp.h"

REFIID SupportedDXGIAdapterIIDs[] = {
	&IID_IDXGIAdapter,
	&IID_IDXGIAdapter1,
	&IID_IDXGIAdapter2,
	&IID_IDXGIAdapter3,
	&IID_IDXGIAdapter4
};

STATIC ULONG STDMETHODCALLTYPE AddRef(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This);

//
// IUnknown
//

STATIC HRESULT STDMETHODCALLTYPE QueryInterface(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	REFIID						RefIID,
	OUT	PPVOID						Object)
{
	HRESULT Result;
	BOOLEAN CallerRequestsDXGIAdapter;
	ULONG Index;

	*Object = NULL;
	CallerRequestsDXGIAdapter = FALSE;

	for (Index = 0; Index < ARRAYSIZE(SupportedDXGIAdapterIIDs); ++Index) {
		if (IsEqualIID(RefIID, SupportedDXGIAdapterIIDs[Index])) {
			CallerRequestsDXGIAdapter = TRUE;
			break;
		}
	}

	if (CallerRequestsDXGIAdapter ||
		IsEqualIID(RefIID, &IID_IUnknown) ||
		IsEqualIID(RefIID, &IID_IDXGIObject)) {

		AddRef(This);
		*Object = This;
		return S_OK;
	}

	Result = IDXGIAdapter1_QueryInterface(This->InnerAdapter1, RefIID, Object);

	if (FAILED(Result)) {
		ReportNoInterfaceError(RefIID, Result, L"IDXGIAdapter1_QueryInterface failed");
	}

	return Result;
}

STATIC ULONG STDMETHODCALLTYPE AddRef(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This)
{
	return InterlockedIncrement(&This->RefCount);
}

STATIC ULONG STDMETHODCALLTYPE Release(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This)
{
	LONG NewRefCount;

	NewRefCount = InterlockedDecrement(&This->RefCount);

	if (NewRefCount == 0) {
		SafeRelease(This->ParentFactory);
		SafeRelease(This->InnerAdapter1);
		SafeFree(This);
	}

	return NewRefCount;
}

//
// IDXGIObject
//

STATIC HRESULT STDMETHODCALLTYPE SetPrivateData(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	REFGUID						Name,
	IN	ULONG						DataCb,
	IN	PCVOID						Data)
{
	return IDXGIAdapter1_SetPrivateData(This->InnerAdapter1, Name, DataCb, Data);
}

STATIC HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	REFGUID						Name,
	IN	CONST IUnknown				*Interface OPTIONAL)
{
	return IDXGIAdapter1_SetPrivateDataInterface(This->InnerAdapter1, Name, Interface);
}

STATIC HRESULT STDMETHODCALLTYPE GetPrivateData(
	IN		PKXDX_DXGI_PROXY_ADAPTER	This,
	IN		REFGUID						Name,
	IN OUT	PULONG						DataCb,
	OUT		PVOID						Data)
{
	return IDXGIAdapter1_GetPrivateData(This->InnerAdapter1, Name, (PUINT) DataCb, Data);
}

STATIC HRESULT STDMETHODCALLTYPE DxgiGetParent(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	REFIID						RefIID,
	OUT	PPVOID						Parent)
{
	return This->ParentFactory->lpVtbl->QueryInterface(
		This->ParentFactory,
		RefIID,
		Parent);
}

//
// IDXGIAdapter
//

STATIC HRESULT STDMETHODCALLTYPE EnumOutputs(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	ULONG						Index,
	OUT	IDXGIOutput					**Output)
{
	return IDXGIAdapter1_EnumOutputs(This->InnerAdapter1, Index, Output);
}

STATIC HRESULT STDMETHODCALLTYPE GetDesc(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	OUT	DXGI_ADAPTER_DESC			*Desc)
{
	return IDXGIAdapter1_GetDesc(This->InnerAdapter1, Desc);
}

STATIC HRESULT STDMETHODCALLTYPE CheckInterfaceSupport(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	REFGUID						InterfaceName,
	OUT	PLARGE_INTEGER				UMDVersion)
{
	return IDXGIAdapter1_CheckInterfaceSupport(This->InnerAdapter1, InterfaceName, UMDVersion);
}

//
// IDXGIAdapter1
//

STATIC HRESULT STDMETHODCALLTYPE GetDesc1(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	OUT	DXGI_ADAPTER_DESC1			*Desc)
{
	return IDXGIAdapter1_GetDesc1(This->InnerAdapter1, Desc);
}

//
// IDXGIAdapter2
//

STATIC HRESULT STDMETHODCALLTYPE GetDesc2(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	OUT	PDXGI_ADAPTER_DESC2			Desc)
{
	if (This->NativeOSAdapterLevel >= 2) {
		return IDXGIAdapter2_GetDesc2(This->InnerAdapter2, Desc);
	}

	// Structure layout of DESC2 is identical to DESC1 except for members added at the
	// end, so we'll just zero the end
	KexRtlZeroMemory(Desc, sizeof(*Desc));
	return GetDesc1(This, (DXGI_ADAPTER_DESC1 *) Desc);
}

//
// IDXGIAdapter3
//

STATIC HRESULT STDMETHODCALLTYPE RegisterHardwareContentProtectionTeardownStatusEvent(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	HANDLE						EventHandle,
	OUT	PULONG						Cookie)
{
	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC VOID STDMETHODCALLTYPE UnregisterHardwareContentProtectionTeardownStatus(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	ULONG						Cookie)
{
	KexLogUnimplementedFunctionEvent();
	return;
}

STATIC HRESULT STDMETHODCALLTYPE QueryVideoMemoryInfo(
	IN	PKXDX_DXGI_PROXY_ADAPTER		This,
	IN	ULONG							NodeIndex,
	IN	DXGI_MEMORY_SEGMENT_GROUP		MemorySegmentGroup,
	OUT	PDXGI_QUERY_VIDEO_MEMORY_INFO	VideoMemoryInfo)
{
	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC HRESULT STDMETHODCALLTYPE SetVideoMemoryReservation(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	ULONG						NodeIndex,
	IN	DXGI_MEMORY_SEGMENT_GROUP	MemorySegmentGroup,
	IN	ULONGLONG					Reservation)
{
	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC HRESULT STDMETHODCALLTYPE RegisterVideoMemoryBudgetChangeNotificationEvent(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	HANDLE						EventHandle,
	OUT	PULONG						Cookie)
{
	KexLogUnimplementedFunctionEvent();
	return E_NOTIMPL;
}

STATIC VOID STDMETHODCALLTYPE UnregisterVideoMemoryBudgetChangeNotification(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	IN	ULONG						Cookie)
{
	KexLogUnimplementedFunctionEvent();
	return;
}

//
// IDXGIAdapter4
//

STATIC HRESULT STDMETHODCALLTYPE GetDesc3(
	IN	PKXDX_DXGI_PROXY_ADAPTER	This,
	OUT	PDXGI_ADAPTER_DESC3			Desc)
{
	// Binary compatible structure layout.
	// Only the flags member is different and the new one is a superset of the old one.
	// Size is still the same.
	return GetDesc2(This, (PDXGI_ADAPTER_DESC2) Desc);
}

//
// Wrapper creation
//

HRESULT WrapDXGIAdapter(
	IN	IDXGIAdapter				*InnerAdapter,
	IN	PKXDX_DXGI_PROXY_FACTORY	ParentFactory,
	OUT	PPKXDX_DXGI_PROXY_ADAPTER	ProxyAdapter)
{
	STATIC CONST KXDX_DXGI_PROXY_ADAPTER_VTBL Vtbl = {
		QueryInterface,
		AddRef,
		Release,
		SetPrivateData,
		SetPrivateDataInterface,
		GetPrivateData,
		DxgiGetParent,
		EnumOutputs,
		GetDesc,
		CheckInterfaceSupport,
		GetDesc1,
		GetDesc2,
		RegisterHardwareContentProtectionTeardownStatusEvent,
		UnregisterHardwareContentProtectionTeardownStatus,
		QueryVideoMemoryInfo,
		SetVideoMemoryReservation,
		RegisterVideoMemoryBudgetChangeNotificationEvent,
		UnregisterVideoMemoryBudgetChangeNotification,
		GetDesc3
	};

	HRESULT Result;
	PKXDX_DXGI_PROXY_ADAPTER Proxy;

	*ProxyAdapter = NULL;
	Proxy = SafeAlloc(KXDX_DXGI_PROXY_ADAPTER, 1);

	if (Proxy == NULL) {
		return E_OUTOFMEMORY;
	}

	KexRtlZeroMemory(Proxy, sizeof(*Proxy));
	Proxy->lpVtbl				= &Vtbl;
	Proxy->RefCount				= 1;
	Proxy->NativeOSAdapterLevel	= 2;

	ParentFactory->lpVtbl->AddRef(ParentFactory);
	Proxy->ParentFactory = ParentFactory;

	Result = IDXGIAdapter_QueryInterface(
		InnerAdapter,
		&IID_IDXGIAdapter2,
		(PPVOID) &Proxy->InnerAdapter2);

	if (FAILED(Result)) {
		Proxy->NativeOSAdapterLevel = 1;

		Result = IDXGIAdapter_QueryInterface(
			InnerAdapter,
			&IID_IDXGIAdapter1,
			(PPVOID) &Proxy->InnerAdapter1);

		// IDXGIAdapter1 should always be available on win7
		ASSERT (SUCCEEDED(Result));
	}

	if (FAILED(Result)) {
		SafeRelease(Proxy->ParentFactory);
		SafeFree(Proxy);
	}

	*ProxyAdapter = Proxy;
	return Result;
}