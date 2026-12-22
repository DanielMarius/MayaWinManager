// Isolated test host. It launches only its own ephemeral bridge and serves fixture data.
using System;
using System.Diagnostics;
using System.IO;
using System.IO.Pipes;
using System.Net;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;
using Microsoft.Win32.SafeHandles;

internal static class MayaLanDeviceProof
{
    [DllImport("kernel32.dll", SetLastError = true)]
    static extern bool GetNamedPipeClientProcessId(SafePipeHandle pipe, out uint pid);
    static volatile int ChildId;
    static volatile bool Ready, Done;
    static string Pairing;
    static readonly JavaScriptSerializer Json = new JavaScriptSerializer();
    static byte[] Read(Stream stream, int count)
    {
        byte[] data = new byte[count]; int offset = 0;
        while (offset < count)
        {
            int n = stream.Read(data, offset, count - offset);
            if (n == 0) throw new EndOfStreamException();
            offset += n;
        }
        return data;
    }
    static void Write(Stream stream, object value)
    {
        byte[] data = Encoding.UTF8.GetBytes(Json.Serialize(value));
        stream.Write(BitConverter.GetBytes(data.Length), 0, 4);
        stream.Write(data, 0, data.Length); stream.Flush();
    }
    static void Serve(string name)
    {
        try
        {
            while (!Done)
            {
                using (var pipe = new NamedPipeServerStream(name, PipeDirection.InOut, 1))
                {
                    pipe.WaitForConnection();
                    uint pid;
                    if (!GetNamedPipeClientProcessId(pipe.SafePipeHandle, out pid) || pid != (uint)ChildId)
                        continue;
                    int size = BitConverter.ToInt32(Read(pipe, 4), 0);
                    if (size < 1 || size > 1024 * 1024) throw new InvalidDataException();
                    var message = Json.Deserialize<System.Collections.Generic.Dictionary<string, object>>(
                        Encoding.UTF8.GetString(Read(pipe, size)));
                    string op = (string)message["op"];
                    if (op == "hello")
                    {
                        string host = (string)message["address"];
                        byte[] ip = IPAddress.Parse(host).GetAddressBytes(); if (ip.Length != 4 || !(ip[0] == 10 || (ip[0] == 172 && ip[1] >= 16 && ip[1] <= 31) || (ip[0] == 192 && ip[1] == 168))) throw new InvalidDataException();
                        Pairing = "maya-mobile://pair?host=" + host + "&port=" + message["port"] +
                            "&pin=" + message["fingerprint"] + "&code=" + message["code"];
                        Write(pipe, new { ok = true }); Ready = true;
                    }
                    else if (op == "list") Write(pipe, new { chats = new[] { new { id = "fixture" } } });
                    else Write(pipe, new { error = "Unsupported fixture operation." });
                }
            }
        }
        catch (Exception) { Done = true; }
    }
    static int Main(string[] args)
    {
        if (args.Length != 1) return 2;
        string name = "MayaMobile-" + Guid.NewGuid().ToString("N").ToUpperInvariant();
        Process child = null;
        try
        {
            child = Process.Start(new ProcessStartInfo(args[0], "--pipe " + name + " --lan-test")
                { UseShellExecute = false, CreateNoWindow = true });
            ChildId = child.Id;
            var server = new Thread(() => Serve(name)) { IsBackground = true }; server.Start();
            for (int i = 0; i < 300 && !Ready && !Done && !child.HasExited; i++) Thread.Sleep(100);
            if (!Ready) { Console.Error.WriteLine("LAN fixture failed to start."); return 1; }
            // The caller captures this pipe in memory and sends it over SSH stdin.
            Console.WriteLine(Json.Serialize(new { qr = Pairing })); Console.Out.Flush();
            Console.ReadLine();
            return 0;
        }
        finally
        {
            Done = true;
            if (child != null)
            {
                if (!child.HasExited) { child.Kill(); child.WaitForExit(3000); }
                child.Dispose();
            }
        }
    }
}
