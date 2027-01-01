using System.Globalization;
using System.Text.Json;
using Reaper.Vision.Abstractions.Media;

namespace Reaper.Vision.Media.FFmpeg;

internal static class FfprobeJsonParser
{
    public static MediaInfo Parse(string json, string filePath)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(json);
        ArgumentException.ThrowIfNullOrWhiteSpace(filePath);

        try
        {
            using JsonDocument document = JsonDocument.Parse(json);
            JsonElement root = document.RootElement;
            JsonElement format = TryGetProperty(root, "format", out JsonElement formatValue)
                ? formatValue
                : default;

            string formatName = ReadString(format, "format_name") ?? "unknown";
            TimeSpan duration = ReadDuration(format);
            JsonElement? video = FindStream(root, "video");
            JsonElement? audio = FindStream(root, "audio");

            return new MediaInfo(
                Path.GetFullPath(filePath),
                formatName,
                duration,
                video is JsonElement videoStream ? ReadString(videoStream, "codec_name") : null,
                audio is JsonElement audioStream ? ReadString(audioStream, "codec_name") : null,
                video is JsonElement videoInfo ? ReadInt32(videoInfo, "width") : null,
                video is JsonElement videoDimensions ? ReadInt32(videoDimensions, "height") : null,
                video is JsonElement videoRate ? ReadFrameRate(videoRate) : null);
        }
        catch (JsonException exception)
        {
            throw new MediaInspectionException("ffprobe returned malformed JSON.", exception);
        }
        catch (FormatException exception)
        {
            throw new MediaInspectionException("ffprobe returned invalid media metadata.", exception);
        }
        catch (OverflowException exception)
        {
            throw new MediaInspectionException("ffprobe returned media metadata outside supported limits.", exception);
        }
    }

    private static JsonElement? FindStream(JsonElement root, string streamType)
    {
        if (!TryGetProperty(root, "streams", out JsonElement streams) ||
            streams.ValueKind != JsonValueKind.Array)
        {
            return null;
        }

        foreach (JsonElement stream in streams.EnumerateArray())
        {
            if (string.Equals(ReadString(stream, "codec_type"), streamType, StringComparison.Ordinal))
            {
                return stream;
            }
        }

        return null;
    }

    private static TimeSpan ReadDuration(JsonElement format)
    {
        if (!TryGetProperty(format, "duration", out JsonElement durationElement))
        {
            return TimeSpan.Zero;
        }

        string? value = durationElement.ValueKind switch
        {
            JsonValueKind.String => durationElement.GetString(),
            JsonValueKind.Number => durationElement.GetRawText(),
            _ => null
        };

        if (string.IsNullOrWhiteSpace(value))
        {
            return TimeSpan.Zero;
        }

        if (!double.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out double seconds) ||
            !double.IsFinite(seconds) ||
            seconds < 0 ||
            seconds > TimeSpan.MaxValue.TotalSeconds)
        {
            throw new FormatException("The media duration is outside the supported range.");
        }

        return TimeSpan.FromSeconds(seconds);
    }

    private static string? ReadString(JsonElement element, string propertyName)
    {
        if (!TryGetProperty(element, propertyName, out JsonElement value) ||
            value.ValueKind != JsonValueKind.String)
        {
            return null;
        }

        return value.GetString();
    }

    private static int? ReadInt32(JsonElement element, string propertyName)
    {
        if (TryGetProperty(element, propertyName, out JsonElement value) &&
            value.ValueKind == JsonValueKind.Number &&
            value.TryGetInt32(out int number) &&
            number > 0)
        {
            return number;
        }

        return null;
    }

    private static double? ReadFrameRate(JsonElement stream)
    {
        string? value = ReadString(stream, "avg_frame_rate") ?? ReadString(stream, "r_frame_rate");
        if (string.IsNullOrWhiteSpace(value))
        {
            return null;
        }

        string[] parts = value.Split('/', StringSplitOptions.TrimEntries);
        if (parts.Length == 2 &&
            double.TryParse(parts[0], NumberStyles.Float, CultureInfo.InvariantCulture, out double numerator) &&
            double.TryParse(parts[1], NumberStyles.Float, CultureInfo.InvariantCulture, out double denominator) &&
            denominator > 0)
        {
            double rate = numerator / denominator;
            return double.IsFinite(rate) && rate > 0 ? rate : null;
        }

        return double.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out double directRate) &&
               double.IsFinite(directRate) &&
               directRate > 0
            ? directRate
            : null;
    }

    private static bool TryGetProperty(JsonElement element, string propertyName, out JsonElement value)
    {
        if (element.ValueKind == JsonValueKind.Object &&
            element.TryGetProperty(propertyName, out value))
        {
            return true;
        }

        value = default;
        return false;
    }
}
