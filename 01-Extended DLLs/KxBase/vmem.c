#include "buildcfg.h"
#include "kxbasep.h"

STATIC ULONG OfferVirtualMemoryInternal(
	IN	PVOID			VirtualAddress,
	IN	SIZE_T			Size,
	IN	OFFER_PRIORITY	Priority,
	IN	BOOL			DiscardMemory)
{
	NTSTATUS Status;
	MEMORY_BASIC_INFORMATION BasicInformation;
	PVOID VirtualAllocResult;
	ULONG OldProtect;

	//
	// Parameter validation.
	//

	if (!VirtualAddress || !Size) {
		return ERROR_INVALID_PARAMETER;
	}

	if ((ULONG_PTR) VirtualAddress & (PAGE_SIZE - 1)) {
		// The virtual address must be page-aligned.
		return ERROR_INVALID_PARAMETER;
	}

	if (Size & (PAGE_SIZE - 1)) {
		// The size must be a multiple of the page size.
		return ERROR_INVALID_PARAMETER;
	}

	ASSERT (Priority && Priority < VMOfferPriorityMaximum);

	//
	// Check to see if the memory region provided is valid.
	// The entire region must be readable, writable, and committed.
	//

	Status = NtQueryVirtualMemory(
		NtCurrentProcess(),
		VirtualAddress,
		MemoryBasicInformation,
		&BasicInformation,
		sizeof(BasicInformation),
		NULL);

	if (!NT_SUCCESS(Status)) {
		return RtlNtStatusToDosError(Status);
	}

	ASSERT (VirtualAddress == BasicInformation.BaseAddress);

	if (BasicInformation.RegionSize < Size ||
		BasicInformation.Protect != PAGE_READWRITE ||
		BasicInformation.State != MEM_COMMIT) {

		Status = STATUS_INVALID_PAGE_PROTECTION;
		return RtlNtStatusToDosError(Status);
	}

	//
	// Tell the kernel that we won't be needing the contents of this memory
	// anymore.
	//

	VirtualAllocResult = VirtualAlloc(
		VirtualAddress,
		Size,
		MEM_RESET,
		PAGE_READWRITE);

	if (VirtualAllocResult != VirtualAddress) {
		return GetLastError();
	}

	if (DiscardMemory) {
		VirtualUnlock(VirtualAddress, Size);
	} else {
		// If OfferVirtualMemory was called, then make those pages
		// inaccessible.
		VirtualProtect(VirtualAddress, Size, PAGE_NOACCESS, &OldProtect);
	}

	return ERROR_SUCCESS;
}

KXBASEAPI ULONG WINAPI OfferVirtualMemory(
	IN	PVOID			VirtualAddress,
	IN	SIZE_T			Size,
	IN	OFFER_PRIORITY	Priority)
{
	if (!Priority || Priority >= VMOfferPriorityMaximum) {
		return ERROR_INVALID_PARAMETER;
	}

	return OfferVirtualMemoryInternal(VirtualAddress, Size, Priority, FALSE);
}

KXBASEAPI ULONG WINAPI DiscardVirtualMemory(
	IN	PVOID	VirtualAddress,
	IN	SIZE_T	Size)
{
	return OfferVirtualMemoryInternal(VirtualAddress, Size, VMOfferPriorityVeryLow, TRUE);
}

KXBASEAPI ULONG WINAPI ReclaimVirtualMemory(
	IN	PVOID	VirtualAddress,
	IN	SIZE_T	Size)
{
	NTSTATUS Status;
	MEMORY_BASIC_INFORMATION BasicInformation;
	ULONG OldProtect;

	if (!VirtualAddress || !Size) {
		return ERROR_INVALID_PARAMETER;
	}

	if ((ULONG_PTR) VirtualAddress & (PAGE_SIZE - 1)) {
		// The virtual address must be page-aligned.
		return ERROR_INVALID_PARAMETER;
	}

	if (Size & (PAGE_SIZE - 1)) {
		// The size must be a multiple of the page size.
		return ERROR_INVALID_PARAMETER;
	}

	//
	// Check to see whether the memory region provided is valid.
	// ReclaimVirtualMemory is only intended to be called as a counterpart
	// to OfferVirtualMemory, so ensure the page protections and memory
	// status are consistent with the intended usage.
	//

	Status = NtQueryVirtualMemory(
		NtCurrentProcess(),
		VirtualAddress,
		MemoryBasicInformation,
		&BasicInformation,
		sizeof(BasicInformation),
		NULL);

	if (!NT_SUCCESS(Status)) {
		return RtlNtStatusToDosError(Status);
	}

	if (BasicInformation.RegionSize < Size ||
		BasicInformation.Protect != PAGE_NOACCESS ||
		BasicInformation.State != MEM_COMMIT) {

		Status = STATUS_INVALID_PAGE_PROTECTION;
		return RtlNtStatusToDosError(Status);
	}

	//
	// Make the memory region accessible again.
	//

	VirtualProtect(VirtualAddress, Size, PAGE_READWRITE, &OldProtect);

	//
	// Since Windows 7 does not have the MEM_RESET_UNDO functionality, we
	// will always return ERROR_BUSY here.
	//
	// In the future, if we find an application that responds poorly to this,
	// we can add an app-specific hack that makes OfferVirtualMemory and
	// ReclaimVirtualMemory a no-op for that application.
	//

	return ERROR_BUSY;
}

