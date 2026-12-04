///////////////////////////////////////////////////////////////////////////////
//
// Module Name:
//
//     dxgi.c
//
// Abstract:
//
//     Extended DXGI.dll exported APIs
//
// Author:
//
//     vxiiduu (02-Dec-2026)
//
// Environment:
//
//     Win32 mode
//
// Revision History:
//
//     vxiiduu               02-Dec-2026  Initial creation.
//
///////////////////////////////////////////////////////////////////////////////

#include "buildcfg.h"
#include "kxdxp.h"

KXDXAPI HRESULT WINAPI Ext_CreateDXGIFactory(
	IN	REFIID	RefIID,
	OUT	PPVOID	Factory)
{
	return CreateDXGIFactory2(0, RefIID, Factory);
}

KXDXAPI HRESULT WINAPI Ext_CreateDXGIFactory1(
	IN	REFIID	RefIID,
	OUT	PPVOID	Factory)
{
	return CreateDXGIFactory2(0, RefIID, Factory);
}

//
// Function introduced in Windows 8.1.
//
KXDXAPI HRESULT WINAPI CreateDXGIFactory2(
	IN	ULONG	Flags,
	IN	REFIID	RefIID,
	OUT	PPVOID	Factory)
{
	HRESULT Result;
	BOOLEAN CallerRequestsDXGIFactory;
	ULONG Index;

	*Factory = NULL;

	CallerRequestsDXGIFactory = FALSE;

	for (Index = 0; Index < ARRAYSIZE(SupportedDXGIFactoryIIDs); ++Index) {
		if (IsEqualIID(RefIID, SupportedDXGIFactoryIIDs[Index])) {
			CallerRequestsDXGIFactory = TRUE;
			break;
		}
	}

	//
	// For IDXGIFactory0..7, we will create a COM proxy object.
	//

	if (CallerRequestsDXGIFactory) {
		IDXGIFactory *InnerFactory;

		Result = CreateDXGIFactory(&IID_IDXGIFactory, (PPVOID) &InnerFactory);

		if (SUCCEEDED(Result)) {
			Result = WrapDXGIFactory(InnerFactory, (PPKXDX_DXGI_PROXY_FACTORY) Factory);
			SafeRelease(InnerFactory);
		}
	} else {
		// Otherwise just pass through to CreateDXGIFactory1.
		Result = CreateDXGIFactory1(RefIID, Factory);
	}

	if (FAILED(Result)) {
		ReportNoInterfaceError(RefIID, Result, L"Failed to create DXGI factory");
		KexDebugCheckpoint();
	}
	
	return Result;
}

//
// Export added in Windows 8.1
//
KXDXAPI HRESULT WINAPI DXGIGetDebugInterface1(
	IN	UINT	Flags,
	IN	REFIID	RefIID,
	OUT	PPVOID	Interface)
{
	//
	// MSDN says: The DXGIGetDebugInterface1 function returns E_NOINTERFACE on systems
	// without the Windows Software Development Kit (SDK) installed, because it's a
	// development-time aid.
	//

	return E_NOINTERFACE;
}