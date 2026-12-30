using Microsoft.Extensions.DependencyInjection;
using Reaper.Vision.Abstractions.Media;

namespace Reaper.Vision.Media.FFmpeg;

public static class FfmpegServiceCollectionExtensions
{
    public static IServiceCollection AddReaperVisionFfprobe(this IServiceCollection services)
    {
        ArgumentNullException.ThrowIfNull(services);

        services.AddOptions<FfprobeOptions>();
        services.AddSingleton<IMediaInspector, FfprobeMediaInspector>();
        return services;
    }
}
