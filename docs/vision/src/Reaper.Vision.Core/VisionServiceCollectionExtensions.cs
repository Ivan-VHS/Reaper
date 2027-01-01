using Microsoft.Extensions.DependencyInjection;
using Microsoft.Extensions.DependencyInjection.Extensions;
using Reaper.Vision.Abstractions.Runtime;

namespace Reaper.Vision.Core;

public static class VisionServiceCollectionExtensions
{
    public static IServiceCollection AddReaperVisionCore(this IServiceCollection services)
    {
        ArgumentNullException.ThrowIfNull(services);

        services.TryAddSingleton<IVisionRuntimeInfo, VisionRuntimeInfo>();
        return services;
    }
}
