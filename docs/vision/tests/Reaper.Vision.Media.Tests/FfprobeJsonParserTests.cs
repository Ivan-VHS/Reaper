using Reaper.Vision.Media.FFmpeg;
using Xunit;

namespace Reaper.Vision.Media.Tests;

public sealed class FfprobeJsonParserTests
{
    [Fact]
    public void ParseReadsContainerStreamsAndRationalFrameRate()
    {
        const string json = """
        {
          "format": { "format_name": "matroska,webm", "duration": "12.500" },
          "streams": [
            {
              "codec_type": "video",
              "codec_name": "av1",
              "width": 3840,
              "height": 2160,
              "avg_frame_rate": "30000/1001"
            },
            { "codec_type": "audio", "codec_name": "opus" }
          ]
        }
        """;

        var info = FfprobeJsonParser.Parse(json, "sample.mkv");

        Assert.Equal("matroska,webm", info.FormatName);
        Assert.Equal(TimeSpan.FromSeconds(12.5), info.Duration);
        Assert.Equal("av1", info.VideoCodec);
        Assert.Equal("opus", info.AudioCodec);
        Assert.Equal(3840, info.Width);
        Assert.Equal(2160, info.Height);
        Assert.NotNull(info.FrameRate);
        Assert.InRange(info.FrameRate.GetValueOrDefault(), 29.96, 29.98);
    }

    [Fact]
    public void ParseAcceptsAudioOnlyMedia()
    {
        const string json = """
        {
          "format": { "format_name": "wav", "duration": 2.0 },
          "streams": [
            { "codec_type": "audio", "codec_name": "pcm_s16le" }
          ]
        }
        """;

        var info = FfprobeJsonParser.Parse(json, "voice.wav");

        Assert.Equal("wav", info.FormatName);
        Assert.Equal("pcm_s16le", info.AudioCodec);
        Assert.Null(info.VideoCodec);
        Assert.Null(info.Width);
        Assert.Null(info.FrameRate);
    }

    [Fact]
    public void ParseRejectsMalformedJson()
    {
        Assert.Throws<MediaInspectionException>(
            () => FfprobeJsonParser.Parse("{ invalid", "broken.mp4"));
    }

    [Fact]
    public void ParseRejectsNegativeDuration()
    {
        const string json = """
        {
          "format": { "format_name": "mp4", "duration": "-1" },
          "streams": []
        }
        """;

        Assert.Throws<MediaInspectionException>(
            () => FfprobeJsonParser.Parse(json, "negative.mp4"));
    }

    [Fact]
    public void ParseHandlesMissingStreamsAndDuration()
    {
        const string json = """
        {
          "format": { "format_name": "unknown" }
        }
        """;

        var info = FfprobeJsonParser.Parse(json, "metadata-only.bin");

        Assert.Equal("unknown", info.FormatName);
        Assert.Equal(TimeSpan.Zero, info.Duration);
        Assert.Null(info.VideoCodec);
        Assert.Null(info.AudioCodec);
    }
}
