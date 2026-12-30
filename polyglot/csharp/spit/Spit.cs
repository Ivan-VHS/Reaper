namespace Reaper.SPIT;

/// <summary>
/// Public entry point for the unified Reaper C# framework.
/// </summary>
public static class SPIT
{
    public const string ProductName = ".SPIT";
    public const string Version = "0.1.0";
    public const string SignatureFeature = "Atomic State Weave";

    public static SpitBuilder CreateBuilder() => new();
}
