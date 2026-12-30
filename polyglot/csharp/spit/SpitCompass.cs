using System.Collections.ObjectModel;
using System.Security.Cryptography;
using System.Text;
using System.Xml;
using System.Xml.Linq;

namespace Reaper.SPIT;

public enum SpitCompassSeverity
{
    Info,
    Warning,
    Error
}

public sealed record SpitCompassOptions
{
    public int MaximumProjects { get; init; } = 512;
    public int MaximumPackageReferences { get; init; } = 10_000;
    public int MaximumVisitedEntries { get; init; } = 20_000;
    public bool IncludeHiddenDirectories { get; init; }
}

public sealed record SpitPackageUse(
    string Id,
    string? Version,
    string VersionSource,
    string? Condition);

public sealed record SpitWorkspaceProject(
    string RelativePath,
    string Sdk,
    IReadOnlyList<string> TargetFrameworks,
    IReadOnlyList<SpitPackageUse> Packages,
    IReadOnlyList<string> ProjectDependencies,
    IReadOnlyList<SpitFrameworkDescriptor> Frameworks);

public sealed record SpitCompassFinding(
    string Code,
    SpitCompassSeverity Severity,
    string Title,
    string Message,
    string ProjectPath,
    IReadOnlyList<string> RelatedPaths,
    string Recommendation);

public sealed record SpitImpactEntry(string ProjectPath, int Depth);

public sealed record SpitCompassAction(
    string Id,
    string FindingCode,
    string Title,
    string Detail,
    IReadOnlyList<string> AffectedProjects,
    bool RequiresHumanChoice);

public sealed class SpitEvolutionPlan
{
    private SpitEvolutionPlan(
        string workspaceDigest,
        IReadOnlyList<SpitCompassAction> actions,
        string digest)
    {
        WorkspaceDigest = workspaceDigest;
        Actions = actions;
        Digest = digest;
    }

    public string WorkspaceDigest { get; }
    public IReadOnlyList<SpitCompassAction> Actions { get; }
    public string Digest { get; }

    internal static SpitEvolutionPlan Create(SpitCompassReport report)
    {
        var actions = report.Findings
            .Where(finding => finding.Severity != SpitCompassSeverity.Info ||
                              finding.Code is "SPIT-I2010" or "SPIT-I2012")
            .Select(finding =>
            {
                var title = finding.Code switch
                {
                    "SPIT-W2003" => "Repair project reference",
                    "SPIT-E2004" => "Break project dependency cycle",
                    "SPIT-W2010" => "Align package versions",
                    "SPIT-W2011" => "Pin floating package version",
                    "SPIT-I2010" => "Enable package lock files",
                    "SPIT-I2012" => "Resolve package version source",
                    _ => "Review workspace finding"
                };

                var affected = finding.RelatedPaths
                    .Append(finding.ProjectPath)
                    .Where(path => !string.IsNullOrWhiteSpace(path))
                    .Distinct(StringComparer.Ordinal)
                    .OrderBy(path => path, StringComparer.Ordinal)
                    .ToArray();

                return new { Finding = finding, Title = title, Affected = affected };
            })
            .OrderBy(item => item.Finding.Code, StringComparer.Ordinal)
            .ThenBy(item => item.Finding.ProjectPath, StringComparer.Ordinal)
            .ThenBy(item => item.Finding.Message, StringComparer.Ordinal)
            .ToArray();

        var materialized = new List<SpitCompassAction>(actions.Length);
        foreach (var item in actions)
        {
            var key = string.Join(
                "\n",
                report.Digest,
                item.Finding.Code,
                item.Finding.ProjectPath,
                item.Finding.Message);

            materialized.Add(new SpitCompassAction(
                "action:" + Hash(key)[..24],
                item.Finding.Code,
                item.Title,
                item.Finding.Recommendation,
                Array.AsReadOnly(item.Affected),
                true));
        }

        var digestText = new StringBuilder();
        Append(digestText, report.Digest);

        foreach (var action in materialized)
        {
            Append(digestText, action.Id);
            Append(digestText, action.Title);
            Append(digestText, action.Detail);

            foreach (var path in action.AffectedProjects)
                Append(digestText, path);
        }

        return new SpitEvolutionPlan(
            report.Digest,
            Array.AsReadOnly(materialized.ToArray()),
            Hash(digestText.ToString()));
    }

    private static void Append(StringBuilder builder, string value)
    {
        builder.Append(value.Length);
        builder.Append(':');
        builder.Append(value);
        builder.Append(';');
    }

    private static string Hash(string value) =>
        Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(value)))
            .ToLowerInvariant();
}

