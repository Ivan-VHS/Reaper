using System.ComponentModel;
using System.Diagnostics;
using System.Text;

namespace Reaper.SPIT;

public enum SpitDotnetOperation
{
    Restore,
    Build,
    Test,
    Run,
    Publish
}

public enum SpitCommandStatus
{
    Completed,
    Denied,
    TimedOut,
    Cancelled,
    FailedToStart
}

public sealed record SpitSdkInventory(
    bool Available,
    IReadOnlyList<string> InstalledSdks,
    string StandardError);

public sealed record SpitCommandResult(
    SpitCommandStatus Status,
    int? ExitCode,
    string StandardOutput,
    string StandardError,
    bool OutputTruncated,
    TimeSpan Elapsed);

public interface ISpitExecutionAuthorizer
{
    ValueTask<bool> AuthorizeAsync(
        string projectPath,
        SpitDotnetOperation operation,
        CancellationToken cancellationToken);
}

public sealed class SpitDenyByDefaultAuthorizer : ISpitExecutionAuthorizer
{
    public ValueTask<bool> AuthorizeAsync(
        string projectPath,
        SpitDotnetOperation operation,
        CancellationToken cancellationToken)
    {
        _ = projectPath;
        _ = operation;
        cancellationToken.ThrowIfCancellationRequested();
        return ValueTask.FromResult(false);
    }
}

public sealed class SpitSdkDiscovery
{
    public async Task<SpitSdkInventory> DiscoverAsync(
        CancellationToken cancellationToken = default)
    {
        var startInfo = new ProcessStartInfo
        {
            FileName = "dotnet",
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true
        };
        startInfo.ArgumentList.Add("--list-sdks");

        try
        {
            using var process = Process.Start(startInfo);
            if (process is null)
                return new SpitSdkInventory(false, [], "The dotnet process did not start.");

            using var timeout = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
            timeout.CancelAfter(TimeSpan.FromSeconds(10));

            var outputTask = process.StandardOutput.ReadToEndAsync();
            var errorTask = process.StandardError.ReadToEndAsync();

            try
            {
                await process.WaitForExitAsync(timeout.Token).ConfigureAwait(false);
            }
            catch (OperationCanceledException)
            {
                TryKill(process);
                if (cancellationToken.IsCancellationRequested)
                    throw;

                return new SpitSdkInventory(false, [], "dotnet --list-sdks timed out.");
            }

            var output = await outputTask.ConfigureAwait(false);
            var error = await errorTask.ConfigureAwait(false);

            var sdks = output
                .Split(['\r', '\n'], StringSplitOptions.RemoveEmptyEntries | StringSplitOptions.TrimEntries)
                .OrderBy(value => value, StringComparer.Ordinal)
                .ToArray();

            return new SpitSdkInventory(process.ExitCode == 0, sdks, error.Trim());
        }
        catch (Win32Exception error)
        {
            return new SpitSdkInventory(false, [], error.Message);
        }
        catch (InvalidOperationException error)
        {
            return new SpitSdkInventory(false, [], error.Message);
        }
    }

    private static void TryKill(Process process)
    {
        try
        {
            if (!process.HasExited)
                process.Kill(entireProcessTree: true);
        }
        catch (InvalidOperationException)
        {
        }
        catch (Win32Exception)
        {
        }
    }
}

/// <summary>
/// Runs official dotnet commands as child processes. Project execution is denied by default.
/// This is supervision, not an operating-system sandbox.
/// </summary>
public sealed class SpitDotnetToolchain
{
    private const int MaximumOutputCharacters = 1_000_000;

    private readonly ISpitExecutionAuthorizer _authorizer;
    private readonly TimeSpan _timeout;

    public SpitDotnetToolchain(
        ISpitExecutionAuthorizer? authorizer = null,
        TimeSpan? timeout = null)
    {
        _authorizer = authorizer ?? new SpitDenyByDefaultAuthorizer();
        _timeout = timeout ?? TimeSpan.FromMinutes(5);

        if (_timeout <= TimeSpan.Zero || _timeout > TimeSpan.FromHours(1))
            throw new ArgumentOutOfRangeException(nameof(timeout), "Timeout must be greater than zero and no longer than one hour.");
    }

    public async Task<SpitCommandResult> ExecuteAsync(
        string projectPath,
        SpitDotnetOperation operation,
        IReadOnlyList<string>? additionalArguments = null,
        CancellationToken cancellationToken = default)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(projectPath);

        var fullPath = Path.GetFullPath(projectPath);
        var projectFile = new FileInfo(fullPath);

        if (!projectFile.Exists)
            throw new FileNotFoundException("C# project file was not found.", fullPath);

        if (!string.Equals(projectFile.Extension, ".csproj", StringComparison.OrdinalIgnoreCase))
            throw new ArgumentException("Only .csproj files can be passed to the .SPIT toolchain.", nameof(projectPath));

