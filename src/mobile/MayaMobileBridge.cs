// The Manager starts this bridge only after the user enables pairing.
// TLS credentials and bearer tokens live in memory for the lifetime of the bridge.
using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Pipes;
using System.Net;
using System.Net.Sockets;
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;

internal static class MayaMobileBridge
{
    [ThreadStatic] static JavaScriptSerializer serializer;
    static JavaScriptSerializer Json { get { return serializer ?? (serializer = new JavaScriptSerializer { MaxJsonLength = 1024 * 1024, RecursionLimit = 32 }); } }
    static readonly object PairLock = new object();
    static string PairCode, Token, PipeName;
    static DateTime PairUntil;
    static int FailedPairs;
    static readonly SemaphoreSlim Clients = new SemaphoreSlim(8);
    static string Hex(byte[] bytes) { return BitConverter.ToString(bytes).Replace("-", ""); }
    static string RandomHex(int bytes)
    {
        byte[] data = new byte[bytes];
        using (var rng = RandomNumberGenerator.Create()) rng.GetBytes(data);
        return Hex(data);
    }
    static bool Equal(string a, string b)
    {
        if (a == null || b == null || a.Length != b.Length) return false;
        int diff = 0;
        for (int i = 0; i < a.Length; ++i) diff |= a[i] ^ b[i];
        return diff == 0;
    }
    static byte[] ReadExact(Stream stream, int count)
    {
        var bytes = new byte[count]; int offset = 0;
        while (offset < count)
        {
            int n = stream.Read(bytes, offset, count - offset);
            if (n <= 0) throw new EndOfStreamException();
            offset += n;
        }
        return bytes;
    }
    static void WriteFrame(Stream stream, string text)
    {
        byte[] bytes = Encoding.UTF8.GetBytes(text);
        if (bytes.Length > 1024 * 1024) throw new InvalidDataException();
        byte[] len = BitConverter.GetBytes(bytes.Length);
        stream.Write(len, 0, 4); stream.Write(bytes, 0, bytes.Length); stream.Flush();
    }
    static string ReadFrame(Stream stream)
    {
        int n = BitConverter.ToInt32(ReadExact(stream, 4), 0);
        if (n < 1 || n > 1024 * 1024) throw new InvalidDataException();
        return new UTF8Encoding(false, true).GetString(ReadExact(stream, n));
    }
    static string Manager(object message)
    {
        using (var pipe = new NamedPipeClientStream(".", PipeName, PipeDirection.InOut, PipeOptions.None))
        {
            pipe.Connect(5000);
            WriteFrame(pipe, Json.Serialize(message));
            return ReadFrame(pipe);
        }
    }
    static string Header(Stream stream)
    {
        var bytes = new List<byte>(); int state = 0;
        while (bytes.Count < 8192)
        {
            int c = stream.ReadByte();
            if (c < 0) throw new EndOfStreamException();
            bytes.Add((byte)c);
            state = (state == 0 && c == 13) ? 1 : (state == 1 && c == 10) ? 2 :
                    (state == 2 && c == 13) ? 3 : (state == 3 && c == 10) ? 4 : 0;
            if (state == 4) return Encoding.ASCII.GetString(bytes.ToArray());
        }
        throw new InvalidDataException();
    }
    static void Reply(Stream stream, int status, string body)
    {
        byte[] content = Encoding.UTF8.GetBytes(body);
        string header = "HTTP/1.1 " + status + (status == 200 ? " OK" : " Error") +
            "\r\nContent-Type: application/json; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: " +
            content.Length + "\r\n\r\n";
        byte[] head = Encoding.ASCII.GetBytes(header);
        stream.Write(head, 0, head.Length); stream.Write(content, 0, content.Length); stream.Flush();
    }
    static Dictionary<string, object> Object(string text)
    {
        var obj = Json.DeserializeObject(text) as Dictionary<string, object>;
        if (obj == null) throw new InvalidDataException();
        return obj;
    }
    static string Field(Dictionary<string, object> obj, string key)
    { object value; return obj.TryGetValue(key, out value) ? value as string : null; }
    static void Handle(TcpClient client, MayaMobileTls server)
    {
        try
        {
            using (client)
            {
                client.ReceiveTimeout = 10000; client.SendTimeout = 10000;
                using (var tls = server.Accept(client.GetStream()))
                {
                    string[] lines = Header(tls).Split(new string[] { "\r\n" }, StringSplitOptions.None);
                    if (lines[0] != "POST /api HTTP/1.1") { Reply(tls, 404, "{}"); return; }
                    int length = -1; string bearer = null; var headers = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                    for (int i = 1; i < lines.Length; i++)
                    {
                        if (lines[i].Length == 0) continue;
                        int colon = lines[i].IndexOf(':');
                        if (colon < 1) throw new InvalidDataException();
                        string key = lines[i].Substring(0, colon).Trim(), value = lines[i].Substring(colon + 1).Trim();
                        if (!headers.Add(key) || key.Equals("Transfer-Encoding", StringComparison.OrdinalIgnoreCase)) throw new InvalidDataException();
                        if (key.Equals("Content-Length", StringComparison.OrdinalIgnoreCase) && !Int32.TryParse(value, out length)) throw new InvalidDataException();
                        if (key.Equals("Authorization", StringComparison.OrdinalIgnoreCase) && value.StartsWith("Bearer ", StringComparison.Ordinal))
                            bearer = value.Substring(7);
                    }
                    if (length < 2 || length > 950000) { Reply(tls, 413, "{}"); return; }
                    var body = Object(new UTF8Encoding(false, true).GetString(ReadExact(tls, length)));
                    string op = Field(body, "op");
                    if (op == "pair")
                    {
                        lock (PairLock)
                        {
                            if (FailedPairs >= 10 || PairCode == null || DateTime.UtcNow > PairUntil || !Equal(PairCode, Field(body, "code")))
                            { FailedPairs++; Reply(tls, 403, "{}"); return; }
                            Token = RandomHex(32); PairCode = null;
                            Reply(tls, 200, Json.Serialize(new { token = Token })); return;
                        }
                    }
                    lock (PairLock) if (Token == null || !Equal(Token, bearer)) { Reply(tls, 401, "{}"); return; }
                    if (op != "list" && op != "history" && op != "image" && op != "text_page" && op != "send" && op != "stop" &&
                        op != "transcribe" && op != "new" && op != "overview" && op != "reasoning" &&
                        op != "approval" && op != "approve" && op != "skills" && op != "skill_set" &&
                        op != "interrupt" && op != "followup")
                    { Reply(tls, 400, "{}"); return; }
                    Reply(tls, 200, Manager(body));
                }
            }
        }
        catch (Exception) { client.Close(); }
        finally { Clients.Release(); }
    }
    static int Main(string[] args)
    {
        AppDomain.CurrentDomain.AssemblyResolve += delegate(object sender, ResolveEventArgs e)
        {
            if (new AssemblyName(e.Name).Name != "BouncyCastle.Cryptography") return null;
            using (var stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("MayaMobile.BouncyCastle.dll"))
            {
                if (stream == null) return null;
                using (var buffer = new MemoryStream()) { stream.CopyTo(buffer); return Assembly.Load(buffer.ToArray()); }
            }
        };
        return Run(args);
    }
    [MethodImpl(MethodImplOptions.NoInlining)]
    static int Run(string[] args)
    {
        bool loopbackTest = args.Length == 3 && args[2] == "--loopback-test";
        if ((args.Length != 2 && !loopbackTest) || args[0] != "--pipe" ||
            !System.Text.RegularExpressions.Regex.IsMatch(args[1], "^MayaMobile-[0-9A-F]{32}$")) return 2;
        PipeName = args[1];
        try
        {
            var server = new MayaMobileTls();
            {
                string fingerprint;
                using (var sha = SHA256.Create()) fingerprint = Hex(sha.ComputeHash(server.CertificateDer));
                PairCode = RandomHex(16); PairUntil = DateTime.UtcNow.AddMinutes(10);
                var listener = new TcpListener(loopbackTest ? IPAddress.Loopback : IPAddress.Any, 0);
                listener.Start(8);
                int port = ((IPEndPoint)listener.LocalEndpoint).Port;
                Manager(new { op = "hello", fingerprint = fingerprint, code = PairCode, port = port });
                while (true)
                {
                    var client = listener.AcceptTcpClient();
                    if (!Clients.Wait(0)) { client.Close(); continue; }
                    ThreadPool.QueueUserWorkItem(delegate { Handle(client, server); });
                }
            }
        }
        catch (Exception) { return 1; }
    }
}
