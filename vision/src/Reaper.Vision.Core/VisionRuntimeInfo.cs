using System.Reflection;
using System.Runtime.InteropServices;
using Reaper.Vision.Abstractions.Runtime;

namespace Reaper.Vision.Core;

public sealed class VisionRuntimeInfo : IVisionRuntimeInfo
{
    private static readonly string ProductVersion =
        Assembly.GetEntryAssembly()?.GetName().Version?.ToString(3) ?? "0.1.0";

    public VisionRuntimeDescriptor GetDescriptor() =>
        new(
            ProductVersion,
            RuntimeInformation.FrameworkDescription,
            RuntimeInformation.OSDescription,
            RuntimeInformation.ProcessArchitecture.ToString(),
            Environment.Is64BitProcess);
}