        if ((projectFile.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new InvalidOperationException("Symbolic-link project files cannot be executed by .SPIT.");

        if (additionalArguments is not null &&
            additionalArguments.Any(argument => argument is null || argument.Length > 4096))
        {
            throw new ArgumentException("Additional arguments must be non-null and no longer than 4096 characters.", nameof(additionalArguments));
        }

        if (!await _authorizer.AuthorizeAsync(fullPath, operation, cancellationToken).ConfigureAwait(false))
        {
            return new SpitCommandResult(
                SpitCommandStatus.Denied,
                null,
                string.Empty,
                "Project execution was denied by the configured .SPIT policy.",
                false,
                TimeSpan.Zero);
        }

        var startInfo = new ProcessStartInfo
        {
            FileName = "dotnet",
            WorkingDirectory = projectFile.DirectoryName ?? Environment.CurrentDirectory,
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true
        };

        startInfo.Environment["DOTNET_NOLOGO"] = "1";
        startInfo.Environment["DOTNET_CLI_TELEMETRY_OPTOUT"] = "1";

        AddCommandArguments(startInfo, operation, fullPath, additionalArguments?.Count > 0);

        if (additionalArguments is not null)
        {
            foreach (var argument in additionalArguments)
                startInfo.ArgumentList.Add(argument);
        }

        var stopwatch = Stopwatch.StartNew();

        try
        {
            using var process = Process.Start(startInfo);
            if (process is null)
            {
                return new SpitCommandResult(
                    SpitCommandStatus.FailedToStart,
                    null,
                    string.Empty,
                    "The dotnet process did not start.",
                    false,
                    stopwatch.Elapsed);
            }

            var stdoutTask = ReadBoundedAsync(process.StandardOutput);
            var stderrTask = ReadBoundedAsync(process.StandardError);

            using var timeout = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
            timeout.CancelAfter(_timeout);

            var status = SpitCommandStatus.Completed;

            try
            {
                await process.WaitForExitAsync(timeout.Token).ConfigureAwait(false);
            }
            catch (OperationCanceledException)
            {
                status = cancellationToken.IsCancellationRequested
                    ? SpitCommandStatus.Cancelled
                    : SpitCommandStatus.TimedOut;

                TryKill(process);
                await process.WaitForExitAsync(CancellationToken.None).ConfigureAwait(false);
            }

            var stdout = await stdoutTask.ConfigureAwait(false);
            var stderr = await stderrTask.ConfigureAwait(false);

            return new SpitCommandResult(
                status,
                process.HasExited ? process.ExitCode : null,
                stdout.Text,
                stderr.Text,
                stdout.Truncated || stderr.Truncated,
                stopwatch.Elapsed);
        }
        catch (Win32Exception error)
        {
            return new SpitCommandResult(
                SpitCommandStatus.FailedToStart,
                null,
                string.Empty,
                error.Message,
                false,
                stopwatch.Elapsed);
        }
        catch (InvalidOperationException error)
        {
            return new SpitCommandResult(
                SpitCommandStatus.FailedToStart,
                null,
                string.Empty,
                error.Message,
                false,
                stopwatch.Elapsed);
        }
    }

    private static void AddCommandArguments(
        ProcessStartInfo startInfo,
        SpitDotnetOperation operation,
        string projectPath,
        bool hasAdditionalArguments)
    {
        switch (operation)
        {
            case SpitDotnetOperation.Restore:
                startInfo.ArgumentList.Add("restore");
                startInfo.ArgumentList.Add(projectPath);
                break;

            case SpitDotnetOperation.Build:
                startInfo.ArgumentList.Add("build");
                startInfo.ArgumentList.Add(projectPath);
                break;

            case SpitDotnetOperation.Test:
                startInfo.ArgumentList.Add("test");
                startInfo.ArgumentList.Add(projectPath);
                break;

            case SpitDotnetOperation.Run:
                startInfo.ArgumentList.Add("run");
                startInfo.ArgumentList.Add("--project");
                startInfo.ArgumentList.Add(projectPath);
                if (hasAdditionalArguments)
                    startInfo.ArgumentList.Add("--");
                break;

            case SpitDotnetOperation.Publish:
                startInfo.ArgumentList.Add("publish");
                startInfo.ArgumentList.Add(projectPath);
                break;

            default:
                throw new ArgumentOutOfRangeException(nameof(operation));
        }
    }

    private static async Task<(string Text, bool Truncated)> ReadBoundedAsync(StreamReader reader)
    {
        var builder = new StringBuilder();
        var buffer = new char[8192];
        var truncated = false;

        while (true)
        {
            var read = await reader.ReadAsync(buffer.AsMemory()).ConfigureAwait(false);
            if (read == 0)
                break;

            var remaining = MaximumOutputCharacters - builder.Length;
            if (remaining > 0)
            {
                var accepted = Math.Min(remaining, read);
                builder.Append(buffer, 0, accepted);
                truncated |= accepted < read;
            }
            else
            {
                truncated = true;
            }
        }

        return (builder.ToString(), truncated);
    }

    private static void TryKill(Process process)
    {
        try
        {
            if (!process.HasExited)
                process.Kill(entireProcessTree: true);
        }
        catch (InvalidOperationException)
        {
        }
        catch (Win32Exception)
        {
        }
    }
}
