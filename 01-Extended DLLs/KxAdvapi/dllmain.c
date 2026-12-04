#include "buildcfg.h"
#include "kxadvapip.h"

PKEX_PROCESS_DATA KexData = NULL;

BOOL WINAPI DllMain(
	IN	HMODULE		DllHandle,
	IN	ULONG		Reason,
	IN	PCONTEXT	Context)
{
	if (Reason == DLL_PROCESS_ATTACH) {
		NTSTATUS Status;

		Status = KexDataInitialize(&KexData);
		ASSERT (NT_SUCCESS(Status));

		Status = LdrDisableThreadCalloutsForDll(DllHandle);
		ASSERT (NT_SUCCESS(Status));
	}

	return TRUE;
}