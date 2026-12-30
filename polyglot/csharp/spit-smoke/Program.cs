using Reaper.SPIT;

internal static class Program
{
    public static async Task<int> Main()
    {
        try
        {
            VerifyDeterministicGraphIdentity();
            VerifyAtomicTransactionsAndRollback();
            VerifyFrameworkDiscovery();
            VerifySensitiveDataRedaction();
            VerifyNativeUiTreeValidation();
            await VerifyServiceLifecycleAsync();
            await VerifySdkDiscoveryAsync();
            await VerifyDotnetExecutionPolicyAsync();

            Console.WriteLine(".SPIT Atomic State Weave smoke checks passed.");
            return 0;
        }
        catch (Exception error)
        {
            Console.Error.WriteLine(error);
            return 1;
        }
    }

    private static void VerifyDeterministicGraphIdentity()
    {
        var first = SpitGraph.Empty
            .AddNode(Node("state", "state/v1"))
            .AddNode(Node("service", "service/v1"))
            .Connect("state", "service", "input");

        var second = SpitGraph.Empty
            .AddNode(Node("service", "service/v1"))
            .AddNode(Node("state", "state/v1"))
            .Connect("state", "service", "input");

        Require(first.Digest == second.Digest,
            "Graph digest must not depend on insertion order.");
        Require(first.Validate().IsValid,
            "A valid acyclic graph must pass validation.");
    }

    private static void VerifyAtomicTransactionsAndRollback()
    {
        var store = new SpitGraphStore();
        using var initial = store.BeginTransaction();

        var initialResult = initial
            .Add(Node("project", "project/v1"))
            .Commit();

        Require(initialResult.Status == SpitCommitStatus.Committed,
            "The initial graph transaction must commit.");

        var before = initialResult.Snapshot
            ?? throw new InvalidOperationException("Committed snapshot is missing.");

        using var first = store.BeginTransaction();
        using var stale = store.BeginTransaction();

        var firstResult = first
            .Add(Node("service", "service/v1"))
            .Connect("project", "service")
            .Commit();

        Require(firstResult.Status == SpitCommitStatus.Committed,
            "The first concurrent transaction must commit.");

        var conflict = stale
            .Add(Node("ui", "ui/v1"))
            .Commit();

        Require(conflict.Status == SpitCommitStatus.Conflict,
            "A stale transaction must fail with a generation conflict.");

        var after = firstResult.Snapshot
            ?? throw new InvalidOperationException("Committed snapshot is missing.");

        var diff = SpitSnapshotDiff.Compare(before, after);

        Require(diff.Added.SequenceEqual(new[] { "service" }, StringComparer.Ordinal),
            "Snapshot diff must report the new service node.");
        Require(diff.AddedEdges.SequenceEqual([new SpitEdge("project", "service")]),
            "Snapshot diff must report added dependency edges.");

        var restore = store.Restore(before, store.Current.Generation);

        Require(restore.Status == SpitCommitStatus.Committed,
            "A verified snapshot must be restorable.");
        Require(store.Current.Graph.Digest == before.Digest,
            "Snapshot restoration must return the store to the earlier graph.");

        var cycleStore = new SpitGraphStore();
        using var cycle = cycleStore.BeginTransaction();

        var invalid = cycle
            .Add(Node("left", "node/v1"))
            .Add(Node("right", "node/v1"))
            .Connect("left", "right")
            .Connect("right", "left")
            .Commit();

        Require(invalid.Status == SpitCommitStatus.InvalidGraph,
            "A cyclic graph must never be committed.");
        Require(cycleStore.Current.Generation == 0,
            "A rejected graph must not change the committed generation.");
    }

