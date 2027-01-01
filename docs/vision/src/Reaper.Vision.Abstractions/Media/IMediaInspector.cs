namespace Reaper.Vision.Abstractions.Media;

public interface IMediaInspector
{
    Task<MediaInfo> InspectAsync(string filePath, CancellationToken cancellationToken = default);
}

public sealed class MediaInspectionException : Exception
{
    public MediaInspectionException(string message)
        : base(message)
    {
    }

    public MediaInspectionException(string message, Exception innerException)
        : base(message, innerException)
    {
    }
}
