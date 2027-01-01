using System.ComponentModel;
using System.Diagnostics;
using System.Text;
using Microsoft.Extensions.Logging;
using Microsoft.Extensions.Options;
using Reaper.Vision.Abstractions.Media;

namespace Reaper.Vision.Media.FFmpeg;

public sealed class FfprobeMediaInspector : IMediaInspector
{
    private const int MaximumDiagnosticCharacters = 64 * 1024;
    private readonly FfprobeOptions _options;
    private readonly ILogger<FfprobeMediaInspector> _logger;

    public FfprobeMediaInspector(
        IOptions<FfprobeOptions> options,
        ILogger<FfprobeMediaInspector> logger)
    {
        ArgumentNullException.ThrowIfNull(options);
        ArgumentNullException.ThrowIfNull(logger);

        _options = options.Value;
        _logger = logger;

        if (string.IsNullOrWhiteSpace(_options.ExecutablePath))
        {
            throw new ArgumentException("The ffprobe executable path cannot be empty.", nameof(options));
        }

        if (_options.InspectionTimeout <= TimeSpan.Zero)
        {
            throw new ArgumentOutOfRangeException(nameof(options), "The inspection timeout must be positive.");
        }

        if (_options.MaximumOutputCharacters is < 1024 or > 64 * 1024 * 1024)
        {
            throw new ArgumentOutOfRangeException(
                nameof(options),
                "The maximum ffprobe output must be between 1 KiB and 64 MiB.");
        }
    }

    public async Task<MediaInfo> InspectAsync(
        string filePath,
        CancellationToken cancellationToken = default)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(filePath);
        cancellationToken.ThrowIfCancellationRequested();

        string fullPath = Path.GetFullPath(filePath);
        if (!File.Exists(fullPath))
        {
            throw new FileNotFoundException("The selected media file does not exist.", fullPath);
        }

        var startInfo = new ProcessStartInfo
        {
            FileName = _options.ExecutablePath,
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true
        };

        startInfo.ArgumentList.Add("-v");
        startInfo.ArgumentList.Add("error");
        startInfo.ArgumentList.Add("-show_format");
        startInfo.ArgumentList.Add("-show_streams");
        startInfo.ArgumentList.Add("-of");
        startInfo.ArgumentList.Add("json");
        startInfo.ArgumentList.Add(fullPath);

        using var process = new Process { StartInfo = startInfo };
        try
        {
            if (!process.Start())
            {
                throw new MediaInspectionException("ffprobe could not be started.");
            }
        }
        catch (Win32Exception exception)
        {
            throw new MediaInspectionException(
                $"Could not start ffprobe at '{_options.ExecutablePath}'. Install FFmpeg or configure the executable path.",
                exception);
        }
        catch (InvalidOperationException exception)
        {
            throw new MediaInspectionException("The ffprobe process could not be started.", exception);
        }

        using var timeoutSource = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
        timeoutSource.CancelAfter(_options.InspectionTimeout);

        Task<BoundedText> outputTask = ReadBoundedAsync(
            process.StandardOutput,
            _options.MaximumOutputCharacters,
            timeoutSource.Token);
        Task<BoundedText> errorTask = ReadBoundedAsync(
            process.StandardError,
            MaximumDiagnosticCharacters,
            timeoutSource.Token);

        try
        {
            await process.WaitForExitAsync(timeoutSource.Token).ConfigureAwait(false);
        }
        catch (OperationCanceledException)
        {
            TryKill(process);
            try
            {
                await Task.WhenAll(outputTask, errorTask).ConfigureAwait(false);
            }
            catch (OperationCanceledException)
            {
                // The process streams were cancelled after terminating the child process.
            }

            if (cancellationToken.IsCancellationRequested)
            {
                throw;
            }

            throw new MediaInspectionException(
                $"ffprobe exceeded the {_options.InspectionTimeout.TotalSeconds:0.#}-second inspection limit.");
        }

        BoundedText output = await outputTask.ConfigureAwait(false);
        BoundedText error = await errorTask.ConfigureAwait(false);

        if (output.WasTruncated)
        {
            throw new MediaInspectionException(
                $"ffprobe output exceeded the configured {_options.MaximumOutputCharacters:N0}-character limit.");
        }

        if (process.ExitCode != 0)
        {
            string diagnostic = string.IsNullOrWhiteSpace(error.Value)
                ? $"ffprobe exited with code {process.ExitCode}."
                : error.Value.Trim();

            _logger.LogWarning("Media inspection failed for {FilePath}: {Diagnostic}", fullPath, diagnostic);
            throw new MediaInspectionException(diagnostic);
        }

        return FfprobeJsonParser.Parse(output.Value, fullPath);
    }

    private static async Task<BoundedText> ReadBoundedAsync(
        StreamReader reader,
        int maximumCharacters,
        CancellationToken cancellationToken)
    {
        char[] buffer = new char[8192];
        var builder = new StringBuilder(Math.Min(maximumCharacters, buffer.Length));
        bool wasTruncated = false;

        while (true)
        {
            int read = await reader.ReadAsync(buffer.AsMemory(), cancellationToken).ConfigureAwait(false);
            if (read == 0)
            {
                break;
            }

            int remaining = maximumCharacters - builder.Length;
            int appendCount = Math.Min(remaining, read);
            if (appendCount > 0)
            {
                builder.Append(buffer, 0, appendCount);
            }

            if (appendCount < read)
            {
                wasTruncated = true;
            }
        }

        return new BoundedText(builder.ToString(), wasTruncated);
    }

    private static void TryKill(Process process)
    {
        try
        {
            if (!process.HasExited)
            {
                process.Kill(entireProcessTree: true);
                process.WaitForExit(5000);
            }
        }
        catch (InvalidOperationException)
        {
            // The process exited between the state check and Kill.
        }
        catch (Win32Exception)
        {
            // Preserve the original cancellation or timeout outcome.
        }
    }

    private sealed record BoundedText(string Value, bool WasTruncated);
}
