using System.IO;
using System.Runtime.InteropServices;
using System.Runtime.Intrinsics.X86;
using Microsoft.Win32;

namespace HookshotBuilder;

sealed record SetupHardware(string Cpu, int ProcessorCount, ulong Ram, SetupHardware.Adapter? Gpu)
{
    public const ulong GiB = 1UL << 30;
    public sealed record Adapter(string Name, uint Vendor, ulong Vram);

    public static SetupHardware Detect()
    {
        string? cpu = null;
        Adapter? gpu = null;
        try
        {
            cpu = (Registry.GetValue(@"HKEY_LOCAL_MACHINE\HARDWARE\DESCRIPTION\System\CentralProcessor\0", "ProcessorNameString", null) as string)?.Trim();
        }
        catch (Exception e) when (e is IOException or UnauthorizedAccessException or System.Security.SecurityException) { }
        try { gpu = ReadAdapter(); }
        catch (Exception e) when (e is DllNotFoundException or EntryPointNotFoundException or COMException) { }
        return new(cpu ?? "Windows PC", Environment.ProcessorCount, Memory().TotalPhys, gpu);
    }

    public static int AutomaticWorkers(int processors, ulong available)
    {
        // Leave memory for Windows. The build's own memory gate also checks what is free before starting each compiler.
        var usable = available > 4 * GiB ? available - 4 * GiB : 0;
        return Math.Clamp((int)(usable / (7 * GiB / 2)), 1, Math.Max(1, processors));
    }

    public static int? WorkerOverride()
    {
        var inherited = Environment.GetEnvironmentVariable("HOOKSHOT_JOBS");
        if (!string.IsNullOrWhiteSpace(inherited) && inherited.Trim() != "0") return null;
        var memory = Memory();
        return memory.TotalPhys > 0 ? AutomaticWorkers(Environment.ProcessorCount, memory.AvailPhys) : null;
    }

    public static bool SupportsAvx2 => Avx2.IsSupported;

    public static string DefaultInstall(long required)
    {
        var home = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Games", "KAIROS");
        if (FreeAt(home) >= required) return home;
        var drive = FixedDrives().FirstOrDefault();
        return drive == null ? home : Path.Combine(drive, "Games", "KAIROS");
    }

    public static string DefaultWork(string state, long required)
    {
        if (FreeAt(state) >= required) return state;
        var drive = FixedDrives().FirstOrDefault(d => FreeAt(d) >= required);
        return drive == null ? state : Path.Combine(drive, "KAIROS build files");
    }

    static IEnumerable<string> FixedDrives() => DriveInfo.GetDrives()
        .Where(d => d.DriveType == DriveType.Fixed).Select(d => d.Name)
        .OrderByDescending(FreeAt).ThenBy(d => d, StringComparer.OrdinalIgnoreCase);

    public static long FreeAt(string path)
    {
        try { return new DriveInfo(Path.GetPathRoot(Path.GetFullPath(path))!).AvailableFreeSpace; }
        catch (Exception e) when (e is IOException or ArgumentException or UnauthorizedAccessException) { return -1; }
    }

    static MemoryStatus Memory()
    {
        var status = new MemoryStatus { Length = (uint)Marshal.SizeOf<MemoryStatus>() };
        return GlobalMemoryStatusEx(ref status) ? status : default;
    }

    static Adapter? ReadAdapter()
    {
        var iid = new Guid("770aae78-f26f-4dba-a829-253c83d1b387"); // IDXGIFactory1
        if (CreateDXGIFactory1(ref iid, out var factory) < 0 || factory == IntPtr.Zero) return null;
        try
        {
            var enumerate = Method<EnumAdapters1>(factory, 12);
            Adapter? best = null;
            for (uint index = 0; enumerate(factory, index, out var adapter) == 0; index++)
            {
                try
                {
                    // IDXGIAdapter1 reports a full SIZE_T, including VRAM above 4 GiB.
                    if (Method<GetDesc1>(adapter, 10)(adapter, out var desc) < 0 || (desc.Flags & 3) != 0) continue;
                    var gpu = new Adapter(desc.Description.Trim(), desc.VendorId, desc.VideoMemory.ToUInt64());
                    if (best == null || gpu.Vram > best.Vram) best = gpu;
                }
                finally { Marshal.Release(adapter); }
            }
            return best;
        }
        finally { Marshal.Release(factory); }
    }

    static T Method<T>(IntPtr instance, int slot) where T : Delegate =>
        Marshal.GetDelegateForFunctionPointer<T>(Marshal.ReadIntPtr(Marshal.ReadIntPtr(instance), slot * IntPtr.Size));

    [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate int EnumAdapters1(IntPtr self, uint index, out IntPtr adapter);
    [UnmanagedFunctionPointer(CallingConvention.StdCall)] delegate int GetDesc1(IntPtr self, out AdapterDesc desc);
    [DllImport("dxgi.dll", ExactSpelling = true)] static extern int CreateDXGIFactory1(ref Guid iid, out IntPtr factory);
    [DllImport("kernel32.dll", ExactSpelling = true)] [return: MarshalAs(UnmanagedType.Bool)]
    static extern bool GlobalMemoryStatusEx(ref MemoryStatus status);

    [StructLayout(LayoutKind.Sequential)]
    struct MemoryStatus
    {
        public uint Length, Load;
        public ulong TotalPhys, AvailPhys, TotalPageFile, AvailPageFile, TotalVirtual, AvailVirtual, AvailExtendedVirtual;
    }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct AdapterDesc
    {
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string Description;
        public uint VendorId, DeviceId, SubsystemId, Revision;
        public UIntPtr VideoMemory, SystemMemory, SharedMemory;
        public uint LuidLow;
        public int LuidHigh;
        public uint Flags;
    }
}
