// Isolated protocol test on an ephemeral private LAN port, with loopback fallback.
using System;
using System.Diagnostics;
using System.IO;
using System.IO.Pipes;
using System.Net.Security;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Security.Authentication;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;

internal static class MayaMobileBridgeTests
{
    [ThreadStatic] static JavaScriptSerializer serializer;
    static JavaScriptSerializer Json { get { return serializer ?? (serializer = new JavaScriptSerializer()); } }
    static volatile bool Stopping;
    static volatile int Port;
    static string Code, Fingerprint, Host, DeviceHash;
    static bool HasPrivateLan()
    {
        foreach (var adapter in NetworkInterface.GetAllNetworkInterfaces())
        {
            if (adapter.OperationalStatus != OperationalStatus.Up) continue;
            foreach (var entry in adapter.GetIPProperties().UnicastAddresses)
            {
                if (entry.Address.AddressFamily != AddressFamily.InterNetwork) continue;
                byte[] b = entry.Address.GetAddressBytes();
                if (b[0] == 10 || (b[0] == 172 && b[1] >= 16 && b[1] <= 31) ||
                    (b[0] == 192 && b[1] == 168)) return true;
            }
        }
        return false;
    }
    static void Check(bool ok, string message) { if (!ok) throw new Exception(message); }
    static byte[] Read(Stream s, int count)
    {
        var b = new byte[count]; int at = 0;
        while (at < count) { int n = s.Read(b, at, count - at); if (n == 0) throw new EndOfStreamException(); at += n; }
        return b;
    }
    static void WriteFrame(Stream s, string text)
    {
        byte[] b = Encoding.UTF8.GetBytes(text), n = BitConverter.GetBytes(b.Length);
        s.Write(n, 0, n.Length); s.Write(b, 0, b.Length); s.Flush();
    }
    static void Serve(string name)
    {
        while (!Stopping)
        {
            try
            {
                using (var pipe = new NamedPipeServerStream(name, PipeDirection.InOut, 1, PipeTransmissionMode.Byte))
                {
                    pipe.WaitForConnection();
                    if (Stopping) return;
                    int count = BitConverter.ToInt32(Read(pipe, 4), 0);
                    Check(count > 0 && count <= 1024 * 1024, "Invalid pipe frame.");
                    var message = Json.Deserialize<System.Collections.Generic.Dictionary<string, object>>(
                        Encoding.UTF8.GetString(Read(pipe, count)));
                    if ((string)message["op"] == "hello")
                    {
                        Code = (string)message["code"]; Fingerprint = (string)message["fingerprint"];
                        Host = (string)message["address"];
                        Port = Convert.ToInt32(message["port"]);
                    }
                    // The fixture owns its device registry; no user credentials or store are touched.
                    string op = (string)message["op"];
                    if (op == "device_register") { DeviceHash = (string)message["hash"]; WriteFrame(pipe, "{\"ok\":true}"); }
                    else if (op == "device_authorize") WriteFrame(pipe, Json.Serialize(new { authorized = DeviceHash != null && DeviceHash == (string)message["hash"] }));
                    // Exercise multiple TLS records through the same bridge as Android.
                    else if (op == "stream_delta")
                    {
                        int offset = Convert.ToInt32(message["text_offset"]);
                        WriteFrame(pipe, Json.Serialize(new { text = offset == 0 ? "first " : "last",
                            reasoning = "", text_offset = offset == 0 ? 6 : 10, reasoning_offset = 0,
                            stage = "Writing", done = offset != 0 }));
                    }
                    else if (message.ContainsKey("large"))
                        WriteFrame(pipe, Json.Serialize(new { ok = true, text = new string('x', 48000) }));
                    else WriteFrame(pipe, "{\"ok\":true}");
                    Check(pipe.ReadByte() == 0xA5, "Missing reply acknowledgement.");
                }
            }
            catch (Exception) { if (!Stopping) Thread.Sleep(20); }
        }
    }
    static string Hex(byte[] bytes) { return BitConverter.ToString(bytes).Replace("-", ""); }
    static string Call(string body, string token, string pin, int expected)
    {
        using (var client = new TcpClient())
        {
            client.Connect(Host, Port);
            client.ReceiveTimeout = 10000; client.SendTimeout = 10000;
            using (var tls = new SslStream(client.GetStream(), false, delegate(object sender,
                System.Security.Cryptography.X509Certificates.X509Certificate cert,
                System.Security.Cryptography.X509Certificates.X509Chain chain, SslPolicyErrors errors)
            {
                using (var sha = SHA256.Create()) return Hex(sha.ComputeHash(cert.GetRawCertData())) == pin;
            }))
            {
                tls.AuthenticateAsClient(Host, null, SslProtocols.Tls12, false);
                byte[] data = Encoding.UTF8.GetBytes(body);
                string header = "POST /api HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + data.Length +
                    "\r\n" + (token == null ? "" : "Authorization: Bearer " + token + "\r\n") + "Connection: close\r\n\r\n";
                byte[] h = Encoding.ASCII.GetBytes(header);
                tls.Write(h, 0, h.Length); tls.Write(data, 0, data.Length); tls.Flush();
                using (var reader = new StreamReader(tls, Encoding.UTF8))
                {
                    string response = reader.ReadToEnd();
                    Check(response.StartsWith("HTTP/1.1 " + expected + " "), "Unexpected HTTP status for " + (Json.Deserialize<System.Collections.Generic.Dictionary<string, object>>(body)["op"] as string) + ": expected " + expected + ", got " + (response.Length >= 12 ? response.Substring(0, 12) : "empty"));
                    int split = response.IndexOf("\r\n\r\n", StringComparison.Ordinal);
                    Check(split >= 0, "Missing response body."); return response.Substring(split + 4);
                }
            }
        }
    }
    static void CheckJavaClient(string java, string classes, string token)
    {
        using (var child = Process.Start(new ProcessStartInfo(java, "-cp \"" + classes + "\" org.danielmarius.maya.PinnedHttpsTest")
            { UseShellExecute = false, CreateNoWindow = true, RedirectStandardInput = true,
              RedirectStandardOutput = true, RedirectStandardError = true }))
        {
            try
            {
                child.StandardInput.WriteLine(Host);
                child.StandardInput.WriteLine(Port);
                child.StandardInput.WriteLine(Fingerprint);
                child.StandardInput.WriteLine(token);
                child.StandardInput.Close();
                Check(child.WaitForExit(30000), "The Java TLS client timed out.");
                string output = child.StandardOutput.ReadToEnd(), error = child.StandardError.ReadToEnd();
                Check(child.ExitCode == 0, "The Java TLS client failed: " + error);
                Console.Write(output);
            }
            finally { if (!child.HasExited) { child.Kill(); child.WaitForExit(3000); } }
        }
    }
    static int Main(string[] args)
    {
        if (args.Length != 1 && args.Length != 3) return 2;
        // Load bytes from the build output so .NET Framework does not treat the
        // executable as a remote assembly on hosts with redirected Documents.
        var type = System.Reflection.Assembly.Load(File.ReadAllBytes(args[0])).GetType("MayaMobileBridge", true);
        var onLink = type.GetMethod("IsOnLink", System.Reflection.BindingFlags.NonPublic | System.Reflection.BindingFlags.Static);
        Func<string, string, string, bool> checkLink = (remote, local, mask) =>
            (bool)onLink.Invoke(null, new object[] { IPAddress.Parse(remote), IPAddress.Parse(local), IPAddress.Parse(mask) });
        Check(checkLink("192.168.1.234", "192.168.1.222", "255.255.255.0"), "Same subnet rejected.");
        Check(!checkLink("192.168.2.1", "192.168.1.222", "255.255.255.0"), "Routed subnet accepted.");
        Check(!checkLink("8.8.8.8", "192.168.1.222", "255.255.255.0"), "Public peer accepted.");
        Check(!checkLink("192.168.1.234", "192.168.1.222", "0.0.0.0"), "Empty mask accepted.");
        Check(!checkLink("192.168.1.234", "192.168.1.222", "255.0.255.0"), "Invalid mask accepted.");
        string pipe = "MayaMobile-" + Guid.NewGuid().ToString("N").ToUpperInvariant();
        var server = new Thread(() => Serve(pipe)) { IsBackground = true }; server.Start();
        Process child = null;
        try
        {
            child = Process.Start(new ProcessStartInfo(args[0], "--pipe " + pipe +
                (HasPrivateLan() ? " --lan-test" : " --loopback-test"))
                { UseShellExecute = false, CreateNoWindow = true, RedirectStandardError = true });
            for (int i = 0; i < 300 && Port == 0 && !child.HasExited; ++i) Thread.Sleep(100);
            if (child.HasExited) throw new Exception("Bridge exited " + child.ExitCode + ": " + child.StandardError.ReadToEnd());
            Check(Port > 0 && Code != null && Fingerprint != null && Fingerprint.Length == 64, "Bridge did not announce pairing.");
            bool rejected = false;
            try { Call("{\"op\":\"list\"}", null, new string('0', 64), 401); }
            catch (AuthenticationException) { rejected = true; }
            catch (IOException) { rejected = true; }
            Check(rejected, "Incorrect TLS pin was accepted.");
            Call("{\"op\":\"list\"}", null, Fingerprint, 401);
            Call("{\"op\":\"pair\",\"code\":\"wrong\"}", null, Fingerprint, 403);
            string originalCode = Code;
            string pair = Call(Json.Serialize(new { op = "pair", code = originalCode, device = "Fixture phone" }), null, Fingerprint, 200);
            string token = (string)Json.Deserialize<System.Collections.Generic.Dictionary<string, object>>(pair)["token"];
            Check(token.Length == 64, "Invalid bearer token.");
            Call(Json.Serialize(new { op = "pair", code = originalCode }), null, Fingerprint, 403);
            Check(Call("{\"op\":\"list\"}", token, Fingerprint, 200).Contains("ok"), "List did not reach Manager.");
            Call("{\"op\":\"stream\"}", null, Fingerprint, 401);
            string stream = Call(Json.Serialize(new { op = "stream", id = "fixture", run = 1, index = 1,
                text_offset = 0, reasoning_offset = 0 }), token, Fingerprint, 200);
            string[] frames = stream.Split(new[] { '\n' }, StringSplitOptions.RemoveEmptyEntries);
            Check(frames.Length == 2 && frames[0].Contains("first ") && frames[1].Contains("last") &&
                frames[1].Contains("\"done\":true"), "Live stream frames were incomplete.");
            Call("{\"op\":\"history\",\"id\":\"fixture\"}", token, Fingerprint, 200);
            Check(Call("{\"op\":\"text_page\",\"id\":\"fixture\"}", token, Fingerprint, 200).Contains("ok"), "Text page did not reach Manager.");
            Call("{\"op\":\"text_page\"}", null, Fingerprint, 401);
            Call("{\"op\":\"send\",\"text\":\"fixture\"}", token, Fingerprint, 200);
            Call("{\"op\":\"stop\"}", token, Fingerprint, 200);
            Call("{\"op\":\"interrupt\",\"id\":\"fixture\",\"run\":1}", token, Fingerprint, 200);
            Call("{\"op\":\"followup\",\"id\":\"fixture\",\"run\":1,\"text\":\"fixture\"}", token, Fingerprint, 200);
            Call("{\"op\":\"interrupt\"}", null, Fingerprint, 401);
            Call("{\"op\":\"followup\"}", null, Fingerprint, 401);
            Call("{\"op\":\"transcribe\"}", token, Fingerprint, 200);
            Check(Call("{\"op\":\"overview\"}", token, Fingerprint, 200).Contains("ok"), "Overview did not reach Manager.");
            Call("{\"op\":\"reasoning\",\"id\":\"fixture\",\"effort\":\"high\"}", token, Fingerprint, 200);
            Call("{\"op\":\"approval\",\"id\":\"fixture\"}", token, Fingerprint, 200);
            Call("{\"op\":\"approve\",\"id\":\"fixture\"}", token, Fingerprint, 200);
            Call("{\"op\":\"skills\"}", token, Fingerprint, 200);
            Call("{\"op\":\"skill_set\",\"name\":\"code-review\",\"enabled\":true}", token, Fingerprint, 200);
            Call("{\"op\":\"skill_set\"}", null, Fingerprint, 401);
            Call("{\"op\":\"approve\"}", null, Fingerprint, 401);
            foreach (string op in new[] { "steer", "queue", "queue_edit", "queue_cancel", "question", "answer_question" }) {
                Call(Json.Serialize(new { op = op }), token, Fingerprint, 200);
                Call(Json.Serialize(new { op = op }), null, Fingerprint, 401);
            }
            if (args.Length == 3 && Host != "127.0.0.1") CheckJavaClient(args[1], args[2], token);
            else if (Host == "127.0.0.1") Console.WriteLine("No private IPv4 interface; Android TLS network check skipped.");
            DeviceHash = null;
            Call("{\"op\":\"list\"}", token, Fingerprint, 401);
            Call("{\"op\":\"unknown\"}", token, Fingerprint, 401);
            Console.WriteLine("Mobile TLS pinning, one-time pairing, authentication and isolated forwarding passed.");
            return 0;
        }
        catch (Exception e) { Console.Error.WriteLine(e.Message); return 1; }
        finally
        {
            Stopping = true;
            if (child != null) {
                if (!child.HasExited) { child.Kill(); child.WaitForExit(3000); }
                var diagnostic = child.StandardError.ReadToEnd();
                if (!String.IsNullOrEmpty(diagnostic)) Console.Error.WriteLine(diagnostic);
                child.Dispose();
            }
        }
    }
}
