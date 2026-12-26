// The Manager starts this bridge only after the user enables pairing.
// The server identity and API key are protected with Windows DPAPI.
using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Pipes;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Reflection;
using System.Runtime.CompilerServices;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;

internal static class MayaMobileBridge
{
    sealed class NoLanException : Exception { }
    [ThreadStatic] static JavaScriptSerializer serializer;
    static JavaScriptSerializer Json { get { return serializer ?? (serializer = new JavaScriptSerializer { MaxJsonLength = 1024 * 1024, RecursionLimit = 32 }); } }
    static readonly object PairLock = new object();
    static string PairCode, PipeName;
    static bool TestDiagnostics;
    static DateTime PairUntil;
    static int FailedPairs;
    static readonly SemaphoreSlim Clients = new SemaphoreSlim(8);
    static readonly Dictionary<IPAddress, IPAddress> Masks = new Dictionary<IPAddress, IPAddress>();
    internal static bool IsLanAddress(IPAddress address)
    {
        byte[] b = address.GetAddressBytes();
        return b.Length == 4 && (b[0] == 10 || (b[0] == 172 && b[1] >= 16 && b[1] <= 31)
            || (b[0] == 192 && b[1] == 168));
    }
    internal static bool IsOnLink(IPAddress remote, IPAddress local, IPAddress mask)
    {
        if (remote == null || local == null || mask == null || !IsLanAddress(remote) || !IsLanAddress(local))
            return false;
        byte[] r = remote.GetAddressBytes(), l = local.GetAddressBytes(), m = mask.GetAddressBytes();
        if (m.Length != 4) return false;
        bool any = false, zero = false, match = true;
        for (int i = 0; i < 4; ++i)
        {
            if ((r[i] & m[i]) != (l[i] & m[i])) match = false;
            for (int bit = 7; bit >= 0; --bit)
                if ((m[i] & (1 << bit)) == 0) zero = true;
                else { if (zero) return false; any = true; }
        }
        return any && match;
    }
    static List<TcpListener> ListenOnLan(bool lanTest, bool loopbackTest)
    {
        var addresses = new HashSet<IPAddress>();
        if (loopbackTest) addresses.Add(IPAddress.Loopback);
        else foreach (var adapter in NetworkInterface.GetAllNetworkInterfaces())
                if (adapter.OperationalStatus == OperationalStatus.Up)
                    foreach (var entry in adapter.GetIPProperties().UnicastAddresses)
                        if (entry.Address.AddressFamily == AddressFamily.InterNetwork && IsLanAddress(entry.Address) &&
                            IsOnLink(entry.Address, entry.Address, entry.IPv4Mask))
                        {
                            addresses.Add(entry.Address);
                            Masks[entry.Address] = entry.IPv4Mask;
                        }
        if (addresses.Count == 0) throw new NoLanException();
        var listeners = new List<TcpListener>();
        try
        {
            foreach (var address in addresses)
            {
                var listener = new TcpListener(address, lanTest || loopbackTest ? 0 : 8765);
                listener.Start(8);
                listeners.Add(listener);
                if (lanTest || loopbackTest) break;
            }
            return listeners;
        }
        catch
        {
            foreach (var listener in listeners) listener.Stop();
            throw;
        }
    }
    static string Hex(byte[] bytes) { return BitConverter.ToString(bytes).Replace("-", ""); }
    static string RandomHex(int bytes)
    {
        byte[] data = new byte[bytes];
        using (var rng = RandomNumberGenerator.Create()) rng.GetBytes(data);
        return Hex(data);
    }
    static string TokenHash(string token)
    {
        if (token == null || token.Length != 64 || !System.Text.RegularExpressions.Regex.IsMatch(token, "^[0-9A-F]{64}$")) return null;
        using (var sha = SHA256.Create()) return Hex(sha.ComputeHash(Encoding.ASCII.GetBytes(token)));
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
    static string Manager(object message, bool notification = false)
    {
        using (var pipe = new NamedPipeClientStream(".", PipeName, PipeDirection.InOut, PipeOptions.None))
        {
            pipe.Connect(5000);
            WriteFrame(pipe, Json.Serialize(message));
            string reply;
            try { reply = ReadFrame(pipe); }
            catch (IOException) { if (!notification) throw; return String.Empty; }
            // Keep the pipe open until the Manager knows the reply was read.
            try { pipe.WriteByte(0xA5); pipe.Flush(); } catch (IOException) { }
            return reply;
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
        // Keep ordinary replies within one TLS record. Larger replies use bounded writes.
        if (head.Length + content.Length <= 12000)
        {
            byte[] response = new byte[head.Length + content.Length];
            Buffer.BlockCopy(head, 0, response, 0, head.Length);
            Buffer.BlockCopy(content, 0, response, head.Length, content.Length);
            stream.Write(response, 0, response.Length);
        }
        else
        {
            stream.Write(head, 0, head.Length);
            for (int offset = 0; offset < content.Length; offset += 4096)
                stream.Write(content, offset, Math.Min(4096, content.Length - offset));
        }
        stream.Flush();
    }
    static Dictionary<string, object> Object(string text)
    {
        var obj = Json.DeserializeObject(text) as Dictionary<string, object>;
        if (obj == null) throw new InvalidDataException();
        return obj;
    }
    static string Field(Dictionary<string, object> obj, string key)
    { object value; return obj.TryGetValue(key, out value) ? value as string : null; }
    // A close-delimited NDJSON response keeps one pinned TLS connection open for
    // the turn. The Manager remains the sole owner of chat data and run state.
    static void StreamTurn(Stream tls, Dictionary<string, object> body, string deviceHash)
    {
        byte[] head = Encoding.ASCII.GetBytes("HTTP/1.1 200 OK\r\nContent-Type: application/x-ndjson; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
        tls.Write(head, 0, head.Length); tls.Flush();
        body["op"] = "stream_delta";
        long start = System.Diagnostics.Stopwatch.GetTimestamp(), last = start;
        string previousStatus = null;
        try
        {
            while (System.Diagnostics.Stopwatch.GetTimestamp() - start < System.Diagnostics.Stopwatch.Frequency * 1800L)
            {
                var auth = Object(Manager(new { op = "device_authorize", hash = deviceHash }));
                if (!auth.ContainsKey("authorized") || !System.Object.Equals(auth["authorized"], true)) { WriteStreamFrame(tls, "{\"error\":\"Device access revoked.\"}"); return; }
                string reply = Manager(body);
                var frame = Object(reply);
                if (frame.ContainsKey("error")) { WriteStreamFrame(tls, reply); return; }
                object text, reasoning, done, to, ro;
                if (!frame.TryGetValue("text", out text) || !frame.TryGetValue("reasoning", out reasoning) ||
                    !frame.TryGetValue("done", out done) || !frame.TryGetValue("text_offset", out to) ||
                    !frame.TryGetValue("reasoning_offset", out ro)) throw new InvalidDataException();
                body["text_offset"] = to; body["reasoning_offset"] = ro;
                bool changed = !String.IsNullOrEmpty(text as string) || !String.IsNullOrEmpty(reasoning as string);
                object stage, approval;
                frame.TryGetValue("stage", out stage); frame.TryGetValue("approval_pending", out approval);
                object activity; frame.TryGetValue("activity", out activity);
                string status = Convert.ToString(stage) + "|" + Convert.ToString(approval) + "|" + Json.Serialize(activity);
                long now = System.Diagnostics.Stopwatch.GetTimestamp();
                if (changed || status != previousStatus || (done is bool && (bool)done) || now - last >= System.Diagnostics.Stopwatch.Frequency * 3L)
                { WriteStreamFrame(tls, reply); last = now; previousStatus = status; }
                if (done is bool && (bool)done) return;
                if (!changed) Thread.Sleep(200);
            }
            WriteStreamFrame(tls, "{\"error\":\"Stream expired. Reconnect to the chat.\"}");
        }
        catch (IOException) { /* Client closed the stream. */ }
    }
    static void WriteStreamFrame(Stream tls, string json)
    {
        byte[] bytes = Encoding.UTF8.GetBytes(json + "\n");
        if (bytes.Length > 65536) throw new InvalidDataException();
        tls.Write(bytes, 0, bytes.Length); tls.Flush();
    }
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
                            string token = RandomHex(32);
                            string name = Field(body, "device") ?? "Android device";
                            var registration = Object(Manager(new { op = "device_register", hash = TokenHash(token), name = name }));
                            if (registration.ContainsKey("error")) { Reply(tls, 503, "{}"); return; }
                            PairCode = RandomHex(16); PairUntil = DateTime.UtcNow.AddMinutes(10); FailedPairs = 0;
                            Manager(new { op = "pair_code", code = PairCode }, true);
                            Reply(tls, 200, Json.Serialize(new { token = token })); return;
                        }
                    }
                    string hash = TokenHash(bearer);
                    if (hash == null) { Reply(tls, 401, "{}"); return; }
                    var auth = Object(Manager(new { op = "device_authorize", hash = hash }));
                    if (!auth.ContainsKey("authorized") || !System.Object.Equals(auth["authorized"], true)) { Reply(tls, 401, "{}"); return; }
                    if (op == "stream") { StreamTurn(tls, body, hash); return; }
                    if (op != "list" && op != "sync" && op != "history" && op != "image" && op != "text_page" && op != "send" && op != "stop" &&
                        op != "transcribe" && op != "new" && op != "overview" && op != "reasoning" &&
                        op != "approval" && op != "approve" && op != "skills" && op != "skill_set" &&
                        op != "interrupt" && op != "followup" && op != "steer" && op != "queue" && op != "queue_edit" && op != "queue_cancel" && op != "question" && op != "answer_question")
                    { Reply(tls, 400, "{}"); return; }
                    Reply(tls, 200, Manager(body));
                }
            }
        }
        catch (Exception e)
        {
            if (TestDiagnostics) Console.Error.WriteLine("Bridge connection failed: " + e.GetType().Name + ": " + e.Message);
            client.Close();
        }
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
        bool lanTest = args.Length == 3 && args[2] == "--lan-test";
        bool loopbackTest = args.Length == 3 && args[2] == "--loopback-test";
        TestDiagnostics = lanTest || loopbackTest;
        if ((args.Length != 2 && !lanTest && !loopbackTest) || args[0] != "--pipe" ||
            !System.Text.RegularExpressions.Regex.IsMatch(args[1], "^MayaMobile-[0-9A-F]{32}$")) return 2;
        PipeName = args[1];
        try
        {
            string identity = lanTest || loopbackTest ? null : Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "MayaXS", "WinManager", "mobile", "identity.dpapi");
            var server = new MayaMobileTls(identity);
            {
                string fingerprint;
                using (var sha = SHA256.Create()) fingerprint = Hex(sha.ComputeHash(server.CertificateDer));
                PairCode = RandomHex(16); PairUntil = DateTime.UtcNow.AddMinutes(10);
                // Bind only explicit private IPv4 interfaces. Public interfaces never
                // acquire a listener, even if Windows has a permissive firewall rule.
                var listeners = ListenOnLan(lanTest, loopbackTest);
                try
                {
                    int port = ((IPEndPoint)listeners[0].LocalEndpoint).Port;
                    string address = ((IPEndPoint)listeners[0].LocalEndpoint).Address.ToString();
                    var bound = new List<string>();
                    foreach (var listener in listeners) bound.Add(((IPEndPoint)listener.LocalEndpoint).Address.ToString());
                    Manager(new { op = "hello", fingerprint = fingerprint, code = PairCode, port = port,
                                  address = address, addresses = String.Join(", ", bound.ToArray()) }, true);
                    var sockets = new Dictionary<Socket, TcpListener>();
                    foreach (var listener in listeners) sockets.Add(listener.Server, listener);
                    while (true)
                    {
                        var ready = new List<Socket>(sockets.Keys);
                        Socket.Select(ready, null, null, -1);
                        foreach (var socket in ready)
                        {
                            var client = sockets[socket].AcceptTcpClient();
                            var remote = client.Client.RemoteEndPoint as IPEndPoint;
                            var local = client.Client.LocalEndPoint as IPEndPoint;
                            IPAddress mask;
                            bool allowed = remote != null && local != null &&
                                ((loopbackTest && IPAddress.IsLoopback(remote.Address)) ||
                                 (Masks.TryGetValue(local.Address, out mask) && IsOnLink(remote.Address, local.Address, mask)));
                            if (!allowed) { client.Close(); continue; }
                            if (!Clients.Wait(0)) { client.Close(); continue; }
                            ThreadPool.QueueUserWorkItem(delegate { Handle(client, server); });
                        }
                    }
                }
                finally { foreach (var listener in listeners) listener.Stop(); }
            }
        }
        catch (NoLanException)
        {
            try { Manager(new { op = "failure", error = "No private IPv4 LAN interface is available." }, true); }
            catch (Exception) { }
            return 1;
        }
        catch (SocketException)
        {
            try { Manager(new { op = "failure", error = "LAN pairing could not open port 8765. Check whether another application is using it." }, true); }
            catch (Exception) { }
            return 1;
        }
        catch (Exception)
        {
            try { Manager(new { op = "failure", error = "Encrypted LAN pairing could not start. Check the Windows user identity and bridge installation." }, true); }
            catch (Exception) { }
            return 1;
        }
    }
}
