///////////////////////////////////////////////////////////////////////////////
//
// Module Name:
//
//     wer.c
//
// Abstract:
//
//     Stubs for WER (Windows Error Reporting) functions
//
// Author:
//
//     vxiiduu (16-Nov-2026)
//
// Environment:
//
//     Win32
//
// Revision History:
//
//     vxiiduu               16-Nov-2026  Initial creation.
//
///////////////////////////////////////////////////////////////////////////////

#include "buildcfg.h"
#include "kxbasep.h"

HRESULT WerRegisterCustomMetadata(
	IN	PCWSTR	Key,
	IN	PCWSTR	Value)
{
	if (!Key || !Value) {
		return E_INVALIDARG;
	}

	return E_NOTIMPL;
}

#define WER_E_NOT_FOUND (HRESULT_FROM_WIN32(ERROR_NOT_FOUND))

HRESULT WerUnregisterCustomMetadata(
	IN	PCWSTR	Key)
{
	if (!Key) {
		return E_INVALIDARG;
	}

	return WER_E_NOT_FOUND;
}