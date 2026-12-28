namespace Reaper.Vision.Abstractions.Media;

public sealed record MediaInfo(
    string FilePath,
    string FormatName,
    TimeSpan Duration,
    string? VideoCodec,
    string? AudioCodec,
    int? Width,
    int? Height,
    double? FrameRate)
{
    public string DisplayResolution =>
        Width is > 0 && Height is > 0 ? $"{Width} × {Height}" : "—";

    public string DisplayFrameRate =>
        FrameRate is > 0 ? $"{FrameRate:0.###} fps" : "—";
}
