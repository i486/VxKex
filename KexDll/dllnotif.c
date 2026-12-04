///////////////////////////////////////////////////////////////////////////////
//
// Module Name:
//
//     dllnotif.c
//
// Abstract:
//
//     Contains a routine which is called after a DLL is mapped into the
//     process, but before its imports are resolved. This is the opportune
//     moment to rewrite DLL imports.
//
// Author:
//
//     vxiiduu (18-Oct-2022)
//
// Revision History:
//
//     vxiiduu              18-Oct-2022  Initial creation.
//     vxiiduu              23-Feb-2024  Change wording from "loaded" to "mapped"
//                                       in order to better reflect reality.
//     vxiiduu              19-May-2026  Move ASH stuff to ashdetec.c
//     vxiiduu              02-Dec-2026  Add facility to block DLL loads
//
///////////////////////////////////////////////////////////////////////////////

#include "buildcfg.h"
#include "kexdllp.h"

STATIC BOOL BlockLoadDllMain(
	IN	HMODULE	DllHandle,
	IN	ULONG	Reason,
	IN	PVOID	Reserved)
{
	return FALSE;
}

STATIC NTSTATUS KillDllMain(
	IN	PCLDR_DLL_NOTIFICATION_DATA	NotificationData)
{
	NTSTATUS Status;
	PVOID DllEntryPoint;

	Status = KexLdrFindImageEntryPoint(NotificationData->DllBase, &DllEntryPoint);

	if (NT_SUCCESS(Status)) {
		Status = KexHkInstallBasicHook(DllEntryPoint, BlockLoadDllMain, NULL);
	}

	if (NT_SUCCESS(Status)) {
		KexLogDetailEvent(L"Blocked load of %wZ", NotificationData->BaseDllName);
	} else {
		KexLogWarningEvent(
			L"Failed to block load of %wZ\r\n\r\n"
			L"NTSTATUS error code: %s",
			NotificationData->BaseDllName,
			KexRtlNtStatusToString(Status));
	}

	return Status;
}

//
// This function is called within a try/except block inside NTDLL. So if we
// fuck up here, nothing super bad is going to happen, although of course it
// should still be avoided.
//
// NotificationData->Flags contains values starting with LDR_DLL_LOADED_FLAG_
// and it can (in Windows XP) only be 0 or 1. A value of 1 means that the DLL
// has been relocated. In Windows 7, NotificationData->Flags is always zero 
// and there is no information that can be gathered through this flag.
//
// This function is not called to notify for DLL unloads if the process is
// exiting. This is because, as an optimization, the LdrUnloadDll (XP) or 
// LdrpUnloadDll (Win7) routine does not actually unmap any DLLs when the
// process is exiting.
//
VOID NTAPI KexDllNotificationCallback(
	IN	LDR_DLL_NOTIFICATION_REASON	Reason,
	IN	PCLDR_DLL_NOTIFICATION_DATA	NotificationData,
	IN	PVOID						Context OPTIONAL)
{
	NTSTATUS Status;
	STATIC CONST PCWSTR ReasonToStringLookup[] = {
		L"(unknown: Reason=0)",
		L"mapped",
		L"unmapped",
		L"(unknown: Reason=3)"
	};

	KexLogDetailEvent(
		L"The DLL %wZ was %s\r\n\r\n"
		L"Full path to the DLL: \"%wZ\"\r\n"
		L"Loaded at 0x%p (size: %I32u bytes)",
		NotificationData->BaseDllName,
		ARRAY_LOOKUP_BOUNDS_CHECKED(ReasonToStringLookup, Reason),
		NotificationData->FullDllName,
		NotificationData->DllBase,
		NotificationData->SizeOfImage);

	if (Reason == LDR_DLL_NOTIFICATION_REASON_LOADED) {
		BOOLEAN ShouldRewriteImports;

		if (AshShouldBlockDllLoad(NotificationData)) {
			Status = KillDllMain(NotificationData);
			ASSERT (NT_SUCCESS(Status));

			// early return - dll should fail loading anyway, no point
			// rewriting imports
			return;
		}

		ShouldRewriteImports = KexShouldRewriteStaticImportsOfDll(
			NotificationData->FullDllName,
			NotificationData->BaseDllName);

		unless (KexData->IfeoParameters.DisableAppSpecific) {
			if (ShouldRewriteImports) {
				AshDllLoadNotification(NotificationData);
			}
		}

		if (ShouldRewriteImports) {
			Status = KexRewriteImageImportDirectory(
				NotificationData->DllBase,
				NotificationData->BaseDllName,
				NotificationData->FullDllName);
		}
	}
}