KXBASEAPI BOOL WINAPI PrefetchVirtualMemory(
	IN	HANDLE						ProcessHandle,
	IN	ULONG_PTR					NumberOfEntries,
	IN	PWIN32_MEMORY_RANGE_ENTRY	VirtualAddresses,
	IN	ULONG						Flags)
{
	NTSTATUS Status;

	//
	// Trivia: in early builds of Windows 8, they had a NtPrefetchVirtualMemory system
	// call, but they generalized it to NtSetInformationVirtualMemory by the time RTM
	// released.
	//

	Status = NtSetInformationVirtualMemory(
		ProcessHandle,
		VmPrefetchInformation,
		NumberOfEntries,
		VirtualAddresses,
		&Flags,
		sizeof(Flags));

	if (!NT_SUCCESS(Status)) {
		BaseSetLastNTError(Status);
		return FALSE;
	}

	return TRUE;
}

KXBASEAPI HANDLE WINAPI CreateFileMappingFromApp(
	IN	HANDLE					FileHandle,
	IN	LPSECURITY_ATTRIBUTES	SecurityAttributes,
	IN	ULONG					PageProtection,
	IN	ULONGLONG				MaximumSize,
	IN	PCWSTR					Name OPTIONAL)
{
	return CreateFileMappingW(
		FileHandle,
		SecurityAttributes,
		PageProtection,
		HIDWORD(MaximumSize),
		LODWORD(MaximumSize),
		Name);
}

KXBASEAPI PVOID WINAPI MapViewOfFileFromApp(
	IN	HANDLE		SectionHandle,
	IN	ULONG		DesiredAccess,
	IN	ULONGLONG	FileOffset,
	IN	SIZE_T		FileMappingSize)
{
	if ((DesiredAccess & FILE_MAP_EXECUTE) &&
		(DesiredAccess & (FILE_MAP_COPY | FILE_MAP_WRITE))) {

		RtlSetLastWin32Error(ERROR_INVALID_PARAMETER);
		return NULL;
	}

	return MapViewOfFile(
		SectionHandle,
		DesiredAccess,
		HIDWORD(FileOffset),
		LODWORD(FileOffset),
		FileMappingSize);
}

KXBASEAPI PVOID WINAPI VirtualAllocFromApp(
	IN	PVOID	Address OPTIONAL,
	IN	SIZE_T	Size,
	IN	ULONG	AllocationType,
	IN	ULONG	PageProtection)
{
	if (PageProtection & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) {
		RtlSetLastWin32Error(ERROR_INVALID_PARAMETER);
		return NULL;
	}

	return VirtualAlloc(Address, Size, AllocationType, PageProtection);
}

KXBASEAPI BOOL WINAPI VirtualProtectFromApp(
	IN	PVOID	Address,
	IN	SIZE_T	Size,
	IN	ULONG	NewPageProtection,
	OUT	PULONG	OldProtect)
{
	return VirtualProtect(Address, Size, NewPageProtection, OldProtect);
}

KXBASEAPI HANDLE WINAPI OpenFileMappingFromApp(
	IN	ULONG	DesiredAccess,
	IN	BOOL	InheritableHandle,
	IN	PCWSTR	Name)
{
	// Limit boolean value to TRUE and FALSE only.
	unless (InheritableHandle == TRUE || InheritableHandle == FALSE) {
		RtlSetLastWin32Error(ERROR_INVALID_PARAMETER);
		return NULL;
	}
	
	return OpenFileMapping(DesiredAccess, InheritableHandle, Name);
}

