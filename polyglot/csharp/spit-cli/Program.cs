using Reaper.SPIT;
using Reaper.SPIT.Roslyn;
using System.Text;

internal static class Program
{
    private const int Success = 0;
    private const int Findings = 1;
    private const int Failed = 2;
    private const int Usage = 64;

    public static int Main(string[] args)
    {
        if (args.Length == 0 || IsHelp(args[0]))
        {
            PrintUsage();
            return args.Length == 0 ? Usage : Success;
        }

        try
        {
            return args[0].ToLowerInvariant() switch
            {
                "doctor" => RunDoctor(args),
                "impact" => RunImpact(args),
                "plan" => RunPlan(args),
                "api" => RunApi(args),
                _ => UnknownCommand(args[0])
            };
        }
        catch (Exception error) when (
            error is IOException or UnauthorizedAccessException or
            ArgumentException or InvalidOperationException or KeyNotFoundException or System.Text.Json.JsonException)
        {
            Console.Error.WriteLine($"spit: {error.Message}");
            return Failed;
        }
    }


    private static int RunApi(string[] args)
    {
        if (args.Length < 2)
            return InvalidArguments("api requires snapshot or compare.");

        switch (args[1].ToLowerInvariant())
        {
            case "snapshot":
            {
                if (args.Length != 5 || args[3] != "--out")
                    return InvalidArguments("api snapshot requires a .csproj path and --out <snapshot.json>.");

                var snapshot = SpitApiRadar.AnalyzeProject(args[2]);
                WriteSnapshotAtomic(args[4], snapshot.ToJson());
                Console.WriteLine("API members: " + snapshot.Members.Count);
                Console.WriteLine("Snapshot digest: " + snapshot.Digest);
                Console.WriteLine("Complete: " + (snapshot.IsComplete ? "yes" : "no"));
                foreach (var diagnostic in snapshot.Diagnostics)
                    Console.Error.WriteLine(diagnostic.Code + " " + diagnostic.SourcePath + ":" + diagnostic.Line + " " + diagnostic.Message);
                return snapshot.IsComplete ? Success : Findings;
            }

            case "compare":
            {
                if (args.Length != 4)
                    return InvalidArguments("api compare requires <baseline.json> <project.csproj>.");

                var baseline = SpitApiSnapshot.Read(args[2]);
                var current = SpitApiRadar.AnalyzeProject(args[3]);
                var comparison = SpitApiRadar.Compare(baseline, current);
                Console.WriteLine(comparison.ToMarkdown());
                foreach (var diagnostic in current.Diagnostics)
                    Console.Error.WriteLine(diagnostic.Code + " " + diagnostic.SourcePath + ":" + diagnostic.Line + " " + diagnostic.Message);
                if (!comparison.IsComplete)
                    return Findings;
                return comparison.BreakingChangeCount > 0 ? 3 : Success;
            }

            default:
                return InvalidArguments("api command must be snapshot or compare.");
        }
    }

    private static void WriteSnapshotAtomic(string path, string contents)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(path);
        var fullPath = Path.GetFullPath(path);
        var directory = Path.GetDirectoryName(fullPath)
            ?? throw new InvalidOperationException("Snapshot output path has no parent directory.");
        Directory.CreateDirectory(directory);

        if (File.Exists(fullPath) &&
            (File.GetAttributes(fullPath) & FileAttributes.ReparsePoint) != 0)
        {
            throw new InvalidOperationException("SPIT refuses to replace a symbolic-link snapshot target.");
        }

        var temporaryPath = Path.Combine(directory, ".spit-api-" + Guid.NewGuid().ToString("N") + ".tmp");
        try
        {
            File.WriteAllText(temporaryPath, contents, new UTF8Encoding(false));
            File.Move(temporaryPath, fullPath, overwrite: true);
        }
        finally
        {
            if (File.Exists(temporaryPath))
                File.Delete(temporaryPath);
        }
    }

    private static int RunDoctor(string[] args)
    {
        if (args.Length > 2)
            return InvalidArguments("doctor accepts at most one workspace path.");

        var workspace = args.Length == 2 ? args[1] : Environment.CurrentDirectory;
        var report = SPIT.ExamineWorkspace(workspace);

        Console.WriteLine(report.ToMarkdown());
        return GetReportExitCode(report);
    }

    private static int RunImpact(string[] args)
    {
        if (args.Length != 3)
            return InvalidArguments("impact requires a workspace path and a project path.");

        var report = SPIT.ExamineWorkspace(args[1]);
        var impacted = report.AnalyzeImpact(args[2]);

        Console.WriteLine($"Workspace digest: {report.Digest}");
        Console.WriteLine($"Selected project: {args[2]}");
        Console.WriteLine($"Downstream consumers: {impacted.Count}");

        foreach (var entry in impacted)
            Console.WriteLine($"{entry.Depth,2}  {entry.ProjectPath}");

        if (impacted.Count == 0)
            Console.WriteLine("No downstream project consumers were found.");

        return GetReportExitCode(report);
    }

    private static int RunPlan(string[] args)
    {
        if (args.Length != 2)
            return InvalidArguments("plan requires one workspace path.");

        var report = SPIT.ExamineWorkspace(args[1]);
        var plan = report.CreateEvolutionPlan();

        Console.WriteLine($"Workspace digest: {plan.WorkspaceDigest}");
        Console.WriteLine($"Evolution plan digest: {plan.Digest}");
        Console.WriteLine($"Review actions: {plan.Actions.Count}");
        Console.WriteLine();

        foreach (var action in plan.Actions)
        {
            Console.WriteLine($"[{action.Id}] {action.Title}");
            Console.WriteLine($"  Finding: {action.FindingCode}");
            Console.WriteLine($"  {action.Detail}");

            foreach (var project in action.AffectedProjects)
                Console.WriteLine($"  Affected: {project}");

            Console.WriteLine("  Operator decision required; no files were changed.");
            Console.WriteLine();
        }

        return GetReportExitCode(report);
    }

    private static int GetReportExitCode(SpitCompassReport report)
    {
        if (report.Findings.Any(finding =>
                finding.Severity == SpitCompassSeverity.Error))
        {
            return Failed;
        }

        return report.Findings.Any(finding =>
            finding.Severity == SpitCompassSeverity.Warning)
            ? Findings
            : Success;
    }

    private static int UnknownCommand(string command)
    {
        Console.Error.WriteLine($"spit: unknown command '{command}'.");
        PrintUsage();
        return Usage;
    }

    private static int InvalidArguments(string message)
    {
        Console.Error.WriteLine($"spit: {message}");
        PrintUsage();
        return Usage;
    }

    private static bool IsHelp(string value) =>
        value is "-h" or "--help" or "help";

    private static void PrintUsage()
    {
        Console.WriteLine(
            """
            .SPIT — Project Compass & Impact Radar

            Usage:
              spit doctor [workspace]
              spit impact <workspace> <project-path>
              spit plan <workspace>
              spit api snapshot <project.csproj> --out <snapshot.json>
              spit api compare <baseline.json> <project.csproj>
              spit --help

            Commands:
              doctor   Inspect projects, packages and structural risks.
              impact   Show direct and transitive consumers of one project.
              plan     Print digest-bound review actions.
              api      Create a public API baseline or compare it with current source.

            API comparison exit codes: 0 compatible, 3 breaking changes, 1 incomplete analysis.

            Inspection is static and read-only. No project code is executed
            and no project files are modified.
            """);
    }
}