/// <summary>
/// A static, read-only map of a .NET workspace and its likely structural risks.
/// It never evaluates MSBuild, downloads packages, executes project code or changes files.
/// </summary>
public sealed class SpitCompassReport
{
    private readonly Dictionary<string, SpitWorkspaceProject> _byPath;

    internal SpitCompassReport(
        string workspaceRoot,
        IReadOnlyList<SpitWorkspaceProject> projects,
        IReadOnlyList<SpitCompassFinding> findings,
        SpitGraph graph)
    {
        WorkspaceRoot = workspaceRoot;
        Projects = projects;
        Findings = findings;
        Graph = graph;
        Digest = graph.Digest;
        _byPath = projects.ToDictionary(
            project => project.RelativePath,
            PathComparer);
        HealthScore = CalculateHealthScore(findings);
    }

    public string WorkspaceRoot { get; }
    public IReadOnlyList<SpitWorkspaceProject> Projects { get; }
    public IReadOnlyList<SpitCompassFinding> Findings { get; }
    public SpitGraph Graph { get; }
    public string Digest { get; }
    public int HealthScore { get; }

    /// <summary>
    /// Returns direct and transitive projects that depend on the selected project.
    /// The selected project itself is not included.
    /// </summary>
    public IReadOnlyList<SpitImpactEntry> AnalyzeImpact(string projectPath)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(projectPath);

        var selectedPath = NormalizeProjectPath(projectPath);
        if (!_byPath.ContainsKey(selectedPath))
            throw new KeyNotFoundException($"Project is not part of this workspace: {projectPath}");

        var consumers = Projects
            .SelectMany(project => project.ProjectDependencies.Select(dependency =>
                (Dependency: dependency, Consumer: project.RelativePath)))
            .GroupBy(pair => pair.Dependency, PathComparer)
            .ToDictionary(
                group => group.Key,
                group => group.Select(pair => pair.Consumer)
                    .Distinct(PathComparer)
                    .OrderBy(path => path, StringComparer.Ordinal)
                    .ToArray(),
                PathComparer);

        var visited = new HashSet<string>(PathComparer) { selectedPath };
        var pending = new Queue<(string Path, int Depth)>();
        var impacted = new List<SpitImpactEntry>();
        pending.Enqueue((selectedPath, 0));

        while (pending.Count > 0)
        {
            var (current, depth) = pending.Dequeue();

            if (!consumers.TryGetValue(current, out var nextProjects))
                continue;

            foreach (var consumer in nextProjects)
            {
                if (!visited.Add(consumer))
                    continue;

                impacted.Add(new SpitImpactEntry(consumer, depth + 1));
                pending.Enqueue((consumer, depth + 1));
            }
        }

