///////////////////////////////////////////////////////////////////////////////
//
// Module Name:
//
//     ntvm.c
//
// Abstract:
//
//     Extended NTAPIs related to virtual memory
//
// Author:
//
//     vxiiduu (12-Nov-2026)
//
// Revision History:
//
//     vxiiduu               12-Nov-2026  Initial creation.
//     vxiiduu               13-Nov-2026  Remove the implementation of
//                                        VmPrefetchInformation because it had
//                                        negative performance impact in some
//                                        situations.
//
///////////////////////////////////////////////////////////////////////////////

#include "kexdllp.h"

KEXAPI NTSTATUS NTAPI NtSetInformationVirtualMemory(
	IN		HANDLE								ProcessHandle,
	IN		VIRTUAL_MEMORY_INFORMATION_CLASS	VmInformationClass,
	IN		ULONG_PTR							NumberOfEntries,
	IN		PMEMORY_RANGE_ENTRY					VirtualAddresses,
	IN		PVOID								VmInformation,
	IN		ULONG								VmInformationLength) PROTECTED_FUNCTION
{
	switch (VmInformationClass) {
	case VmPrefetchInformation:
		//
		// Parameter validation based on a decompilation of Build14361 & Build8175
		//

		if (VmInformation == NULL) {
			return STATUS_INVALID_PARAMETER_5;
		}

		if (VmInformationLength != sizeof(ULONG)) {
			return STATUS_INVALID_PARAMETER_6;
		}

		if (NumberOfEntries == 0 || NumberOfEntries > MAXULONG_PTR / sizeof(MEMORY_RANGE_ENTRY)) {
			return STATUS_INVALID_PARAMETER_3;
		}

		if ((ULONG_PTR) VirtualAddresses & (alignof(MEMORY_RANGE_ENTRY) - 1)) {
			return STATUS_DATATYPE_MISALIGNMENT;
		}

		if (*((PULONG) VmInformation) != 0) {
			return STATUS_INVALID_PARAMETER_5;
		}

		return STATUS_NOT_IMPLEMENTED;

	case VmPagePriorityInformation:
		return STATUS_NOT_IMPLEMENTED;

	case VmCfgCallTargetInformation:
		// See comment in SetProcessValidCallTargets
		return STATUS_INVALID_PAGE_PROTECTION;

	default:
		return STATUS_INVALID_PARAMETER_2;
	}
} PROTECTED_FUNCTION_END