// TLS uses Bouncy Castle's managed TLS implementation so pairing works without
// creating a Windows private-key container. The build pins the NuGet package.
using System;
using System.IO;
using System.Security.Cryptography;
using System.Text;
using Org.BouncyCastle.Asn1.X509;
using Org.BouncyCastle.Crypto;
using Org.BouncyCastle.Crypto.Generators;
using Org.BouncyCastle.Crypto.Operators;
using Org.BouncyCastle.Crypto.Parameters;
using Org.BouncyCastle.Math;
using Org.BouncyCastle.Security;
using Org.BouncyCastle.Pkcs;
using Org.BouncyCastle.Tls;
using Org.BouncyCastle.Tls.Crypto;
using Org.BouncyCastle.Tls.Crypto.Impl.BC;
using Org.BouncyCastle.X509;
using TlsCertificate = Org.BouncyCastle.Tls.Certificate;

internal sealed class MayaMobileTls
{
    readonly BcTlsCrypto crypto = new BcTlsCrypto();
    readonly AsymmetricKeyParameter key;
    readonly TlsCertificate certificate;
    internal readonly byte[] CertificateDer;

    // The test lane is ephemeral. Production keeps the identity and API key
    // encrypted for this Windows user so a paired phone survives a restart.
    internal readonly string ApiKey;
    internal MayaMobileTls(string identityPath)
    {
        var random = new SecureRandom();
        if (identityPath != null && File.Exists(identityPath))
        {
            var info = new FileInfo(identityPath);
            if (info.Length < 1 || info.Length > 65536) throw new InvalidDataException("Invalid mobile identity.");
            byte[] encrypted = File.ReadAllBytes(identityPath);
            byte[] plain = ProtectedData.Unprotect(encrypted, null, DataProtectionScope.CurrentUser);
            try
            {
                using (var stream = new MemoryStream(plain))
                using (var reader = new BinaryReader(stream))
                {
                    if (reader.ReadInt32() != 1) throw new InvalidDataException("Unknown mobile identity version.");
                    CertificateDer = ReadPart(reader);
                    key = PrivateKeyFactory.CreateKey(ReadPart(reader));
                    byte[] api = ReadPart(reader);
                    if (api.Length != 32 || stream.Position != stream.Length) throw new InvalidDataException("Invalid API key.");
                    ApiKey = BitConverter.ToString(api).Replace("-", "");
                    Array.Clear(api, 0, api.Length);
                }
            }
            finally { Array.Clear(plain, 0, plain.Length); }
            new X509CertificateParser().ReadCertificate(CertificateDer).CheckValidity();
        }
        else
        {
            var generator = new RsaKeyPairGenerator();
            generator.Init(new RsaKeyGenerationParameters(BigInteger.ValueOf(65537), random, 2048, 128));
            AsymmetricCipherKeyPair pair = generator.GenerateKeyPair();
            key = pair.Private;
            var name = new X509Name("CN=Maya Win-Manager pairing");
            var cert = new X509V3CertificateGenerator();
            cert.SetSerialNumber(new BigInteger(128, random).SetBit(127));
            cert.SetIssuerDN(name); cert.SetSubjectDN(name);
            cert.SetNotBefore(DateTime.UtcNow.AddMinutes(-5)); cert.SetNotAfter(DateTime.UtcNow.AddYears(5));
            cert.SetPublicKey(pair.Public);
            CertificateDer = cert.Generate(new Asn1SignatureFactory("SHA256WITHRSA", key, random)).GetEncoded();
            byte[] api = new byte[32]; random.NextBytes(api);
            ApiKey = BitConverter.ToString(api).Replace("-", "");
            if (identityPath != null)
            {
                using (var stream = new MemoryStream())
                {
                    using (var writer = new BinaryWriter(stream, Encoding.UTF8, true))
                    {
                        writer.Write(1); WritePart(writer, CertificateDer);
                        WritePart(writer, PrivateKeyInfoFactory.CreatePrivateKeyInfo(key).GetEncoded());
                        WritePart(writer, api);
                    }
                    byte[] plain = stream.ToArray();
                    try
                    {
                        byte[] encrypted = ProtectedData.Protect(plain, null, DataProtectionScope.CurrentUser);
                        Directory.CreateDirectory(Path.GetDirectoryName(identityPath));
                        using (var file = new FileStream(identityPath, FileMode.CreateNew, FileAccess.Write, FileShare.None))
                            file.Write(encrypted, 0, encrypted.Length);
                    }
                    finally { Array.Clear(plain, 0, plain.Length); }
                }
            }
            Array.Clear(api, 0, api.Length);
        }
        certificate = new TlsCertificate(new Org.BouncyCastle.Tls.Crypto.TlsCertificate[] { crypto.CreateCertificate(CertificateDer) });
    }

    static byte[] ReadPart(BinaryReader reader)
    {
        int length = reader.ReadInt32();
        if (length < 1 || length > 16384) throw new InvalidDataException();
        byte[] part = reader.ReadBytes(length);
        if (part.Length != length) throw new EndOfStreamException();
        return part;
    }
    static void WritePart(BinaryWriter writer, byte[] part) { writer.Write(part.Length); writer.Write(part); }

    sealed class Server : DefaultTlsServer
    {
        readonly MayaMobileTls owner;
        internal Server(MayaMobileTls owner) : base(owner.crypto) { this.owner = owner; }
        public override ProtocolVersion[] GetProtocolVersions() { return new[] { ProtocolVersion.TLSv12 }; }
        public override int[] GetCipherSuites() { return new[] {
            CipherSuite.TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256, CipherSuite.TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384 }; }
        protected override TlsCredentialedSigner GetRsaSignerCredentials()
        {
            return new BcDefaultTlsCredentialedSigner(new TlsCryptoParameters(m_context), owner.crypto,
                owner.key, owner.certificate, new SignatureAndHashAlgorithm(Org.BouncyCastle.Tls.HashAlgorithm.sha256, SignatureAlgorithm.rsa));
        }
    }

    internal Stream Accept(Stream transport)
    {
        var protocol = new TlsServerProtocol(transport);
        protocol.Accept(new Server(this));
        return protocol.Stream;
    }
}
