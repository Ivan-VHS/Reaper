namespace Reaper.Vision.Abstractions.Runtime;

public sealed record VisionRuntimeDescriptor(
    string ProductVersion,
    string FrameworkDescription,
    string OperatingSystem,
    string ProcessArchitecture,
    bool Is64BitProcess);

public interface IVisionRuntimeInfo
{
    VisionRuntimeDescriptor GetDescriptor();
}
