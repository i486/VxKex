#include "buildcfg.h"
#include <KexComm.h>

BOOL WINAPI DllMain(
	IN	HMODULE		DllHandle,
	IN	ULONG		Reason,
	IN	PCONTEXT	Context)
{
	if (Reason == DLL_PROCESS_ATTACH) {
		NTSTATUS Status;

		Status = LdrDisableThreadCalloutsForDll(DllHandle);
		ASSERT (NT_SUCCESS(Status));
	}

	return TRUE;
}