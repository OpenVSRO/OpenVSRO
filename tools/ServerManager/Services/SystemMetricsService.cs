using System;
using System.Runtime.InteropServices;

namespace VSRO_188.ServerManager;

public readonly record struct CpuTimeSnapshot(
    ulong Idle,
    ulong Kernel,
    ulong User);

public readonly record struct MemorySnapshot(
    ulong TotalBytes,
    ulong AvailableBytes)
{
    public ulong UsedBytes =>
        TotalBytes >= AvailableBytes
            ? TotalBytes - AvailableBytes
            : 0;

    public double UsedPercent =>
        TotalBytes == 0
            ? 0
            : Math.Clamp(
                UsedBytes * 100d / TotalBytes,
                0,
                100);
}

public static class SystemMetricsService
{
    private static readonly object SyncRoot = new();

    private static DateTime _lastReadUtc =
        DateTime.MinValue;

    private static MemorySnapshot _lastSnapshot;

    [StructLayout(LayoutKind.Sequential)]
    private struct NativeFileTime
    {
        public uint LowDateTime;
        public uint HighDateTime;
    }

    [StructLayout(LayoutKind.Sequential)]
    private struct MemoryStatusEx
    {
        public uint Length;
        public uint MemoryLoad;
        public ulong TotalPhysical;
        public ulong AvailablePhysical;
        public ulong TotalPageFile;
        public ulong AvailablePageFile;
        public ulong TotalVirtual;
        public ulong AvailableVirtual;
        public ulong AvailableExtendedVirtual;
    }

    [DllImport(
        "kernel32.dll",
        SetLastError = true,
        CharSet = CharSet.Auto)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool GlobalMemoryStatusEx(
        ref MemoryStatusEx buffer);

    [DllImport(
        "kernel32.dll",
        SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool GetSystemTimes(
        out NativeFileTime idleTime,
        out NativeFileTime kernelTime,
        out NativeFileTime userTime);

    public static MemorySnapshot GetMemorySnapshot()
    {
        lock (SyncRoot)
        {
            DateTime now =
                DateTime.UtcNow;

            if ((now - _lastReadUtc).TotalMilliseconds < 500 &&
                _lastSnapshot.TotalBytes > 0)
            {
                return _lastSnapshot;
            }

            MemoryStatusEx status =
                new()
                {
                    Length =
                        (uint)Marshal.SizeOf<MemoryStatusEx>()
                };

            if (!GlobalMemoryStatusEx(ref status))
            {
                return _lastSnapshot;
            }

            _lastSnapshot =
                new MemorySnapshot(
                    status.TotalPhysical,
                    status.AvailablePhysical);

            _lastReadUtc =
                now;

            return _lastSnapshot;
        }
    }

    public static CpuTimeSnapshot GetCpuTimeSnapshot()
    {
        if (!GetSystemTimes(
                out NativeFileTime idle,
                out NativeFileTime kernel,
                out NativeFileTime user))
        {
            return default;
        }

        return new CpuTimeSnapshot(
            ToUInt64(idle),
            ToUInt64(kernel),
            ToUInt64(user));
    }

    public static double CalculateCpuPercent(
        CpuTimeSnapshot before,
        CpuTimeSnapshot after)
    {
        ulong idle =
            Delta(
                before.Idle,
                after.Idle);

        ulong kernel =
            Delta(
                before.Kernel,
                after.Kernel);

        ulong user =
            Delta(
                before.User,
                after.User);

        ulong total =
            kernel + user;

        if (total == 0 ||
            idle > total)
        {
            return 0;
        }

        ulong busy =
            total - idle;

        return Math.Clamp(
            busy * 100d / total,
            0,
            100);
    }

    private static ulong Delta(
        ulong before,
        ulong after) =>
        after >= before
            ? after - before
            : 0;

    private static ulong ToUInt64(
        NativeFileTime value) =>
        ((ulong)value.HighDateTime << 32) |
        value.LowDateTime;

    public static string FormatBytes(
        ulong bytes)
    {
        const double gb =
            1024d * 1024d * 1024d;

        const double mb =
            1024d * 1024d;

        if (bytes >= gb)
        {
            return $"{bytes / gb:0.0} GB";
        }

        return $"{bytes / mb:0} MB";
    }
}
