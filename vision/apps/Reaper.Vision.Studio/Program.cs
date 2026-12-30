using Avalonia;
using Microsoft.Extensions.Hosting;
using Microsoft.Extensions.Logging;
using Reaper.Vision.Core;
using Reaper.Vision.Media.FFmpeg;
using Reaper.Vision.Studio.Views;

namespace Reaper.Vision.Studio;

internal static class Program
{
    [STAThread]
    private static int Main(string[] args)
    {
        HostApplicationBuilder hostBuilder = Host.CreateApplicationBuilder(
            new HostApplicationBuilderSettings
            {
                Args = args,
                ContentRootPath = AppContext.BaseDirectory
            });

        hostBuilder.Logging.ClearProviders();
        hostBuilder.Logging.AddConsole();

        hostBuilder.Services
            .AddReaperVisionCore()
            .AddReaperVisionFfprobe();

        string? ffprobePath = hostBuilder.Configuration["Media:FFmpeg:FfprobePath"];
        string? timeoutValue = hostBuilder.Configuration["Media:FFmpeg:InspectionTimeoutSeconds"];

        hostBuilder.Services.Configure<FfprobeOptions>(options =>
        {
            if (!string.IsNullOrWhiteSpace(ffprobePath))
            {
                options.ExecutablePath = ffprobePath;
            }

            if (int.TryParse(timeoutValue, out int timeoutSeconds) && timeoutSeconds > 0)
            {
                options.InspectionTimeout = TimeSpan.FromSeconds(timeoutSeconds);
            }
        });

        hostBuilder.Services.AddSingleton<MainWindow>();

        using IHost host = hostBuilder.Build();
        host.Start();

        App.Services = host.Services;
        try
        {
            return BuildAvaloniaApp().StartWithClassicDesktopLifetime(args);
        }
        finally
        {
            host.StopAsync().GetAwaiter().GetResult();
        }
    }

    private static AppBuilder BuildAvaloniaApp() =>
        AppBuilder.Configure<App>()
            .UsePlatformDetect();
}
