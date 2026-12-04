#pragma once

#include <KexComm.h>
#include <KexDll.h>
#include <KxDx.h>

EXTERN PKEX_PROCESS_DATA KexData;

typedef interface IMFMediaBuffer		IMFMediaBuffer;
typedef interface IMFDXGIDeviceManager	IMFDXGIDeviceManager;

#define D3D_FEATURE_LEVEL_11_1	((D3D_FEATURE_LEVEL) 0xb100)
#define D3D_FEATURE_LEVEL_12_0	((D3D_FEATURE_LEVEL) 0xc000)
#define D3D_FEATURE_LEVEL_12_1	((D3D_FEATURE_LEVEL) 0xc100)
#define D3D_FEATURE_LEVEL_12_2	((D3D_FEATURE_LEVEL) 0xc200)

//
// IDXGIFactory proxy COM object (dxgifactory.c)
//

typedef struct _KXDX_DXGI_PROXY_FACTORY *PKXDX_DXGI_PROXY_FACTORY;

typedef struct {
	//
	// IUnknown
	//

	HRESULT (STDMETHODCALLTYPE *QueryInterface)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	REFIID						RefIID,
		OUT	PPVOID						Object);

	ULONG (STDMETHODCALLTYPE *AddRef)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This);

	ULONG (STDMETHODCALLTYPE *Release)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This);

	//
	// IDXGIObject
	//

	HRESULT (STDMETHODCALLTYPE *SetPrivateData)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	REFGUID						Name,
		IN	UINT						DataCb,
		IN	PCVOID						Data);

	HRESULT (STDMETHODCALLTYPE *SetPrivateDataInterface)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	REFGUID						Name,
		IN	CONST IUnknown				*Interface OPTIONAL);

	HRESULT (STDMETHODCALLTYPE *GetPrivateData)(
		IN		PKXDX_DXGI_PROXY_FACTORY	This,
		IN		REFGUID						Name,
		IN OUT	PULONG						DataCb,
		OUT		PVOID						Data);

	HRESULT (STDMETHODCALLTYPE *GetParent)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	REFIID						RefIID,
		OUT	PPVOID						Parent);

	//
	// IDXGIFactory
	//

	HRESULT (STDMETHODCALLTYPE *EnumAdapters)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	ULONG						Index,
		OUT	IDXGIAdapter				**Adapter);

	HRESULT (STDMETHODCALLTYPE *MakeWindowAssociation)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	HWND						Window,
		IN	UINT						Flags);

	HRESULT (STDMETHODCALLTYPE *GetWindowAssociation)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		OUT	HWND						*Window);

	HRESULT (STDMETHODCALLTYPE *CreateSwapChain)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	IUnknown					*Device,
		IN	DXGI_SWAP_CHAIN_DESC		*Desc,
		OUT	IDXGISwapChain				**SwapChain);

	HRESULT (STDMETHODCALLTYPE *CreateSoftwareAdapter)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	HMODULE						Module,
		OUT	IDXGIAdapter				**Adapter);

	//
	// IDXGIFactory1
	//

	HRESULT (STDMETHODCALLTYPE *EnumAdapters1)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	ULONG						Index,
		OUT	IDXGIAdapter1				**Adapter);

	BOOL (STDMETHODCALLTYPE *IsCurrent)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This);

	//
	// IDXGIFactory2
	//

	BOOL (STDMETHODCALLTYPE *IsWindowedStereoEnabled)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This);

	HRESULT (STDMETHODCALLTYPE *CreateSwapChainForHwnd)(
		IN	PKXDX_DXGI_PROXY_FACTORY				This,
		IN	IUnknown								*Device,
		IN	HWND									Window,
		IN	PCDXGI_SWAP_CHAIN_DESC1					Desc,
		IN	CONST DXGI_SWAP_CHAIN_FULLSCREEN_DESC	*FullscreenDesc OPTIONAL,
		IN	IDXGIOutput								*RestrictToOutput OPTIONAL,
		OUT	IDXGISwapChain1							**SwapChain);

	HRESULT (STDMETHODCALLTYPE *CreateSwapChainForCoreWindow)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	IUnknown					*Device,
		IN	IUnknown					*Window,
		IN	PCDXGI_SWAP_CHAIN_DESC1		Desc,
		IN	IDXGIOutput					*RestrictToOutput OPTIONAL,
		OUT	IDXGISwapChain1				**SwapChain);

	HRESULT (STDMETHODCALLTYPE *GetSharedResourceAdapterLuid)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	HANDLE						Resource,
		OUT	PLUID						Luid);

	HRESULT (STDMETHODCALLTYPE *RegisterStereoStatusWindow)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	HWND						Window,
		IN	UINT						Message,
		OUT	PULONG						Cookie);

	HRESULT (STDMETHODCALLTYPE *RegisterStereoStatusEvent)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	HANDLE						EventHandle,
		OUT	PULONG						Cookie);

	VOID (STDMETHODCALLTYPE *UnregisterStereoStatus)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	ULONG						Cookie);

	HRESULT (STDMETHODCALLTYPE *RegisterOcclusionStatusWindow)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	HWND						Window,
		IN	UINT						Message,
		OUT	PULONG						Cookie);

	HRESULT (STDMETHODCALLTYPE *RegisterOcclusionStatusEvent)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	HANDLE						EventHandle,
		OUT	PULONG						Cookie);

	VOID (STDMETHODCALLTYPE *UnregisterOcclusionStatus)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	ULONG						Cookie);

	HRESULT (STDMETHODCALLTYPE *CreateSwapChainForComposition)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	IUnknown					*Device,
		IN	PCDXGI_SWAP_CHAIN_DESC1		Desc,
		IN	IDXGIOutput					*RestrictToOutput OPTIONAL,
		OUT	IDXGISwapChain1				**SwapChain);

	//
	// IDXGIFactory3
	//

	ULONG (STDMETHODCALLTYPE *GetCreationFlags)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This);

	//
	// IDXGIFactory4
	//

	HRESULT (STDMETHODCALLTYPE *EnumAdapterByLuid)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	LUID						AdapterLuid,
		IN	REFIID						RefIID,
		OUT	PPVOID						Adapter);

	HRESULT (STDMETHODCALLTYPE *EnumWarpAdapter)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	REFIID						RefIID,
		OUT	PPVOID						Adapter);

	//
	// IDXGIFactory5
	//

	HRESULT (STDMETHODCALLTYPE *CheckFeatureSupport)(
		IN		PKXDX_DXGI_PROXY_FACTORY	This,
		IN		DXGI_FEATURE				Feature,
		IN OUT	PVOID						FeatureSupportData,
		IN		ULONG						FeatureSupportDataSize);

	//
	// IDXGIFactory6
	//

	HRESULT (STDMETHODCALLTYPE *EnumAdapterByGpuPreference)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	ULONG						Index,
		IN	DXGI_GPU_PREFERENCE			Preference,
		IN	REFIID						RefIID,
		OUT	PPVOID						Adapter);

	//
	// IDXGIFactory7
	//

	HRESULT (STDMETHODCALLTYPE *RegisterAdaptersChangedEvent)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	HANDLE						Event,
		OUT	PULONG						Cookie);

	HRESULT (STDMETHODCALLTYPE *UnregisterAdaptersChangedEvent)(
		IN	PKXDX_DXGI_PROXY_FACTORY	This,
		IN	ULONG						Cookie);
} TYPEDEF_TYPE_NAME(KXDX_DXGI_PROXY_FACTORY_VTBL);

