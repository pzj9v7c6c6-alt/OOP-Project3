using System.Diagnostics;
using System.Net;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Security.Cryptography.X509Certificates;
using XoWeb;

var builder = WebApplication.CreateBuilder(args);
builder.Services.AddSignalR();
builder.Services.AddSingleton<RoomManager>();

// Voice chat needs https: browsers only give the microphone to a secure page.
var certificate = VoiceCertificate();
builder.WebHost.ConfigureKestrel(kestrel =>
{
    kestrel.ListenAnyIP(5000);
    // never let the voice port take the whole server down
    if (certificate is not null && PortIsFree(5443))
        kestrel.ListenAnyIP(5443, listen => listen.UseHttps(certificate));
});

var app = builder.Build();

// Fail early and clearly if the native engine is missing.
try
{
    var games = Engine.GameCatalog();
    if (games.Count == 0) throw new InvalidOperationException("the engine returned no games");
}
catch (Exception error)
{
    Console.WriteLine();
    Console.WriteLine("  Could not load the game engine (GameEngine.dll).");
    Console.WriteLine("  " + error.Message);
    Console.WriteLine("  Run run.bat from the project folder; it builds the engine first.");
    Console.WriteLine();
    return;
}

app.UseDefaultFiles();
app.UseStaticFiles();

app.MapHub<GameHub>("/hub");

app.MapGet("/api/games", () =>
{
    var games = Engine.GameCatalog();
    return Results.Content("[" + string.Join(",", games) + "]", "application/json");
});

app.MapGet("/api/health", () => Results.Text("ok"));

app.Lifetime.ApplicationStarted.Register(() =>
{
    Console.WriteLine();
    Console.WriteLine("  Board Game Suite is running.");
    Console.WriteLine("  On this computer : http://localhost:5000");
    foreach (var address in LocalAddresses())
        Console.WriteLine($"  On your wifi    : http://{address}:5000");
    if (certificate is not null)
    {
        Console.WriteLine();
        Console.WriteLine("  Voice chat needs the https links below (the browser only");
        Console.WriteLine("  gives the microphone to a secure page). The first time your");
        Console.WriteLine("  friend opens one, they press Advanced then Proceed once.");
        Console.WriteLine("  On this computer : https://localhost:5443");
        foreach (var address in LocalAddresses())
            Console.WriteLine($"  On your wifi    : https://{address}:5443");
    }
    Console.WriteLine();
    Console.WriteLine("  Press Ctrl+C to stop.");
    Console.WriteLine();

    if (OperatingSystem.IsWindows() && Environment.GetEnvironmentVariable("XO_NO_BROWSER") is null)
    {
        var url = certificate is not null ? "https://localhost:5443" : "http://localhost:5000";
        try { Process.Start(new ProcessStartInfo(url) { UseShellExecute = true }); }
        catch { /* the browser is a convenience, not a requirement */ }
    }
});

app.Run();

/// <summary>A self signed certificate for this machine, kept so the trust prompt appears once.</summary>
static X509Certificate2? VoiceCertificate()
{
    var path = Path.Combine(AppContext.BaseDirectory, "xo-voice.pfx");
    const string password = "xo-voice";

    try
    {
        if (File.Exists(path))
        {
            var existing = new X509Certificate2(path, password);
            if (existing.NotAfter > DateTime.Now.AddDays(7)) return existing;
        }
    }
    catch { /* a broken file is replaced below */ }

    try
    {
        using var rsa = RSA.Create(2048);
        var request = new CertificateRequest("CN=Board Game Suite", rsa,
            HashAlgorithmName.SHA256, RSASignaturePadding.Pkcs1);

        request.CertificateExtensions.Add(new X509BasicConstraintsExtension(false, false, 0, false));
        request.CertificateExtensions.Add(new X509KeyUsageExtension(
            X509KeyUsageFlags.DigitalSignature | X509KeyUsageFlags.KeyEncipherment, false));
        request.CertificateExtensions.Add(new X509EnhancedKeyUsageExtension(
            new OidCollection { new Oid("1.3.6.1.5.5.7.3.1") }, false));

        var names = new SubjectAlternativeNameBuilder();
        names.AddDnsName("localhost");
        try { names.AddDnsName(Dns.GetHostName()); } catch { }
        names.AddIpAddress(IPAddress.Loopback);
        foreach (var address in LocalAddresses())
            if (IPAddress.TryParse(address, out var ip)) names.AddIpAddress(ip);
        request.CertificateExtensions.Add(names.Build());

        using var certificate = request.CreateSelfSigned(
            DateTimeOffset.Now.AddDays(-1), DateTimeOffset.Now.AddYears(2));
        File.WriteAllBytes(path, certificate.Export(X509ContentType.Pfx, password));
        return new X509Certificate2(path, password);
    }
    catch (Exception error)
    {
        Console.WriteLine("  Voice chat is off: could not create the https certificate.");
        Console.WriteLine("  " + error.Message);
        return null;
    }
}

static bool PortIsFree(int port)
{
    try
    {
        var probe = new TcpListener(IPAddress.Any, port);
        probe.Start();
        probe.Stop();
        return true;
    }
    catch { return false; }
}

static IEnumerable<string> LocalAddresses()
{
    foreach (var nic in Dns.GetHostEntry(Dns.GetHostName()).AddressList)
        if (nic.AddressFamily == AddressFamily.InterNetwork && !IPAddress.IsLoopback(nic))
            yield return nic.ToString();
}
