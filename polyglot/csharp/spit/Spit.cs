namespace Reaper.SPIT;

/// <summary>
/// Public entry point for the unified Reaper C# framework.
/// </summary>
public static class SPIT
{
    public const string ProductName = ".SPIT";
    public const string Version = "0.2.0";
    public const string SignatureFeature = "Project Compass, Impact Radar & Roslyn API Radar";

    public static SpitBuilder CreateBuilder() => new();

    /// <summary>
    /// Builds a static project map, reports dependency risks and returns a reviewable evolution plan.
    /// Project files are inspected as data; no MSBuild evaluation or project execution occurs.
    /// </summary>
    public static SpitCompassReport ExamineWorkspace(
        string workspacePath,
        SpitCompassOptions? options = null) =>
        SpitCompass.Analyze(workspacePath, options);
}
