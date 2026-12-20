// TLS uses Bouncy Castle's managed TLS implementation so pairing works without
// creating a Windows private-key container. The build pins the NuGet package.
using System;
using System.IO;
using Org.BouncyCastle.Asn1.X509;
using Org.BouncyCastle.Crypto;
using Org.BouncyCastle.Crypto.Generators;
using Org.BouncyCastle.Crypto.Operators;
using Org.BouncyCastle.Crypto.Parameters;
using Org.BouncyCastle.Math;
using Org.BouncyCastle.Security;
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

    internal MayaMobileTls()
    {
        var random = new SecureRandom();
        var generator = new RsaKeyPairGenerator();
        generator.Init(new RsaKeyGenerationParameters(BigInteger.ValueOf(65537), random, 2048, 128));
        AsymmetricCipherKeyPair pair = generator.GenerateKeyPair();
        key = pair.Private;
        var name = new X509Name("CN=Maya Win-Manager pairing");
        var cert = new X509V3CertificateGenerator();
        cert.SetSerialNumber(new BigInteger(128, random).SetBit(127));
        cert.SetIssuerDN(name); cert.SetSubjectDN(name);
        cert.SetNotBefore(DateTime.UtcNow.AddMinutes(-5)); cert.SetNotAfter(DateTime.UtcNow.AddDays(1));
        cert.SetPublicKey(pair.Public);
        CertificateDer = cert.Generate(new Asn1SignatureFactory("SHA256WITHRSA", key, random)).GetEncoded();
        certificate = new TlsCertificate(new Org.BouncyCastle.Tls.Crypto.TlsCertificate[] { crypto.CreateCertificate(CertificateDer) });
    }

    sealed class Server : DefaultTlsServer
    {
        readonly MayaMobileTls owner;
        internal Server(MayaMobileTls owner) : base(owner.crypto) { this.owner = owner; }
        public override ProtocolVersion[] GetProtocolVersions() { return new[] { ProtocolVersion.TLSv12 }; }
        protected override TlsCredentialedSigner GetRsaSignerCredentials()
        {
            return new BcDefaultTlsCredentialedSigner(new TlsCryptoParameters(m_context), owner.crypto,
                owner.key, owner.certificate, new SignatureAndHashAlgorithm(HashAlgorithm.sha256, SignatureAlgorithm.rsa));
        }
    }

    internal Stream Accept(Stream transport)
    {
        var protocol = new TlsServerProtocol(transport);
        protocol.Accept(new Server(this));
        return protocol.Stream;
    }
}
