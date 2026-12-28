namespace Reaper.Vision.Media.FFmpeg;

public sealed class FfprobeOptions
{
    public string ExecutablePath { get; set; } = "ffprobe";

    public TimeSpan InspectionTimeout { get; set; } = TimeSpan.FromSeconds(30);

    public int MaximumOutputCharacters { get; set; } = 4 * 1024 * 1024;
}