KXBASEAPI PVOID WINAPI MapViewOfFileNuma2(
	IN	HANDLE		SectionHandle,
	IN	HANDLE		ProcessHandle,
	IN	ULONGLONG	Offset,
	IN	PVOID		BaseAddress OPTIONAL,
	IN	SIZE_T		ViewSize,
	IN	ULONG		AllocationType,
	IN	ULONG		PageProtection,
	IN	ULONG		PreferredNumaNode)
{
	NTSTATUS Status;

	if (AllocationType & ~(MEM_LARGE_PAGES | MEM_TOP_DOWN | MEM_RESERVE | MEM_ROTATE)) {
		RtlSetLastWin32Error(ERROR_INVALID_PARAMETER);
		return NULL;
	}

	if (PreferredNumaNode != NUMA_NO_PREFERRED_NODE && PreferredNumaNode >= 64) {
		RtlSetLastWin32Error(ERROR_INVALID_PARAMETER);
		return NULL;
	}

	Status = NtMapViewOfSection(
		SectionHandle,
		ProcessHandle,
		&BaseAddress,
		0,
		0,
		(PLONGLONG) &Offset,
		&ViewSize,
		ViewShare,
		AllocationType | (PreferredNumaNode + 1),
		PageProtection);

	if (!NT_SUCCESS(Status)) {
		BaseSetLastNTError(Status);
		return NULL;
	}

	return BaseAddress;
}

KXBASEAPI BOOL WINAPI UnmapViewOfFile2(
	IN	HANDLE	ProcessHandle,
	IN	PVOID	BaseAddress,
	IN	ULONG	UnmapFlags)
{
	NTSTATUS Status;

	if (UnmapFlags) {
		KexLogWarningEvent(L"UnmapViewOfFile2 called with flags: 0x%08lx", UnmapFlags);

		if (UnmapFlags & ~MEM_UNMAP_VALID_FLAGS) {
			BaseSetLastNTError(STATUS_INVALID_PARAMETER);
			return FALSE;
		}
	}

	Status = NtUnmapViewOfSection(ProcessHandle, BaseAddress);
	if (!NT_SUCCESS(Status)) {
		BaseSetLastNTError(Status);
		return FALSE;
	}

	return TRUE;
}

KXBASEAPI BOOL WINAPI UnmapViewOfFileEx(
	IN	PVOID	BaseAddress,
	IN	ULONG	UnmapFlags)
{
	return UnmapViewOfFile2(NtCurrentProcess(), BaseAddress, UnmapFlags);
}

KXBASEAPI PVOID WINAPI MapViewOfFile3(
	IN		HANDLE					SectionHandle,
	IN		HANDLE					ProcessHandle OPTIONAL,
	IN		PVOID					BaseAddress OPTIONAL,
	IN		ULONGLONG				Offset,
	IN		SIZE_T					ViewSize,
	IN		ULONG					AllocationType,
	IN		ULONG					PageProtection,
	IN OUT	MEM_EXTENDED_PARAMETER	*ExtendedParameters OPTIONAL,
	IN		ULONG					ParameterCount)
{
	NTSTATUS Status;
	ULONG PreferredNumaNode;

	PreferredNumaNode = NUMA_NO_PREFERRED_NODE;

	if (AllocationType & ~(MEM_REPLACE_PLACEHOLDER | MEM_LARGE_PAGES | MEM_TOP_DOWN | MEM_RESERVE | MEM_ROTATE)) {
		BaseSetLastNTError(STATUS_INVALID_PARAMETER);
		return NULL;
	}

	if (ExtendedParameters) {
		ULONG Index;

		for (Index = 0; Index < ParameterCount; ++Index) {
			switch (ExtendedParameters[Index].Type) {
			case MemExtendedParameterAddressRequirements:
				// TODO: Unimplemented. It's possible to do this but I couldn't
				// be bothered at the moment especially since the implementation
				// for this will be moved to kernel mode later on anyway.
				KexLogWarningEvent(L"Address requirements were specified to MapViewOfFile3");
				BaseSetLastNTError(STATUS_INVALID_PARAMETER);
				return NULL;
			case MemExtendedParameterNumaNode:
				PreferredNumaNode = ExtendedParameters[Index].ULong;
				break;
			default:
				BaseSetLastNTError(STATUS_INVALID_PARAMETER);
				return NULL;
			}
		}
	}

	if (ProcessHandle == NULL) {
		ProcessHandle = NtCurrentProcess();
	}

	Status = NtMapViewOfSection(
		SectionHandle,
		ProcessHandle,
		&BaseAddress,
		0,
		0,
		(PLONGLONG) &Offset,
		&ViewSize,
		ViewShare,
		AllocationType | (PreferredNumaNode + 1),
		PageProtection);

	if (!NT_SUCCESS(Status)) {
		BaseSetLastNTError(Status);
		return NULL;
	}

	return BaseAddress;
}

