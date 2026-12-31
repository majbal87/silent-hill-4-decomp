"""List the kernel functions the Xbox program imports, and where each is used.
The table (address in the header) holds one number (ordinal) per import and ends with a zero. The program file holds no names.
The names below are typed in from memory of the public list of Xbox kernel ordinals (as used by OpenXDK and Cxbx); they are not read from the file.
One check the file allows: a slot that is called (FF 15 / FF 25) should be a function, a slot that is only read should be a variable.
Usage: python3 -I tools/xbox/kernel.py [-v]      -v also lists the places of use"""
import sys, struct, pathlib, collections
R = pathlib.Path(__file__).resolve().parent.parent.parent; sys.path.insert(0, str(R / 'tools/xbox'))
from xbe import Xbe
NAMES = {1: 'AvGetSavedDataAddress', 2: 'AvSendTVEncoderOption', 3: 'AvSetDisplayMode', 4: 'AvSetSavedDataAddress', 8: 'DbgPrint', 15: 'ExAllocatePoolWithTag',
 16: 'ExEventObjectType*', 17: 'ExFreePool', 23: 'ExQueryPoolBlockSize', 24: 'ExQueryNonVolatileSetting', 40: 'HalDiskCachePartitionCount*', 44: 'HalGetInterruptVector',
 46: 'HalReadWritePCISpace', 47: 'HalRegisterShutdownNotification', 49: 'HalReturnToFirmware', 67: 'IoCreateSymbolicLink', 69: 'IoDeleteSymbolicLink', 95: 'KeBugCheck',
 97: 'KeCancelTimer', 98: 'KeConnectInterrupt', 99: 'KeDelayExecutionThread', 100: 'KeDisconnectInterrupt', 107: 'KeInitializeDpc', 109: 'KeInitializeInterrupt',
 113: 'KeInitializeTimerEx', 119: 'KeInsertQueueDpc', 128: 'KeQuerySystemTime', 129: 'KeRaiseIrqlToDpcLevel', 137: 'KeRemoveQueueDpc', 139: 'KeRestoreFloatingPointState',
 142: 'KeSaveFloatingPointState', 145: 'KeSetEvent', 149: 'KeSetTimer', 151: 'KeStallExecutionProcessor', 153: 'KeSynchronizeExecution', 159: 'KeWaitForSingleObject',
 160: 'KfRaiseIrql', 161: 'KfLowerIrql', 164: 'LaunchDataPage*', 165: 'MmAllocateContiguousMemory', 166: 'MmAllocateContiguousMemoryEx', 168: 'MmClaimGpuInstanceMemory',
 171: 'MmFreeContiguousMemory', 173: 'MmGetPhysicalAddress', 175: 'MmLockUnlockBufferPages', 176: 'MmLockUnlockPhysicalPage', 178: 'MmPersistContiguousMemory',
 179: 'MmQueryAddressProtect', 180: 'MmQueryAllocationSize', 182: 'MmSetAddressProtect', 184: 'NtAllocateVirtualMemory', 187: 'NtClose', 190: 'NtCreateFile',
 196: 'NtDeviceIoControlFile', 198: 'NtFlushBuffersFile', 199: 'NtFreeVirtualMemory', 200: 'NtFsControlFile', 202: 'NtOpenFile', 203: 'NtOpenSymbolicLinkObject',
 207: 'NtQueryDirectoryFile', 211: 'NtQueryInformationFile', 215: 'NtQuerySymbolicLinkObject', 217: 'NtQueryVirtualMemory', 218: 'NtQueryVolumeInformationFile',
 219: 'NtReadFile', 225: 'NtSetEvent', 226: 'NtSetInformationFile', 233: 'NtWaitForSingleObject', 234: 'NtWaitForSingleObjectEx', 236: 'NtWriteFile',
 246: 'ObReferenceObjectByHandle', 250: 'ObfDereferenceObject', 255: 'PsCreateSystemThreadEx', 258: 'PsTerminateSystemThread', 269: 'RtlCompareMemoryUlong',
 277: 'RtlEnterCriticalSection', 279: 'RtlEqualString', 289: 'RtlInitAnsiString', 291: 'RtlInitializeCriticalSection', 294: 'RtlLeaveCriticalSection',
 301: 'RtlNtStatusToDosError', 302: 'RtlRaiseException', 312: 'RtlUnwind', 322: 'XboxHardwareInfo*', 323: 'XboxHDKey*', 324: 'XboxKrnlVersion*', 325: 'XboxSignatureKey*',
 326: 'XeImageFileName*', 327: 'XeLoadSection', 328: 'XeUnloadSection', 335: 'XcSHAInit', 336: 'XcSHAUpdate', 337: 'XcSHAFinal', 340: 'XcHMAC',
 354: 'XboxAlternateSignatureKeys*', 356: 'HalBootSMCVideoMode*', 357: 'IdexChannelObject*', 360: 'HalInitiateShutdown'}   # * = a variable in the public list, not a function
x = Xbe(); a = x.thunk; slots = []
while x.u32(a): slots.append((a, x.u32(a))); a += 4
slot = {s: o & 0x7fffffff for s, o in slots}
use = collections.defaultdict(list)   # slot -> (section, address, kind)
for nm, va, vs, ra, rs, fl in x.sec:
    if nm in ('.rdata', '.data', '$$XTIMAGE', '.XTLID'): continue
    d = x.b[ra:ra + rs]
    for s in slot:
        k = struct.pack('<I', s); p = d.find(k)
        while p >= 0:
            pre = d[max(p - 2, 0):p]
            kind = 'call' if pre in (b'\xff\x15', b'\xff\x25') else ('call-reg' if p >= 2 and d[p - 1] in (0x35, 0x3d, 0x1d, 0x2d) and d[p - 2] == 0x8b and False else 'read')
            use[s].append((nm, va + p, kind)); p = d.find(k, p + 1)
print(f'{len(slots)} imports, table {x.thunk:#x} to {a:#x} (ends with a zero); all have the top bit set (by number): {all(o >> 31 for s, o in slots)}')
print('slot      number  name (from memory)              uses: called directly / read into a register; sections')
for s, o in sorted(slots, key=lambda t: t[1] & 0x7fffffff):
    n = o & 0x7fffffff; U = use[s]; c = sum(k == 'call' for _, _, k in U); secs = collections.Counter(nm for nm, _, _ in U)
    print(f'{s:#x}  {n:5}  {NAMES.get(n, "?"):32} {c:3} / {len(U) - c:3}   ' + ', '.join(f'{k} {v}' for k, v in secs.most_common()))
    if '-v' in sys.argv: [print(f'            {nm} {at:#x} {k}') for nm, at, k in U]
# Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)).
