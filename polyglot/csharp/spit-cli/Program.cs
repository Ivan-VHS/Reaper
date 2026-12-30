using Reaper.SPIT;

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
                _ => UnknownCommand(args[0])
            };
        }
        catch (Exception error) when (
            error is IOException or UnauthorizedAccessException or
            ArgumentException or InvalidOperationException or KeyNotFoundException)
        {
            Console.Error.WriteLine($"spit: {error.Message}");
            return Failed;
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

        return report.Findings.Any(finding =>
            finding.Severity == SpitCompassSeverity.Error)
            ? Failed
            : Success;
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
              spit --help

            Commands:
              doctor   Inspect projects, packages and structural risks.
              impact   Show direct and transitive consumers of one project.
              plan     Print digest-bound review actions.

            Inspection is static and read-only. No project code is executed
            and no project files are modified.
            """);
    }
}
