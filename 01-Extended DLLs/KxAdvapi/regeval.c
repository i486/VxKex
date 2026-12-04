///////////////////////////////////////////////////////////////////////////////
//
// Module Name:
//
//     regqval.c
//
// Abstract:
//
//     Contains RegEnumValue extensions.
//
// Author:
//
//     vxiiduu (01-Dec-2026)
//
// Revision History:
//
//     vxiiduu              01-Dec-2026  Initial creation.
//
///////////////////////////////////////////////////////////////////////////////

#include "buildcfg.h"
#include "kxadvapip.h"

//
// As with Ext_RegQueryValueExW, this function is only called when something calls
// RegEnumValueW through kxadvapi or an API set.
//
// This extended function serves only to cause dwrw10.dll to load an extra font
// from KexDir, to fix Firefox having missing/malformed window icons (due to the lack
// of a font which is present in Win10/11).
//
// The code is written in a generic manner to allow fonts to be injected in other
// applications; however, doing so would require it to be relocated to an IAT hook
// etc. (in case e.g. the system32 dwrite is to be hooked in this way).
//
KXADVAPI LSTATUS WINAPI Ext_RegEnumValueW(
	IN		HKEY	KeyHandle,
	IN		ULONG	Index,
	IN		PWSTR	ValueName,
	IN OUT	PULONG	ValueNameCch,
			PULONG	Reserved,
	OUT		PULONG	Type OPTIONAL,
	OUT		PUCHAR	Data OPTIONAL,
	IN OUT	PULONG	DataCb OPTIONAL)
{
	NTSTATUS Status;
	HRESULT Result;
	UNICODE_STRING FontKeyPath;
	PUNICODE_STRING NameInformation;
	ULONG NameInformationCb;
	WCHAR PathBuffer[MAX_PATH];
	
	// Font file names under %KexDir%\Fonts\...
	STATIC CONST PCWSTR ExtraFonts[] = {
		L"Segoe MDL2 Assets.ttf",
	};

	//
	// Only apply to dwrw10.dll running in a Firefox (Chromium) process.
	//

	if (!(KexData->Flags & KEXDATA_FLAG_CHROMIUM) ||
		!AshModuleBaseNameIs(ReturnAddress(), L"dwrw10.dll")) {

		goto CallOriginal;
	}

	//
	// Check the KeyHandle path.
	// If not \Registry\Machine\Software\Microsoft\Windows NT\CurrentVersion\Fonts,
	// then we won't handle it.
	//

	if ((ULONG_PTR) KeyHandle & 0x80000000) {
		// predefined HKEY_* such as HKEY_LOCAL_MACHINE etc.
		goto CallOriginal;
	}

	NameInformationCb = sizeof(UNICODE_STRING) + (256 * sizeof(WCHAR));
	NameInformation = (PUNICODE_STRING) StackAlloc(BYTE, NameInformationCb);

	Status = NtQueryObject(
		KeyHandle,
		ObjectNameInformation,
		NameInformation,
		NameInformationCb,
		NULL);

	if (!NT_SUCCESS(Status)) {
		goto CallOriginal;
	}

	RtlInitConstantUnicodeString(
		&FontKeyPath,
		L"\\REGISTRY\\MACHINE\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts");

	if (!RtlEqualUnicodeString(NameInformation, &FontKeyPath, TRUE)) {
		goto CallOriginal;
	}

	if (Index >= ARRAYSIZE(ExtraFonts)) {
		// call the real RegEnumValueW with a shifted index, to account for the items
		// we inserted
		Index -= ARRAYSIZE(ExtraFonts);
		goto CallOriginal;
	}

	//
	// At this point we are fully synthesizing the return values, so the original
	// RegEnumValueW is not called.
	//

	if (ARGUMENT_PRESENT(Reserved) ||
		(ARGUMENT_PRESENT(Data) && !ARGUMENT_PRESENT(DataCb)) ||
		!ARGUMENT_PRESENT(ValueName) || !ARGUMENT_PRESENT(ValueNameCch)) {

		return ERROR_INVALID_PARAMETER;
	}

	if (ARGUMENT_PRESENT(Type)) {
		*Type = REG_SZ;
	}

	Result = StringCchCopy(ValueName, *ValueNameCch, ExtraFonts[Index]);

	// deliberately do not count null character
	*ValueNameCch = (ULONG) wcslen(ExtraFonts[Index]);

	if (FAILED(Result)) {
		// on failure, count the null character.
		*ValueNameCch += 1;
		return ERROR_MORE_DATA;
	}

	// form the full path to the font file
	StringCchCopy(PathBuffer, ARRAYSIZE(PathBuffer), KexData->KexDir.Buffer);
	PathCchAppend(PathBuffer, ARRAYSIZE(PathBuffer), L"Fonts");
	PathCchAppend(PathBuffer, ARRAYSIZE(PathBuffer), ExtraFonts[Index]);

	if (ARGUMENT_PRESENT(Data)) {
		Result = StringCchCopy((PWCHAR) Data, *DataCb / sizeof(WCHAR), PathBuffer);
		*DataCb = ((ULONG) wcslen(PathBuffer) + 1) * sizeof(WCHAR);

		if (FAILED(Result)) {
			return ERROR_MORE_DATA;
		}
	} else if (ARGUMENT_PRESENT(DataCb)) {
		*DataCb = ((ULONG) wcslen(PathBuffer) + 1) * sizeof(WCHAR);
	}

	return ERROR_SUCCESS;

CallOriginal:
	return RegEnumValueW(
		KeyHandle,
		Index,
		ValueName,
		ValueNameCch,
		Reserved,
		Type,
		Data,
		DataCb);
}