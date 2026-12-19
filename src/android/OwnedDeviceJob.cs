// Runs one test-owned process tree in a Windows job. Closing the job cannot affect other processes.
using System;
using System.Diagnostics;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;

internal static class OwnedDeviceJob
{
    [StructLayout(LayoutKind.Sequential)] struct Security { public int size; public IntPtr descriptor; public int inherit; }
    [StructLayout(LayoutKind.Sequential)] struct Startup {
        public int size; public IntPtr reserved, desktop, title; public int x, y, xSize, ySize, xChars, yChars, fill, flags;
        public short show, reservedSize; public IntPtr reservedBytes, input, output, error;
    }
    [StructLayout(LayoutKind.Sequential)] struct ProcessInfo { public IntPtr process, thread; public int pid, tid; }
    [StructLayout(LayoutKind.Sequential)] struct BasicLimits {
        public long processTime, jobTime; public uint flags; public UIntPtr minWorking, maxWorking;
        public uint activeLimit; public UIntPtr affinity; public uint priority, scheduling;
    }
    [StructLayout(LayoutKind.Sequential)] struct IoCounters { public ulong a, b, c, d, e, f; }
    [StructLayout(LayoutKind.Sequential)] struct Limits {
        public BasicLimits basic; public IoCounters io; public UIntPtr processMemory, jobMemory, peakProcess, peakJob;
    }
    [StructLayout(LayoutKind.Sequential)] struct Accounting {
        public long userTime, kernelTime, periodUser, periodKernel; public uint faults, total, active, terminated;
    }
    [DllImport("kernel32", SetLastError=true, CharSet=CharSet.Unicode)] static extern IntPtr CreateJobObject(IntPtr a, string name);
    [DllImport("kernel32", SetLastError=true)] static extern bool SetInformationJobObject(IntPtr job, int type, ref Limits info, int size);
    [DllImport("kernel32", SetLastError=true)] static extern bool QueryInformationJobObject(IntPtr job, int type, out Accounting info, int size, IntPtr returned);
    [DllImport("kernel32", SetLastError=true, CharSet=CharSet.Unicode)] static extern IntPtr CreateFile(string path, uint access, uint share, ref Security security, uint creation, uint flags, IntPtr template);
    [DllImport("kernel32", SetLastError=true, CharSet=CharSet.Unicode)] static extern bool CreateProcess(string app, StringBuilder cmd, IntPtr pa, IntPtr ta, bool inherit, uint flags, IntPtr env, string cwd, ref Startup startup, out ProcessInfo process);
    [DllImport("kernel32", SetLastError=true)] static extern bool AssignProcessToJobObject(IntPtr job, IntPtr process);
    [DllImport("kernel32")] static extern uint ResumeThread(IntPtr thread);
    [DllImport("kernel32")] static extern bool TerminateProcess(IntPtr process, uint code);
    [DllImport("kernel32", SetLastError=true)] static extern bool GetExitCodeProcess(IntPtr process, out uint code);
    [DllImport("kernel32")] static extern bool CloseHandle(IntPtr handle);
    static string Quote(string s)
    {
        if (s.IndexOf('"') >= 0) throw new ArgumentException("Unexpected quote in argument.");
        return "\"" + s + new string('\\', s.Length - s.TrimEnd('\\').Length) + "\"";
    }
    static int Main(string[] args)
    {
        if (args.Length < 4) return 2; // timeout, stop marker, log, executable, arguments
        int seconds; if (!Int32.TryParse(args[0], out seconds) || seconds < 1 || seconds > 1200) return 2;
        IntPtr job = IntPtr.Zero, log = IntPtr.Zero, nul = IntPtr.Zero;
        ProcessInfo child = new ProcessInfo();
        try
        {
            var security = new Security { size = Marshal.SizeOf(typeof(Security)), inherit = 1 };
            log = CreateFile(args[2], 0x40000000, 1, ref security, 1, 0x80, IntPtr.Zero); // CREATE_NEW
            nul = CreateFile("NUL", 0x80000000, 3, ref security, 3, 0x80, IntPtr.Zero);
            if (log == new IntPtr(-1) || nul == new IntPtr(-1)) return 3;
            job = CreateJobObject(IntPtr.Zero, null);
            var limits = new Limits(); limits.basic.flags = 0x2000; // KILL_ON_JOB_CLOSE
            if (job == IntPtr.Zero || !SetInformationJobObject(job, 9, ref limits, Marshal.SizeOf(typeof(Limits)))) return 4;
            var si = new Startup { size = Marshal.SizeOf(typeof(Startup)), flags = 0x100, input = nul, output = log, error = log };
            var command = new StringBuilder(Quote(args[3]));
            for (int i = 4; i < args.Length; i++) command.Append(' ').Append(Quote(args[i]));
            if (!CreateProcess(args[3], command, IntPtr.Zero, IntPtr.Zero, true, 0x08000004, IntPtr.Zero, null, ref si, out child)) return 5;
            if (!AssignProcessToJobObject(job, child.process)) { TerminateProcess(child.process, 6); return 6; }
            if (ResumeThread(child.thread) == 0xffffffff) return 7;
            var timer = Stopwatch.StartNew();
            while (timer.Elapsed.TotalSeconds < seconds && !File.Exists(args[1]))
            {
                Accounting a;
                if (!QueryInformationJobObject(job, 1, out a, Marshal.SizeOf(typeof(Accounting)), IntPtr.Zero)) return 8;
                if (a.active == 0) {
                    uint code;
                    return GetExitCodeProcess(child.process, out code) ? unchecked((int)code) : 8;
                }
                Thread.Sleep(250);
            }
            return File.Exists(args[1]) ? 0 : 124;
        }
        catch (Exception e) { Console.Error.WriteLine(e.Message); return 9; }
        finally
        {
            if (job != IntPtr.Zero) CloseHandle(job);
            if (child.thread != IntPtr.Zero) CloseHandle(child.thread);
            if (child.process != IntPtr.Zero) CloseHandle(child.process);
            if (log != IntPtr.Zero && log != new IntPtr(-1)) CloseHandle(log);
            if (nul != IntPtr.Zero && nul != new IntPtr(-1)) CloseHandle(nul);
        }
    }
}