        return Array.AsReadOnly(
            impacted.OrderBy(item => item.Depth)
                .ThenBy(item => item.ProjectPath, StringComparer.Ordinal)
                .ToArray());
    }

    public SpitEvolutionPlan CreateEvolutionPlan() =>
        SpitEvolutionPlan.Create(this);

    public string ToMarkdown()
    {
        var builder = new StringBuilder();
        builder.AppendLine("# .SPIT Project Compass");
        builder.AppendLine();
        builder.AppendLine($"- Workspace: {WorkspaceRoot}");
        builder.AppendLine($"- Projects inspected: {Projects.Count}");
        builder.AppendLine($"- Health score: {HealthScore}/100 (heuristic)");
        builder.AppendLine($"- Workspace digest: {Digest}");
        builder.AppendLine();

        builder.AppendLine("## Project map");
        builder.AppendLine();
        builder.AppendLine("| Project | Target frameworks | Project dependencies | Packages |");
        builder.AppendLine("|---|---|---:|---:|");

        foreach (var project in Projects)
        {
            builder.Append("| ").Append(project.RelativePath).Append(" | ")
                .Append(project.TargetFrameworks.Count == 0
                    ? "not statically declared"
                    : string.Join(", ", project.TargetFrameworks))
                .Append(" | ").Append(project.ProjectDependencies.Count)
                .Append(" | ").Append(project.Packages.Count).AppendLine(" |");
        }

        builder.AppendLine();
        builder.AppendLine("## Findings");
        builder.AppendLine();

        if (Findings.Count == 0)
        {
            builder.AppendLine("No structural findings were produced by the static inspection.");
        }
        else
        {
            foreach (var finding in Findings)
            {
                builder.Append("- **").Append(finding.Severity).Append(" ")
                    .Append(finding.Code).Append(" — ").Append(finding.Title)
                    .Append("**");

                if (!string.IsNullOrWhiteSpace(finding.ProjectPath))
                    builder.Append(" (").Append(finding.ProjectPath).Append(")");

                builder.AppendLine();
                builder.Append("  ").AppendLine(finding.Message);
                builder.Append("  Recommendation: ").AppendLine(finding.Recommendation);
            }
        }

        builder.AppendLine();
        builder.AppendLine("## Evolution plan");
        builder.AppendLine();

        var plan = CreateEvolutionPlan();
        if (plan.Actions.Count == 0)
        {
            builder.AppendLine("No follow-up actions were generated.");
        }
        else
        {
            foreach (var action in plan.Actions)
            {
                builder.Append("- [ ] **").Append(action.Title).Append("** — ")
                    .Append(action.Detail)
                    .Append(" (").Append(action.Id).AppendLine(")");
            }
        }

        builder.AppendLine();
        builder.AppendLine("The report is static evidence, not a successful build or a full MSBuild evaluation.");
        builder.AppendLine("The evolution plan is advisory. It does not modify project files or select package versions.");
        return builder.ToString();
    }

    private string NormalizeProjectPath(string path)
    {
        var candidate = Path.IsPathRooted(path)
            ? Path.GetRelativePath(WorkspaceRoot, Path.GetFullPath(path))
            : path;

        candidate = candidate.Replace('\\', '/');

        var fullPath = Path.GetFullPath(Path.Combine(
            WorkspaceRoot,
            candidate.Replace('/', Path.DirectorySeparatorChar)));

        if (!IsInsideRoot(WorkspaceRoot, fullPath))
            throw new ArgumentException("Project path is outside the inspected workspace.", nameof(path));

        return Path.GetRelativePath(WorkspaceRoot, fullPath).Replace('\\', '/');
    }

    private static int CalculateHealthScore(IReadOnlyList<SpitCompassFinding> findings)
    {
        var penalty = findings.Sum(finding => finding.Severity switch
        {
            SpitCompassSeverity.Error => 25,
            SpitCompassSeverity.Warning => 8,
            SpitCompassSeverity.Info => 1,
            _ => 0
        });

        return Math.Max(0, 100 - penalty);
    }

    internal static StringComparer PathComparer =>
        OperatingSystem.IsWindows() ? StringComparer.OrdinalIgnoreCase : StringComparer.Ordinal;

    internal static bool IsInsideRoot(string root, string candidate)
    {
        var relative = Path.GetRelativePath(root, candidate);
        return !Path.IsPathRooted(relative) &&
               relative != ".." &&
               !relative.StartsWith(".." + Path.DirectorySeparatorChar, StringComparison.Ordinal);
    }
}

/// <summary>
/// Project Compass: inspect a workspace, map its dependency blast radius and create a reviewable plan.
/// </summary>
public static class SpitCompass
{
    private const long MaximumCentralPropsBytes = 2_000_000;

    private static readonly HashSet<string> SkippedDirectories = new(
        [
            ".git", ".hg", ".svn", ".vs", ".idea", "bin", "obj",
            "node_modules", "packages", "TestResults", ".spit"
        ],
        StringComparer.OrdinalIgnoreCase);

    public static SpitCompassReport Analyze(
        string workspacePath,
        SpitCompassOptions? options = null)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(workspacePath);

        var settings = options ?? new SpitCompassOptions();
        ValidateOptions(settings);

        var root = Path.GetFullPath(workspacePath);
        if (File.Exists(root))
        {
            var extension = Path.GetExtension(root);
            if (!extension.Equals(".sln", StringComparison.OrdinalIgnoreCase) &&
                !extension.Equals(".slnx", StringComparison.OrdinalIgnoreCase))
            {
                throw new ArgumentException(
                    "Workspace path must be a directory or solution file (.sln/.slnx).",
                    nameof(workspacePath));
            }

            root = Path.GetDirectoryName(root)
                ?? throw new ArgumentException("Workspace path has no parent directory.", nameof(workspacePath));
        }

        var rootInfo = new DirectoryInfo(root);
        if (!rootInfo.Exists)
            throw new DirectoryNotFoundException($"Workspace directory was not found: {root}");

