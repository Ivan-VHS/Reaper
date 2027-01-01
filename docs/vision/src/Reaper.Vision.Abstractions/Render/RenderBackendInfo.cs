namespace Reaper.Vision.Abstractions.Render;

public sealed record RenderBackendInfo(
    string BackendId,
    string DisplayName,
    bool IsAvailable,
    bool IsHardwareAccelerated,
    string? Diagnostic);

public interface IRenderBackend
{
    string BackendId { get; }

    ValueTask<RenderBackendInfo> InspectAsync(CancellationToken cancellationToken = default);
}