    private static void VerifyFrameworkDiscovery()
    {
        var projectPath = CreateTemporaryProject(
            """
            <Project Sdk="Microsoft.NET.Sdk.Web">
              <PropertyGroup>
                <TargetFrameworks>net10.0;net10.0-windows</TargetFrameworks>
                <UseWPF>true</UseWPF>
                <UseWindowsForms>true</UseWindowsForms>
                <UseMaui>true</UseMaui>
              </PropertyGroup>
              <ItemGroup>
                <PackageReference Include="Microsoft.AspNetCore.Components.Web" Version="10.0.0" />
                <PackageReference Include="Microsoft.WindowsAppSDK" Version="1.7.0" />
                <PackageReference Include="Avalonia" Version="11.0.0" />
                <PackageReference Include="Uno.WinUI" Version="5.0.0" />
                <PackageReference Include="Microsoft.EntityFrameworkCore.Sqlite" Version="10.0.0" />
                <PackageReference Include="Microsoft.Orleans.Server" Version="9.0.0" />
              </ItemGroup>
            </Project>
            """);

        try
        {
            var project = SpitProjectInspector.Inspect(projectPath);
            var detected = SpitFrameworkCatalog.CreateDefault()
                .Detect(project)
                .Select(item => item.Id)
                .ToHashSet(StringComparer.Ordinal);

            var expected = new[]
            {
                "aspnet-core", "blazor", "wpf", "windows-forms", "winui-3",
                "dotnet-maui", "avalonia", "uno-platform",
                "entity-framework-core", "microsoft-orleans"
            };

            foreach (var frameworkId in expected)
            {
                Require(detected.Contains(frameworkId),
                    $"Framework discovery did not detect {frameworkId}.");
            }
        }
        finally
        {
            DeleteTemporaryProject(projectPath);
        }

        var maliciousProject = CreateTemporaryProject(
            """<!DOCTYPE Project [<!ENTITY xxe SYSTEM "file:///etc/passwd">]><Project>&xxe;</Project>""");

        try
        {
            var rejected = false;

            try
            {
                _ = SpitProjectInspector.Inspect(maliciousProject);
            }
            catch (System.Xml.XmlException)
            {
                rejected = true;
            }

            Require(rejected, "Project inspection must reject DTD/entity input.");
        }
        finally
        {
            DeleteTemporaryProject(maliciousProject);
        }
    }

    private static void VerifySensitiveDataRedaction()
    {
        var policy = SpitProtectionPolicy.Default;

        Require(policy.Redact("password", "do-not-print") == "[REDACTED]",
            "Secret values must be redacted.");
        Require(policy.Redact("email", "person@example.invalid") == "[REDACTED]",
            "Confidential values must be redacted.");
        Require(policy.Redact("projectName", "VHS Studio") == "VHS Studio",
            "Internal display values must remain readable.");
    }

    private static void VerifyNativeUiTreeValidation()
    {
        var validTree = SpitUiTree.Create(
            SpitUiNode.Create(
                "main",
                SpitUiRole.Window,
                "Reaper SPIT",
                children:
                [
                    SpitUiNode.Create("build", SpitUiRole.Button, "Build"),
                    SpitUiNode.Create("output", SpitUiRole.Panel)
                ]));

        Require(validTree.Validate().IsValid,
            "A well-formed native UI tree must validate.");

        var invalidTree = SpitUiTree.Create(
            SpitUiNode.Create(
                "main",
                SpitUiRole.Window,
                children:
                [
                    SpitUiNode.Create("duplicate", SpitUiRole.Button),
                    SpitUiNode.Create("duplicate", SpitUiRole.Panel)
                ]));

        Require(!invalidTree.Validate().IsValid,
            "Duplicate UI identifiers must be rejected.");
    }

    private static async Task VerifyServiceLifecycleAsync()
    {
        var probe = new ProbeService();
        await using var app = SPIT.CreateBuilder()
            .AddService(() => probe)
            .Build();

        await app.StartAsync();
        Require(probe.StartCount == 1,
            "Registered services must start exactly once.");

        Require(ReferenceEquals(app.Services.Resolve<ProbeService>(), probe),
            "The service registry must return the registered instance.");

        await app.StopAsync();
        Require(probe.StopCount == 1,
            "Started services must stop exactly once.");
    }