        if ((rootInfo.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new InvalidOperationException("A symbolic-link workspace root is not inspected.");

        var findings = new List<SpitCompassFinding>();
        var projectFiles = DiscoverProjects(root, settings, findings);
        var drafts = new List<ProjectDraft>(projectFiles.Count);
        var packageReferenceCount = 0;
        var centralCache = new Dictionary<string, IReadOnlyDictionary<string, string>>(
            SpitCompassReport.PathComparer);

        foreach (var projectFile in projectFiles)
        {
            try
            {
                var descriptor = SpitProjectInspector.Inspect(projectFile);
                var relativePath = NormalizeRelativePath(root, projectFile);
                var centralVersions = ReadNearestCentralVersions(
                    root,
                    Path.GetDirectoryName(projectFile)!,
                    centralCache,
                    findings);

                var packages = BuildPackageUses(descriptor, centralVersions);
                var remainingPackages = settings.MaximumPackageReferences - packageReferenceCount;

                if (packages.Count > remainingPackages)
                {
                    packages = packages.Take(Math.Max(0, remainingPackages)).ToArray();
                    findings.Add(new SpitCompassFinding(
                        "SPIT-W2012",
                        SpitCompassSeverity.Warning,
                        "Package inspection limit reached",
                        $"Package references were capped at {settings.MaximumPackageReferences} for this workspace.",
                        relativePath,
                        Array.Empty<string>(),
                        "Narrow the workspace or explicitly increase MaximumPackageReferences before relying on package-drift findings."));
                }

                packageReferenceCount += packages.Count;
                drafts.Add(new ProjectDraft(descriptor, relativePath, packages));
            }
            catch (Exception error) when (
                error is IOException or UnauthorizedAccessException or
                System.Xml.XmlException or InvalidDataException or
                ArgumentException or InvalidOperationException)
            {
                findings.Add(new SpitCompassFinding(
                    "SPIT-E2001",
                    SpitCompassSeverity.Error,
                    "Project could not be inspected",
                    error.Message,
                    NormalizeRelativePath(root, projectFile),
                    Array.Empty<string>(),
                    "Review the project file and its XML or filesystem permissions. No project code was executed."));
            }
        }

        var projectPaths = drafts
            .Select(draft => draft.RelativePath)
            .ToHashSet(SpitCompassReport.PathComparer);
        var completed = new List<SpitWorkspaceProject>(drafts.Count);

        foreach (var draft in drafts)
        {
            var dependencies = ResolveProjectDependencies(
                root,
                draft,
                projectPaths,
                findings);

            var frameworks = SpitFrameworkCatalog.CreateDefault().Detect(draft.Descriptor);
            completed.Add(new SpitWorkspaceProject(
                draft.RelativePath,
                draft.Descriptor.Sdk,
                Array.AsReadOnly(draft.Descriptor.TargetFrameworks.ToArray()),
                Array.AsReadOnly(draft.Packages.ToArray()),
                Array.AsReadOnly(dependencies.ToArray()),
                frameworks));
        }

        completed.Sort((left, right) =>
            StringComparer.Ordinal.Compare(left.RelativePath, right.RelativePath));

        AddPackageFindings(completed, findings);
        AddPackageLockFindings(root, completed, findings);
        var graph = BuildGraph(completed);

        var graphValidation = graph.Validate();
        if (!graphValidation.IsValid)
        {
            findings.Add(new SpitCompassFinding(
                "SPIT-E2004",
                SpitCompassSeverity.Error,
                "Project dependency cycle",
                "The statically resolved project/package graph contains a cycle. Build order cannot be derived deterministically.",
                string.Empty,
                completed.Select(project => project.RelativePath).ToArray(),
                "Break the project-reference cycle by extracting shared contracts or moving shared implementation into a lower-level project."));
        }

        if (completed.Count == 0)
        {
            findings.Add(new SpitCompassFinding(
                "SPIT-E2000",
                SpitCompassSeverity.Error,
                "No C# projects found",
                "The workspace scan did not find an inspectable .csproj file within the configured traversal limits.",
                string.Empty,
                Array.Empty<string>(),
                "Point Project Compass at the solution directory or the directory containing the intended C# projects."));
        }

        findings.Sort(CompareFindings);

        return new SpitCompassReport(
            root,
            Array.AsReadOnly(completed.ToArray()),
            Array.AsReadOnly(findings.ToArray()),
            graph);
    }

    private static void ValidateOptions(SpitCompassOptions options)
    {
        if (options.MaximumProjects is < 1 or > 10_000)
            throw new ArgumentOutOfRangeException(nameof(options), "MaximumProjects must be between 1 and 10000.");

        if (options.MaximumPackageReferences is < 1 or > 500_000)
            throw new ArgumentOutOfRangeException(nameof(options), "MaximumPackageReferences must be between 1 and 500000.");

        if (options.MaximumVisitedEntries is < 1 or > 500_000)
            throw new ArgumentOutOfRangeException(nameof(options), "MaximumVisitedEntries must be between 1 and 500000.");
    }

    private static List<string> DiscoverProjects(
        string root,
        SpitCompassOptions options,
        List<SpitCompassFinding> findings)
    {
        var projects = new List<string>();
        var pending = new Stack<string>();
        pending.Push(root);

        var visited = 0;
        var reachedEntryLimit = false;

        while (pending.Count > 0 && !reachedEntryLimit)
        {
            var directory = pending.Pop();
            string[] files;
            string[] directories;

            try
            {
                files = Directory.GetFiles(directory)
                    .OrderBy(path => path, StringComparer.Ordinal)
                    .ToArray();

                directories = Directory.GetDirectories(directory)
                    .OrderByDescending(path => path, StringComparer.Ordinal)
                    .ToArray();
            }
            catch (Exception error) when (error is IOException or UnauthorizedAccessException)
            {
                findings.Add(new SpitCompassFinding(
                    "SPIT-W2002",
                    SpitCompassSeverity.Warning,
                    "Workspace directory was skipped",
                    error.Message,
                    NormalizeRelativePath(root, directory),
                    Array.Empty<string>(),
                    "Review directory permissions if the skipped files are part of the intended solution."));
                continue;
            }

            foreach (var file in files)
            {
                visited++;
                if (visited > options.MaximumVisitedEntries)
                {
                    reachedEntryLimit = true;
                    break;
                }

                if (!Path.GetExtension(file).Equals(".csproj", StringComparison.OrdinalIgnoreCase))
                    continue;

                try
                {
                    if ((File.GetAttributes(file) & FileAttributes.ReparsePoint) != 0)
                        continue;
                }
                catch (Exception error) when (error is IOException or UnauthorizedAccessException)
                {
                    findings.Add(new SpitCompassFinding(
                        "SPIT-W2002",
                        SpitCompassSeverity.Warning,
                        "Project file metadata could not be read",
                        error.Message,
                        NormalizeRelativePath(root, file),
                        Array.Empty<string>(),
                        "Review filesystem permissions before including this project."));
                    continue;
                }

                projects.Add(file);
                if (projects.Count >= options.MaximumProjects)
                {
                    reachedEntryLimit = true;
                    break;
                }
            }

            if (reachedEntryLimit)
                break;

            foreach (var child in directories)
            {
                visited++;
                if (visited > options.MaximumVisitedEntries)
                {
                    reachedEntryLimit = true;
                    break;
                }

                var name = Path.GetFileName(child);
                if (SkippedDirectories.Contains(name))
                    continue;

                try
                {
                    var attributes = File.GetAttributes(child);
                    if ((attributes & FileAttributes.ReparsePoint) != 0)
                        continue;

                    if (!options.IncludeHiddenDirectories &&
                        (attributes & FileAttributes.Hidden) != 0)
                    {
                        continue;
                    }
                }
                catch (Exception error) when (error is IOException or UnauthorizedAccessException)
                {
                    findings.Add(new SpitCompassFinding(
                        "SPIT-W2002",
                        SpitCompassSeverity.Warning,
                        "Workspace directory metadata could not be read",
                        error.Message,
                        NormalizeRelativePath(root, child),
                        Array.Empty<string>(),
                        "Review filesystem permissions if this directory should be part of the workspace."));
                    continue;
                }

                pending.Push(child);
            }
        }

        if (reachedEntryLimit)
        {
            findings.Add(new SpitCompassFinding(
                "SPIT-W2006",
                SpitCompassSeverity.Warning,
                "Workspace scan limit reached",
                $"The scan stopped after reaching the configured limit of {options.MaximumProjects} projects or {options.MaximumVisitedEntries} filesystem entries.",
                string.Empty,
                Array.Empty<string>(),
                "Narrow the workspace root or explicitly increase the bounded scan options."));
        }

        return projects
            .Distinct(SpitCompassReport.PathComparer)
            .OrderBy(path => path, StringComparer.Ordinal)
            .ToList();
    }

    private static IReadOnlyList<SpitPackageUse> BuildPackageUses(
        SpitProjectDescriptor descriptor,
        IReadOnlyDictionary<string, string> centralVersions)
    {
        var detailed = descriptor.DetailedPackageReferences.Count > 0
            ? descriptor.DetailedPackageReferences
            : descriptor.PackageReferences
                .Select(id => new SpitPackageReference(id, null, null, null))
                .ToArray();

        var uses = new List<SpitPackageUse>(detailed.Count);

        foreach (var package in detailed)
        {
            centralVersions.TryGetValue(package.Id, out var centralVersion);

            var overrideVersion = NormalizeVersion(package.VersionOverride);
            var projectVersion = NormalizeVersion(package.Version);
            var managedVersion = NormalizeVersion(centralVersion);

            var (version, source) = overrideVersion is not null
                ? (overrideVersion, "override")
                : projectVersion is not null
                    ? (projectVersion, "project")
                    : managedVersion is not null
                        ? (managedVersion, "central")
                        : (null, "unresolved");

            uses.Add(new SpitPackageUse(
                package.Id,
                version,
                source,
                package.Condition));
        }

        return uses
            .OrderBy(item => item.Id, StringComparer.OrdinalIgnoreCase)
            .ThenBy(item => item.Version, StringComparer.Ordinal)
            .ToArray();
    }

    private static string? NormalizeVersion(string? version) =>
        string.IsNullOrWhiteSpace(version) ? null : version.Trim();

    private static IReadOnlyDictionary<string, string> ReadNearestCentralVersions(
        string root,
        string projectDirectory,
        Dictionary<string, IReadOnlyDictionary<string, string>> cache,
        List<SpitCompassFinding> findings)
    {
        DirectoryInfo? current = new DirectoryInfo(projectDirectory);

        while (current is not null && SpitCompassReport.IsInsideRoot(root, current.FullName))
        {
            var candidate = Path.Combine(current.FullName, "Directory.Packages.props");
            if (File.Exists(candidate))
            {
                if (cache.TryGetValue(candidate, out var cached))
                    return cached;

                try
                {
                    var versions = ReadCentralVersions(candidate);
                    cache[candidate] = versions;
                    return versions;
                }
                catch (Exception error) when (
                    error is IOException or UnauthorizedAccessException or
                    System.Xml.XmlException or InvalidDataException or InvalidOperationException)
                {
                    findings.Add(new SpitCompassFinding(
                        "SPIT-W2007",
                        SpitCompassSeverity.Warning,
                        "Central package file could not be inspected",
                        error.Message,
                        NormalizeRelativePath(root, candidate),
                        Array.Empty<string>(),
                        "Review Directory.Packages.props. Project Compass does not evaluate imported MSBuild expressions."));
                    cache[candidate] = new ReadOnlyDictionary<string, string>(
                        new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase));
                    return cache[candidate];
                }
            }

            if (string.Equals(current.FullName, root, SpitCompassReport.PathComparer))
                break;

            current = current.Parent;
        }

        return new ReadOnlyDictionary<string, string>(
            new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase));
    }

    private static IReadOnlyDictionary<string, string> ReadCentralVersions(string path)
    {
        var file = new FileInfo(path);
        if (!file.Exists)
            return new ReadOnlyDictionary<string, string>(
                new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase));

        if (file.Length > MaximumCentralPropsBytes)
            throw new InvalidDataException("Directory.Packages.props exceeds the 2 MB inspection limit.");

        if ((file.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new InvalidOperationException("Symbolic-link central package files are not inspected.");

        var settings = new XmlReaderSettings
        {
            DtdProcessing = DtdProcessing.Prohibit,
            XmlResolver = null,
            MaxCharactersInDocument = MaximumCentralPropsBytes,
            IgnoreComments = true
        };

        using var stream = file.OpenRead();
        using var reader = XmlReader.Create(stream, settings);
        var document = XDocument.Load(reader);
        var versions = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);

        foreach (var element in document.Descendants().Where(item =>
                     item.Name.LocalName == "PackageVersion"))
        {
            var id = (string?)element.Attribute("Include") ??
                     (string?)element.Attribute("Update");
            var version = (string?)element.Attribute("Version") ??
                          element.Elements().FirstOrDefault(child =>
                              child.Name.LocalName == "Version")?.Value;

            if (!string.IsNullOrWhiteSpace(id) && !string.IsNullOrWhiteSpace(version))
                versions[id.Trim()] = version.Trim();
        }

        return new ReadOnlyDictionary<string, string>(versions);
    }

    private static List<string> ResolveProjectDependencies(
        string root,
        ProjectDraft draft,
        HashSet<string> knownProjects,
        List<SpitCompassFinding> findings)
    {
        var dependencies = new HashSet<string>(SpitCompassReport.PathComparer);
        var references = draft.Descriptor.ProjectReferences;

        foreach (var reference in references)
        {
            if (reference.Include.Contains("$(", StringComparison.Ordinal) ||
                reference.Include.Contains('*') ||
                reference.Include.Contains(';'))
            {
                findings.Add(new SpitCompassFinding(
                    "SPIT-I2008",
                    SpitCompassSeverity.Info,
                    "Dynamic project reference was not resolved",
                    $"The reference '{reference.Include}' contains MSBuild syntax or a wildcard and was not evaluated.",
                    draft.RelativePath,
                    Array.Empty<string>(),
                    "Review the evaluated MSBuild project graph with the official dotnet tooling when exact configuration-specific dependencies are required."));
                continue;
            }

            try
            {
                var include = reference.Include.Replace('\\', Path.DirectorySeparatorChar);
                var target = Path.GetFullPath(Path.Combine(
                    Path.GetDirectoryName(draft.Descriptor.ProjectPath)!,
                    include));

                if (!SpitCompassReport.IsInsideRoot(root, target))
                {
                    findings.Add(new SpitCompassFinding(
                        "SPIT-I2009",
                        SpitCompassSeverity.Info,
                        "External project reference",
                        $"The reference '{reference.Include}' resolves outside the inspected workspace and was not followed.",
                        draft.RelativePath,
                        Array.Empty<string>(),
                        "Inspect the external project as its own workspace or move it behind a versioned package boundary."));
                    continue;
                }

                var relativeTarget = NormalizeRelativePath(root, target);
                if (knownProjects.Contains(relativeTarget))
                {
                    dependencies.Add(relativeTarget);
                    continue;
                }

                findings.Add(new SpitCompassFinding(
                    "SPIT-W2003",
                    SpitCompassSeverity.Warning,
                    "Project reference was not found in the workspace",
                    $"The reference '{reference.Include}' does not resolve to an inspected .csproj file.",
                    draft.RelativePath,
                    [relativeTarget],
                    "Correct the relative path, include the project in this workspace, or make the conditional reference explicit."));
            }
            catch (Exception error) when (error is ArgumentException or IOException or NotSupportedException)
            {
                findings.Add(new SpitCompassFinding(
                    "SPIT-W2003",
                    SpitCompassSeverity.Warning,
                    "Project reference path is invalid",
                    $"The reference '{reference.Include}' could not be normalized: {error.Message}",
                    draft.RelativePath,
                    Array.Empty<string>(),
                    "Correct the ProjectReference Include path."));
            }
        }

        return dependencies.OrderBy(path => path, StringComparer.Ordinal).ToList();
    }

    private static void AddPackageFindings(
        IReadOnlyList<SpitWorkspaceProject> projects,
        List<SpitCompassFinding> findings)
    {
        var allPackages = projects
            .SelectMany(project => project.Packages.Select(package =>
                (Project: project.RelativePath, Package: package)))
            .ToArray();

        foreach (var group in allPackages.GroupBy(
                     item => item.Package.Id,
                     StringComparer.OrdinalIgnoreCase)
                 .OrderBy(group => group.Key, StringComparer.OrdinalIgnoreCase))
        {
            var uses = group.ToArray();
            var versions = uses
                .Where(item => IsLiteralVersion(item.Package.Version))
                .Select(item => item.Package.Version!)
                .Distinct(StringComparer.OrdinalIgnoreCase)
                .OrderBy(value => value, StringComparer.OrdinalIgnoreCase)
                .ToArray();

            if (versions.Length > 1)
            {
                findings.Add(new SpitCompassFinding(
                    "SPIT-W2010",
                    SpitCompassSeverity.Warning,
                    "Package version drift",
                    $"Package '{group.Key}' has multiple statically visible versions: {string.Join(", ", versions)}. Conditioned references are included together; mutually exclusive MSBuild conditions may make this intentional.",
                    string.Empty,
                    uses.Select(item => item.Project).Distinct(StringComparer.Ordinal).ToArray(),
                    "Choose a version compatible with every affected target, then align project references or the central PackageVersion entry. Project Compass does not guess which version is safe."));
            }

            foreach (var unresolved in uses.Where(item =>
                         item.Package.Version is null ||
                         ContainsMsBuildExpression(item.Package.Version)))
            {
                findings.Add(new SpitCompassFinding(
                    "SPIT-I2012",
                    SpitCompassSeverity.Info,
                    "Package version is not statically resolved",
                    $"Package '{group.Key}' in '{unresolved.Project}' has no literal version in the project or nearest Directory.Packages.props.",
                    unresolved.Project,
                    Array.Empty<string>(),
                    "Check imported Directory.Build.props/targets and MSBuild properties. This static report does not evaluate MSBuild."));
            }

            foreach (var floating in uses.Where(item => IsFloatingVersion(item.Package.Version)))
            {
                findings.Add(new SpitCompassFinding(
                    "SPIT-W2011",
                    SpitCompassSeverity.Warning,
                    "Floating package version",
                    $"Package '{group.Key}' in '{floating.Project}' uses a floating or version-range expression: '{floating.Package.Version}'.",
                    floating.Project,
                    Array.Empty<string>(),
                    "Choose and pin a tested version if repeatable dependency resolution is required."));
            }
        }
    }

    private static void AddPackageLockFindings(
        string root,
        IReadOnlyList<SpitWorkspaceProject> projects,
        List<SpitCompassFinding> findings)
    {
        foreach (var project in projects)
        {
            if (project.Packages.Count == 0)
                continue;

            var projectDirectory = Path.GetDirectoryName(Path.Combine(
                root,
                project.RelativePath.Replace('/', Path.DirectorySeparatorChar)))!;

            var lockFile = Path.Combine(projectDirectory, "packages.lock.json");
            if (File.Exists(lockFile))
                continue;

            findings.Add(new SpitCompassFinding(
                "SPIT-I2010",
                SpitCompassSeverity.Info,
                "Package lock file is absent",
                "No packages.lock.json was found beside this project. Repeatable restore may still be achieved by other repository policy.",
                project.RelativePath,
                Array.Empty<string>(),
                "Consider enabling NuGet package lock files and locked-mode restore for applications that require reproducible dependency resolution."));
        }
    }

    private static SpitGraph BuildGraph(IReadOnlyList<SpitWorkspaceProject> projects)
    {
        var nodes = new List<SpitNode>();
        var edges = new List<SpitEdge>();
        var projectNodeIds = new Dictionary<string, string>(SpitCompassReport.PathComparer);
        var packageNodeIds = new HashSet<string>(StringComparer.Ordinal);
        var uniqueEdges = new HashSet<SpitEdge>();

        foreach (var project in projects)
        {
            var nodeId = "project:" + Hash(project.RelativePath)[..24];
            projectNodeIds[project.RelativePath] = nodeId;

            nodes.Add(SpitNode.Create(
                nodeId,
                SpitNodeKind.Project,
                "dotnet.project/v1",
                new Dictionary<string, string>
                {
                    ["path"] = project.RelativePath,
                    ["sdk"] = project.Sdk,
                    ["target_frameworks"] = string.Join(";", project.TargetFrameworks)
                }));
        }

        foreach (var project in projects)
        {
            var consumerId = projectNodeIds[project.RelativePath];

            foreach (var dependency in project.ProjectDependencies)
            {
                if (!projectNodeIds.TryGetValue(dependency, out var dependencyId))
                    continue;

                var edge = new SpitEdge(dependencyId, consumerId, "project-reference");
                if (uniqueEdges.Add(edge))
                    edges.Add(edge);
            }

            foreach (var package in project.Packages)
            {
                var identity = package.Id.ToUpperInvariant() + "\n" +
                               (package.Version ?? "unresolved");
                var packageNodeId = "package:" + Hash(identity)[..24];

                if (packageNodeIds.Add(packageNodeId))
                {
                    nodes.Add(SpitNode.Create(
                        packageNodeId,
                        SpitNodeKind.Package,
                        "nuget.package/v1",
                        new Dictionary<string, string>
                        {
                            ["id"] = package.Id,
                            ["version"] = package.Version ?? string.Empty,
                            ["version_state"] = package.Version is null ? "unresolved" : "resolved"
                        }));
                }

                var edge = new SpitEdge(packageNodeId, consumerId, "nuget");
                if (uniqueEdges.Add(edge))
                    edges.Add(edge);
            }
        }

        return SpitGraph.Create(nodes, edges);
    }

    private static string NormalizeRelativePath(string root, string path) =>
        Path.GetRelativePath(root, Path.GetFullPath(path)).Replace('\\', '/');

    private static bool IsLiteralVersion(string? version) =>
        !string.IsNullOrWhiteSpace(version) &&
        !ContainsMsBuildExpression(version) &&
        !IsFloatingVersion(version);

    private static bool IsFloatingVersion(string? version) =>
        !string.IsNullOrWhiteSpace(version) &&
        !ContainsMsBuildExpression(version) &&
        (version.Contains('*') ||
         version.Contains('[') ||
         version.Contains(']') ||
         version.Contains('(') ||
         version.Contains(')'));

    private static bool ContainsMsBuildExpression(string? value) =>
        value is not null && value.Contains("$(", StringComparison.Ordinal);

    private static int CompareFindings(SpitCompassFinding left, SpitCompassFinding right)
    {
        var severity = right.Severity.CompareTo(left.Severity);
        if (severity != 0)
            return severity;

        var code = StringComparer.Ordinal.Compare(left.Code, right.Code);
        if (code != 0)
            return code;

        return StringComparer.Ordinal.Compare(left.ProjectPath, right.ProjectPath);
    }

    private static string Hash(string value) =>
        Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(value)))
            .ToLowerInvariant();

    private sealed record ProjectDraft(
        SpitProjectDescriptor Descriptor,
        string RelativePath,
        IReadOnlyList<SpitPackageUse> Packages);
}
