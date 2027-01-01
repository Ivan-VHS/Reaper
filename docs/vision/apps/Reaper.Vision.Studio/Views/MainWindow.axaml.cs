using Avalonia.Controls;
using Avalonia.Interactivity;
using Avalonia.Platform.Storage;
using Microsoft.Extensions.Logging;
using Reaper.Vision.Abstractions.Media;
using Reaper.Vision.Abstractions.Runtime;

namespace Reaper.Vision.Studio.Views;

public partial class MainWindow : Window
{
    private readonly IMediaInspector _mediaInspector;
    private readonly IVisionRuntimeInfo _runtimeInfo;
    private readonly ILogger<MainWindow> _logger;

    public MainWindow(
        IMediaInspector mediaInspector,
        IVisionRuntimeInfo runtimeInfo,
        ILogger<MainWindow> logger)
    {
        InitializeComponent();

        _mediaInspector = mediaInspector;
        _runtimeInfo = runtimeInfo;
        _logger = logger;

        VisionRuntimeDescriptor runtime = _runtimeInfo.GetDescriptor();
        RuntimeText.Text = $"{runtime.FrameworkDescription}\n{runtime.OperatingSystem}\n{runtime.ProcessArchitecture}";
    }

    private async void OnOpenClicked(object? sender, RoutedEventArgs eventArgs)
    {
        _ = sender;
        _ = eventArgs;

        try
        {
            IReadOnlyList<IStorageFile> files = await StorageProvider.OpenFilePickerAsync(
                new FilePickerOpenOptions
                {
                    Title = "Open media file",
                    AllowMultiple = false,
                    FileTypeFilter =
                    [
                        new FilePickerFileType("Video and media")
                        {
                            Patterns =
                            [
                                "*.mp4", "*.mkv", "*.mov", "*.webm", "*.avi",
                                "*.m4v", "*.mpg", "*.mpeg", "*.ts", "*.mxf"
                            ]
                        },
                        new FilePickerFileType("All files")
                        {
                            Patterns = ["*"]
                        }
                    ]
                });

            IStorageFile? selected = files.FirstOrDefault();
            if (selected is null)
            {
                return;
            }

            await InspectAsync(selected.Path.LocalPath);
        }
        catch (Exception exception)
        {
            _logger.LogError(exception, "The media file picker failed.");
            StatusText.Text = $"ERROR · {exception.Message}";
        }
    }

    private async Task InspectAsync(string filePath)
    {
        StatusText.Text = $"INSPECTING · {Path.GetFileName(filePath)}";
        FileNameText.Text = Path.GetFileName(filePath);

        try
        {
            MediaInfo info = await _mediaInspector.InspectAsync(filePath);

            FormatText.Text = info.FormatName;
            VideoText.Text = info.VideoCodec is null
                ? "No video stream"
                : $"{info.VideoCodec} · {info.DisplayResolution} · {info.DisplayFrameRate}";
            AudioText.Text = info.AudioCodec ?? "No audio stream";
            DurationText.Text = info.Duration.ToString(@"hh\:mm\:ss");

            StatusText.Text = "READY · Media metadata loaded successfully.";
            _logger.LogInformation(
                "Inspected {FilePath}: {Format}, {Duration}, {Resolution}",
                info.FilePath,
                info.FormatName,
                info.Duration,
                info.DisplayResolution);
        }
        catch (Exception exception) when (exception is MediaInspectionException or FileNotFoundException)
        {
            FormatText.Text = "—";
            VideoText.Text = "—";
            AudioText.Text = "—";
            DurationText.Text = "—";
            StatusText.Text = $"MEDIA ERROR · {exception.Message}";
            _logger.LogWarning(exception, "Could not inspect {FilePath}.", filePath);
        }
        catch (OperationCanceledException)
        {
            StatusText.Text = "CANCELLED · Inspection was cancelled.";
        }
    }
}