typedef struct _KXDX_DXGI_PROXY_FACTORY {
	PCKXDX_DXGI_PROXY_FACTORY_VTBL	lpVtbl;

	union {
		IDXGIFactory1				*InnerFactory1;
		IDXGIFactory2				*InnerFactory2;
	};

	LONG							RefCount;

	// Either 1 or 2. If 1, InnerFactory is an IDXGIFactory1*; if 2, InnerFactory2
	// is an IDXGIFactory2*.
	ULONG							NativeOSFactoryLevel;
} TYPEDEF_TYPE_NAME(KXDX_DXGI_PROXY_FACTORY);

EXTERN REFIID SupportedDXGIFactoryIIDs[8];

HRESULT WrapDXGIFactory(
	IN	IDXGIFactory				*InnerFactory,
	OUT	PPKXDX_DXGI_PROXY_FACTORY	ProxyFactory);

//
// IDXGIAdapter proxy COM object (dxgiadapter.c)
//

typedef struct _KXDX_DXGI_PROXY_ADAPTER *PKXDX_DXGI_PROXY_ADAPTER;

typedef struct {
	//
	// IUnknown
	//
	
	HRESULT (STDMETHODCALLTYPE *QueryInterface)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	REFIID						RefIID,
		OUT	PPVOID						Object);

	ULONG (STDMETHODCALLTYPE *AddRef)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This);

	ULONG (STDMETHODCALLTYPE *Release)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This);

	//
	// IDXGIObject
	//

	HRESULT (STDMETHODCALLTYPE *SetPrivateData)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	REFGUID						Name,
		IN	ULONG						DataCb,
		IN	PCVOID						Data);

	HRESULT (STDMETHODCALLTYPE *SetPrivateDataInterface)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	REFGUID						Name,
		IN	CONST IUnknown				*Interface OPTIONAL);

	HRESULT (STDMETHODCALLTYPE *GetPrivateData)(
		IN		PKXDX_DXGI_PROXY_ADAPTER	This,
		IN		REFGUID						Name,
		IN OUT	PULONG						DataCb,
		OUT		PVOID						Data);

	HRESULT (STDMETHODCALLTYPE *GetParent)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	REFIID						RefIID,
		OUT	PPVOID						Parent);

	//
	// IDXGIAdapter
	//

	HRESULT (STDMETHODCALLTYPE *EnumOutputs)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	ULONG						Index,
		OUT	IDXGIOutput					**Output);

	HRESULT (STDMETHODCALLTYPE *GetDesc)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		OUT	DXGI_ADAPTER_DESC			*Desc);

	HRESULT (STDMETHODCALLTYPE *CheckInterfaceSupport)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	REFGUID						InterfaceName,
		OUT	PLARGE_INTEGER				UMDVersion);

	//
	// IDXGIAdapter1
	//

	HRESULT (STDMETHODCALLTYPE *GetDesc1)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		OUT	DXGI_ADAPTER_DESC1			*Desc);

	//
	// IDXGIAdapter2
	//

	HRESULT (STDMETHODCALLTYPE *GetDesc2)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		OUT	PDXGI_ADAPTER_DESC2			Desc);

	//
	// IDXGIAdapter3
	//

	HRESULT (STDMETHODCALLTYPE *RegisterHardwareContentProtectionTeardownStatusEvent)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	HANDLE						EventHandle,
		OUT	PULONG						Cookie);

	VOID (STDMETHODCALLTYPE *UnregisterHardwareContentProtectionTeardownStatus)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	ULONG						Cookie);

	HRESULT (STDMETHODCALLTYPE *QueryVideoMemoryInfo)(
		IN	PKXDX_DXGI_PROXY_ADAPTER		This,
		IN	ULONG							NodeIndex,
		IN	DXGI_MEMORY_SEGMENT_GROUP		MemorySegmentGroup,
		OUT	PDXGI_QUERY_VIDEO_MEMORY_INFO	VideoMemoryInfo);

	HRESULT (STDMETHODCALLTYPE *SetVideoMemoryReservation)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	ULONG						NodeIndex,
		IN	DXGI_MEMORY_SEGMENT_GROUP	MemorySegmentGroup,
		IN	ULONGLONG					Reservation);

	HRESULT (STDMETHODCALLTYPE *RegisterVideoMemoryBudgetChangeNotificationEvent)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	HANDLE						EventHandle,
		OUT	PULONG						Cookie);

	VOID (STDMETHODCALLTYPE *UnregisterVideoMemoryBudgetChangeNotification)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		IN	ULONG						Cookie);

	//
	// IDXGIAdapter4
	//

	HRESULT (STDMETHODCALLTYPE *GetDesc3)(
		IN	PKXDX_DXGI_PROXY_ADAPTER	This,
		OUT	PDXGI_ADAPTER_DESC3			Desc);
} TYPEDEF_TYPE_NAME(KXDX_DXGI_PROXY_ADAPTER_VTBL);

typedef struct _KXDX_DXGI_PROXY_ADAPTER {
	PCKXDX_DXGI_PROXY_ADAPTER_VTBL	lpVtbl;
	PKXDX_DXGI_PROXY_FACTORY		ParentFactory;

	union {
		IDXGIAdapter1				*InnerAdapter1;
		IDXGIAdapter2				*InnerAdapter2;
	};

	LONG							RefCount;
	ULONG							NativeOSAdapterLevel;
} TYPEDEF_TYPE_NAME(KXDX_DXGI_PROXY_ADAPTER);

EXTERN REFIID SupportedDXGIAdapterIIDs[5];

HRESULT WrapDXGIAdapter(
	IN	IDXGIAdapter				*InnerAdapter,
	IN	PKXDX_DXGI_PROXY_FACTORY	ParentFactory,
	OUT	PPKXDX_DXGI_PROXY_ADAPTER	ProxyAdapter);

//
// rptnoint.c
//

VOID ReportNoInterfaceError(
	IN	REFIID	RefIID,
	IN	HRESULT	Result,
	IN	PCWSTR	ErrorMessage);