    private static async Task VerifySdkDiscoveryAsync()
    {
        await using var app = SPIT.CreateBuilder().Build();
        var inventory = await app.Sdk.DiscoverAsync();

        Require(inventory.Available,
            $"The configured .NET SDK must be discoverable. {inventory.StandardError}");

        Require(inventory.InstalledSdks.Any(sdk =>
                sdk.StartsWith("10.", StringComparison.Ordinal)),
            "The .NET 10 SDK must be present in the CI toolchain.");
    }

    private static async Task VerifyDotnetExecutionPolicyAsync()
    {
        var projectPath = CreateTemporaryProject(
            """
            <Project Sdk="Microsoft.NET.Sdk">
              <PropertyGroup>
                <TargetFramework>net10.0</TargetFramework>
              </PropertyGroup>
            </Project>
            """);

        try
        {
            await using var defaultApp = SPIT.CreateBuilder().Build();
            var denied = await defaultApp.Toolchain.ExecuteAsync(
                projectPath,
                SpitDotnetOperation.Build);

            Require(denied.Status == SpitCommandStatus.Denied,
                "The default toolchain policy must deny project execution.");

            await using var allowedApp = SPIT.CreateBuilder()
                .WithExecutionAuthorizer(new AllowBuildAuthorizer())
                .WithToolchainTimeout(TimeSpan.FromMinutes(2))
                .Build();

            var allowed = await allowedApp.Toolchain.ExecuteAsync(
                projectPath,
                SpitDotnetOperation.Build);

            Require(allowed.Status == SpitCommandStatus.Completed && allowed.ExitCode == 0,
                $"An explicitly authorized minimal project must build. stderr: {allowed.StandardError}");
        }
        finally
        {
            DeleteTemporaryProject(projectPath);
        }
    }

    private static SpitNode Node(
        string id,
        string contract,
        IReadOnlyDictionary<string, string>? metadata = null) =>
        SpitNode.Create(id, SpitNodeKind.Operation, contract, metadata);

    private static string CreateTemporaryProject(string content)
    {
        var directory = Path.Combine(
            Path.GetTempPath(),
            $"reaper-spit-{Guid.NewGuid():N}");

        Directory.CreateDirectory(directory);

        var projectPath = Path.Combine(directory, "Smoke.csproj");
        File.WriteAllText(projectPath, content);
        return projectPath;
    }

    private static void DeleteTemporaryProject(string projectPath)
    {
        var directory = Path.GetDirectoryName(projectPath);
        File.Delete(projectPath);

        if (directory is not null && Directory.Exists(directory))
            Directory.Delete(directory, recursive: true);
    }

    private static void Require(bool condition, string message)
    {
        if (!condition)
            throw new InvalidOperationException(message);
    }

    private sealed class ProbeService : ISpitService
    {
        public int StartCount { get; private set; }
        public int StopCount { get; private set; }

        public ValueTask StartAsync(CancellationToken cancellationToken)
        {
            cancellationToken.ThrowIfCancellationRequested();
            StartCount++;
            return ValueTask.CompletedTask;
        }

        public ValueTask StopAsync(CancellationToken cancellationToken)
        {
            cancellationToken.ThrowIfCancellationRequested();
            StopCount++;
            return ValueTask.CompletedTask;
        }
    }

    private sealed class AllowBuildAuthorizer : ISpitExecutionAuthorizer
    {
        public ValueTask<bool> AuthorizeAsync(
            string projectPath,
            SpitDotnetOperation operation,
            CancellationToken cancellationToken)
        {
            _ = projectPath;
            cancellationToken.ThrowIfCancellationRequested();
            return ValueTask.FromResult(operation == SpitDotnetOperation.Build);
        }
    }
}