KXBASEAPI PVOID WINAPI MapViewOfFile3FromApp(
	IN		HANDLE					SectionHandle,
	IN		HANDLE					ProcessHandle OPTIONAL,
	IN		PVOID					BaseAddress OPTIONAL,
	IN		ULONGLONG				Offset,
	IN		SIZE_T					ViewSize,
	IN		ULONG					AllocationType,
	IN		ULONG					PageProtection,
	IN OUT	MEM_EXTENDED_PARAMETER	*ExtendedParameters OPTIONAL,
	IN		ULONG					ParameterCount)
{
	if (PageProtection & (PAGE_EXECUTE_WRITECOPY | PAGE_EXECUTE_READWRITE)) {
		RtlSetLastWin32Error(ERROR_INVALID_PARAMETER);
		return NULL;
	}

	if (BaseAddress != NULL && (AllocationType & MEM_REPLACE_PLACEHOLDER)) {
		RtlSetLastWin32Error(ERROR_INVALID_PARAMETER);
		return NULL;
	}

	return MapViewOfFile3(
		SectionHandle,
		ProcessHandle,
		BaseAddress,
		Offset,
		ViewSize,
		AllocationType,
		PageProtection,
		ExtendedParameters,
		ParameterCount);
}

//
// TODO: Implement NtAllocateVirtualMemoryEx and move most of the extended
// parameter handling logic into that.
//
KXBASEAPI PVOID WINAPI VirtualAlloc2(
	IN		HANDLE					ProcessHandle OPTIONAL,
	IN		PVOID					BaseAddress OPTIONAL,
	IN		SIZE_T					Size,
	IN		ULONG					AllocationType,
	IN		ULONG					PageProtection,
	IN OUT	PMEM_EXTENDED_PARAMETER	ExtendedParameters OPTIONAL,
	IN		ULONG					ParameterCount)
{
	NTSTATUS Status;
	MEM_ADDRESS_REQUIREMENTS AddressRequirements;
	BOOLEAN AddressRequirementsSpecified;
	ULONG NumaNode;
	ULONG_PTR AlignmentGranularity;

	if (ProcessHandle == NULL) {
		ProcessHandle = NtCurrentProcess();
	}

	ASSERT (ProcessHandle == NtCurrentProcess() || VALID_HANDLE(ProcessHandle));

	AlignmentGranularity = ALLOCATION_GRANULARITY;

	// 0x10000 is the hard-coded allocation granularity. It is always the same
	// for all x86 and x64 Windows 7 systems, so there is no need to call
	// GetSystemInfo.
	if (BaseAddress != NULL && (ULONG_PTR) BaseAddress < ALLOCATION_GRANULARITY) {
		KexDebugCheckpoint();
		RtlSetLastWin32Error(ERROR_INVALID_PARAMETER);
		return NULL;
	}

	if (((ULONG_PTR) BaseAddress) & (ALLOCATION_GRANULARITY - 1)) {
		KexDebugCheckpoint();
		BaseSetLastNTError(STATUS_INVALID_PARAMETER);
		return NULL;
	}

	// A zeroed-out AddressRequirements structure is the default behavior of a
	// standard memory allocation.
	RtlZeroMemory(&AddressRequirements, sizeof(AddressRequirements));

	// -1 is a marker value which indicates there is no NUMA node requirement.
	NumaNode = -1;

	//
	// Handle extended parameters.
	// Any memory read from caller-supplied buffers is wrapped with SEH because
	// VirtualAlloc2 is supposed to be a syscall.
	//

	if (ExtendedParameters) {
		ULONG Index;

		try {
			for (Index = 0; Index < ParameterCount; ++Index) {
				switch(ExtendedParameters[Index].Type) {
				case MemExtendedParameterAddressRequirements:
					AddressRequirements = *((PMEM_ADDRESS_REQUIREMENTS) ExtendedParameters[Index].Pointer);
					break;

				case MemExtendedParameterNumaNode:
					NumaNode = ExtendedParameters[Index].ULong;
					break;

				case MemExtendedParameterAttributeFlags:
					// We will ignore requests to allocate non-paged, large,
					// or huge pages. Hopefully the application is ok with us
					// just making a normal allocation here, otherwise - crash.

					if ((ExtendedParameters[Index].ULong64 &
						 ~(MEM_EXTENDED_PARAMETER_NONPAGED |
						   MEM_EXTENDED_PARAMETER_NONPAGED_LARGE |
						   MEM_EXTENDED_PARAMETER_NONPAGED_HUGE)) == 0) {

						KexLogWarningEvent(
							L"An attempt to allocate non-paged memory was ignored\r\n\r\n"
							L"ULong64 = 0x%016llx", ExtendedParameters[Index].ULong64);

						break;
					} else {
						// fall through
					}

				default:
					KexLogWarningEvent(
						L"Unimplemented extended parameters passed to VirtualAlloc2\r\n\r\n"
						L"Type = %llu\r\n"
						L"ULong64/Pointer/Size/Handle/ULong = 0x%016llx",
						ExtendedParameters[Index].Type,
						ExtendedParameters[Index].ULong64);

					KexDebugCheckpoint();
					BaseSetLastNTError(STATUS_INVALID_PARAMETER);
					return NULL;
				}
			}
		} except (EXCEPTION_EXECUTE_HANDLER) {
			BaseSetLastNTError(GetExceptionCode());
			return NULL;
		}
	}
	
	//
	// Clear out any bits from AllocationType which might interfere with the NUMA
	// code below. (This is what Win7 VirtualAlloc(Ex(Numa)) does, btw, even though
	// WinXP doesn't. I assume these bits were ignored by the kernel on XP.)
	//

	AllocationType &= ~0x3F;

	//
	// Please note that all code related to NUMA nodes is, of course, untested because
	// I don't have a system with multiple NUMA nodes. However it matches up with
	// a decompilation of Win7 VirtualAllocExNuma.
	//

	if (NumaNode != -1) {
		ULONG MaxNumaNode;

		if (KexRtlCurrentProcessBitness() == 64) {
			MaxNumaNode = 0x3F;
		} else {
			MaxNumaNode = 0x0F;
		}

		if (NumaNode > MaxNumaNode) {
			KexDebugCheckpoint();
			RtlSetLastWin32Error(ERROR_INVALID_PARAMETER);
			return NULL;
		}

		AllocationType |= NumaNode + 1;
	}

	//
	// Handle address requirements if specified.
	//

	AddressRequirementsSpecified = FALSE;

	if (!RtlIsZeroMemory(&AddressRequirements, sizeof(AddressRequirements))) {
		//
		// Address requirements only make sense when reserving new address space.
		// Committing already reserved address space or using MEM_RESET should not use
		// this code path and it represents an application error.
		//

		if (!(AllocationType & MEM_RESERVE)) {
			KexDebugCheckpoint();
			BaseSetLastNTError(STATUS_INVALID_PARAMETER);
			return NULL;
		}

		//
		// From MSDN: If BaseAddress is not NULL, then any provided MEM_ADDRESS_REQUIREMENTS
		// structure must consist of all zeroes.
		//

		if (BaseAddress != NULL) {
			KexDebugCheckpoint();
			BaseSetLastNTError(STATUS_INVALID_PARAMETER);
			return NULL;
		}

		//
		// Handle one or both of the lowest starting and highest ending addresses being NULL,
		// which in both cases means that there is no respective constraint.
		//

		if (AddressRequirements.LowestStartingAddress == NULL) {
			// Should not attempt to allocate the first 64k of memory.
			AddressRequirements.LowestStartingAddress = (PVOID) AlignmentGranularity;
		}

		if (AddressRequirements.HighestEndingAddress == NULL) {
			// HighestEndingAddress being NULL means there is no upper limit.
			AddressRequirements.HighestEndingAddress = (PVOID) (ULONG_PTR) -1;
		}

		//
		// The start address must be a multiple of the allocation granularity.
		// The end address must be one less than a multiple of the allocation granularity.
		//

		if (((ULONG_PTR) AddressRequirements.LowestStartingAddress) & (ALLOCATION_GRANULARITY - 1)) {
			KexDebugCheckpoint();
			BaseSetLastNTError(STATUS_INVALID_PARAMETER);
			return NULL;
		}

		if (((ULONG_PTR) AddressRequirements.HighestEndingAddress + 1) & (ALLOCATION_GRANULARITY - 1)) {
			KexDebugCheckpoint();
			BaseSetLastNTError(STATUS_INVALID_PARAMETER);
			return NULL;
		}

		//
		// If nonzero, AddressRequirements.Alignment must be greater than or equal to
		// the allocation granularity.
		//

		if (AddressRequirements.Alignment != 0) {
			if (AddressRequirements.Alignment < ALLOCATION_GRANULARITY ||
				!IsPowerOfTwo(AddressRequirements.Alignment)) {

				KexDebugCheckpoint();
				BaseSetLastNTError(STATUS_INVALID_PARAMETER);
				return NULL;
			}

			AlignmentGranularity = (ULONG_PTR) AddressRequirements.Alignment;
			ASSERT (AlignmentGranularity >= ALLOCATION_GRANULARITY);
		}

		//
		// Align the start address to a multiple of the alignment granularity, which can be
		// greater than or equal to the allocation granularity.
		//

		AddressRequirements.LowestStartingAddress = (PVOID) (
			((ULONG_PTR) AddressRequirements.LowestStartingAddress + AlignmentGranularity - 1) &
			 ~(AlignmentGranularity - 1));

		//
		// Check for nonsensical address requirements
		//

		if (AddressRequirements.HighestEndingAddress <= AddressRequirements.LowestStartingAddress) {
			KexDebugCheckpoint();
			BaseSetLastNTError(STATUS_INVALID_PARAMETER);
			return NULL;
		}

		if ((((ULONG_PTR) AddressRequirements.HighestEndingAddress + 1) -
			 (ULONG_PTR) AddressRequirements.LowestStartingAddress) < Size) {

			KexDebugCheckpoint();
			BaseSetLastNTError(STATUS_INVALID_PARAMETER);
			return NULL;
		}

		AddressRequirementsSpecified = TRUE;

		ASSERT (BaseAddress == NULL);
		BaseAddress = AddressRequirements.LowestStartingAddress;
	}

	//
	// Actually allocate the memory now.
	//

RetryAllocation:
	Status = NtAllocateVirtualMemory(
		ProcessHandle,
		&BaseAddress,
		0,
		&Size,
		AllocationType,
		PageProtection);

	//
	// Increase the base address and retry if address requirements were specified.
	//

	if (AddressRequirementsSpecified && Status == STATUS_CONFLICTING_ADDRESSES) {
		NTSTATUS Status2;
		MEMORY_BASIC_INFORMATION BasicInformation;

		//
		// Get the size of the conflicting area so we can try again past it.
		//

		Status2 = NtQueryVirtualMemory(
			ProcessHandle,
			BaseAddress,
			MemoryBasicInformation,
			&BasicInformation,
			sizeof(BasicInformation),
			NULL);

		ASSERT (NT_SUCCESS(Status2));

		if (!NT_SUCCESS(Status2)) {
			goto EndRetryAllocation;
		}

		// Go to end of allocation.
		BaseAddress = RVA_TO_VA(
			BasicInformation.BaseAddress,
			BasicInformation.RegionSize);

		// Align base up to alignment granularity again.
		BaseAddress = (PVOID) (
			((ULONG_PTR) BaseAddress + AlignmentGranularity - 1) &
			 ~(AlignmentGranularity - 1));

		// Check to see whether allocating here would still fit within the provided
		// address requirements.
		ASSERT (BaseAddress >= AddressRequirements.LowestStartingAddress);

		if (RVA_TO_VA(BaseAddress, Size - 1) > AddressRequirements.HighestEndingAddress) {
			goto EndRetryAllocation;
		}

		goto RetryAllocation;
	}

EndRetryAllocation:
	if (!NT_SUCCESS(Status)) {
		KexDebugCheckpoint();
		BaseSetLastNTError(Status);
		return NULL;
	}

	return BaseAddress;
}

KXBASEAPI PVOID WINAPI VirtualAlloc2FromApp(
	IN		HANDLE					ProcessHandle OPTIONAL,
	IN		PVOID					BaseAddress OPTIONAL,
	IN		SIZE_T					Size,
	IN		ULONG					AllocationType,
	IN		ULONG					PageProtection,
	IN OUT	PMEM_EXTENDED_PARAMETER	ExtendedParameters OPTIONAL,
	IN		ULONG					ParameterCount)
{
	if (PageProtection & (PAGE_EXECUTE | PAGE_EXECUTE_READ |
						  PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) {

		RtlSetLastWin32Error(ERROR_INVALID_PARAMETER);
		return NULL;
	}

	return VirtualAlloc2(
		ProcessHandle,
		BaseAddress,
		Size,
		AllocationType,
		PageProtection,
		ExtendedParameters,
		ParameterCount);
}