using System.Collections.ObjectModel;
using System.Xml;
using System.Xml.Linq;

namespace Reaper.SPIT;

public sealed record SpitPackageReference(
    string Id,
    string? Version,
    string? VersionOverride,
    string? Condition);

public sealed record SpitProjectReference(
    string Include,
    string? Condition);

public sealed record SpitFrameworkDescriptor(
    string Id,
    string DisplayName,
    string Category,
    string IntegrationMode);

public sealed record SpitProjectDescriptor(
    string ProjectPath,
    string Sdk,
    IReadOnlyDictionary<string, string> Properties,
    IReadOnlyCollection<string> PackageReferences,
    IReadOnlyList<string> TargetFrameworks)
{
    public IReadOnlyList<SpitPackageReference> DetailedPackageReferences { get; init; } =
        Array.Empty<SpitPackageReference>();

    public IReadOnlyList<SpitProjectReference> ProjectReferences { get; init; } =
        Array.Empty<SpitProjectReference>();
}

/// <summary>
/// The catalog identifies framework usage. It does not claim to implement those frameworks.
/// </summary>
public sealed class SpitFrameworkCatalog
{
    private readonly ReadOnlyCollection<SpitFrameworkDescriptor> _items;
    private readonly Dictionary<string, SpitFrameworkDescriptor> _byId;

    public SpitFrameworkCatalog(IEnumerable<SpitFrameworkDescriptor> descriptors)
    {
        ArgumentNullException.ThrowIfNull(descriptors);

        var items = descriptors
            .OrderBy(item => item.Id, StringComparer.Ordinal)
            .ToArray();

        if (items.Any(item => string.IsNullOrWhiteSpace(item.Id) ||
                              string.IsNullOrWhiteSpace(item.DisplayName)))
        {
            throw new ArgumentException("Framework descriptors require an ID and display name.", nameof(descriptors));
        }

        _byId = new Dictionary<string, SpitFrameworkDescriptor>(StringComparer.Ordinal);

        foreach (var item in items)
        {
            if (!_byId.TryAdd(item.Id, item))
                throw new ArgumentException($"Duplicate framework ID: {item.Id}", nameof(descriptors));
        }

        _items = Array.AsReadOnly(items);
    }

    public IReadOnlyList<SpitFrameworkDescriptor> Items => _items;

    public SpitFrameworkDescriptor? Find(string id) =>
        _byId.GetValueOrDefault(id);

    public IReadOnlyList<SpitFrameworkDescriptor> Detect(SpitProjectDescriptor project)
    {
        ArgumentNullException.ThrowIfNull(project);

        var detected = new List<SpitFrameworkDescriptor>();

        foreach (var framework in _items)
        {
            if (Matches(framework.Id, project))
                detected.Add(framework);
        }

        return detected.AsReadOnly();
    }

    public static SpitFrameworkCatalog CreateDefault() =>
        new([
            new("aspnet-core", "ASP.NET Core", "Web and API", "external-toolchain"),
            new("blazor", "Blazor", "Web UI", "external-toolchain"),
            new("wpf", "Windows Presentation Foundation", "Windows desktop", "external-toolchain"),
            new("windows-forms", "Windows Forms", "Windows desktop", "external-toolchain"),
            new("winui-3", "WinUI 3", "Windows desktop", "external-toolchain"),
            new("dotnet-maui", ".NET MAUI", "Cross-platform UI", "external-toolchain"),
            new("avalonia", "Avalonia UI", "Cross-platform desktop", "external-toolchain"),
            new("uno-platform", "Uno Platform", "Cross-platform UI", "external-toolchain"),
            new("entity-framework-core", "Entity Framework Core", "Data access", "external-toolchain"),
            new("microsoft-orleans", "Microsoft Orleans", "Distributed systems", "external-toolchain")
        ]);

    private static bool Matches(string id, SpitProjectDescriptor project)
    {
        var sdk = project.Sdk;
        var packages = project.PackageReferences;

        bool HasPackage(Func<string, bool> predicate) =>
            packages.Any(package => predicate(package));

        bool PropertyIsTrue(string name) =>
            project.Properties.TryGetValue(name, out var value) &&
            bool.TryParse(value, out var enabled) &&
            enabled;

        return id switch
        {
            "aspnet-core" =>
                sdk.Split(';', StringSplitOptions.TrimEntries)
                    .Any(value => value.Contains("Microsoft.NET.Sdk.Web", StringComparison.OrdinalIgnoreCase)),

            "blazor" =>
                sdk.Contains("BlazorWebAssembly", StringComparison.OrdinalIgnoreCase) ||
                HasPackage(package => package.StartsWith(
                    "Microsoft.AspNetCore.Components", StringComparison.OrdinalIgnoreCase)),

            "wpf" => PropertyIsTrue("UseWPF"),

            "windows-forms" => PropertyIsTrue("UseWindowsForms"),

            "winui-3" =>
                HasPackage(package =>
                    package.Equals("Microsoft.WindowsAppSDK", StringComparison.OrdinalIgnoreCase) ||
                    package.Equals("Microsoft.WinUI", StringComparison.OrdinalIgnoreCase)),

            "dotnet-maui" =>
                PropertyIsTrue("UseMaui") ||
                HasPackage(package => package.StartsWith("Microsoft.Maui", StringComparison.OrdinalIgnoreCase)),

            "avalonia" =>
                HasPackage(package => package.StartsWith("Avalonia", StringComparison.OrdinalIgnoreCase)),

            "uno-platform" =>
                HasPackage(package =>
                    package.StartsWith("Uno.", StringComparison.OrdinalIgnoreCase) ||
                    package.StartsWith("Uno.WinUI", StringComparison.OrdinalIgnoreCase)),

            "entity-framework-core" =>
                HasPackage(package =>
                    package.Equals("Microsoft.EntityFrameworkCore", StringComparison.OrdinalIgnoreCase) ||
                    package.StartsWith("Microsoft.EntityFrameworkCore.", StringComparison.OrdinalIgnoreCase)),

            "microsoft-orleans" =>
                HasPackage(package =>
                    package.StartsWith("Microsoft.Orleans.", StringComparison.OrdinalIgnoreCase) ||
                    package.StartsWith("Orleans.", StringComparison.OrdinalIgnoreCase)),

            _ => false
        };
    }
}

public static class SpitProjectInspector
{
    private const long MaximumProjectBytes = 2_000_000;

    public static SpitProjectDescriptor Inspect(string projectPath)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(projectPath);

        var fullPath = Path.GetFullPath(projectPath);

        if (!string.Equals(Path.GetExtension(fullPath), ".csproj", StringComparison.OrdinalIgnoreCase))
            throw new ArgumentException("Only C# project files (.csproj) are supported.", nameof(projectPath));

        var file = new FileInfo(fullPath);
        if (!file.Exists)
            throw new FileNotFoundException("C# project file was not found.", fullPath);

        if (file.Length > MaximumProjectBytes)
            throw new InvalidDataException("C# project file exceeds the 2 MB inspection limit.");

        if ((file.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new InvalidOperationException("Symbolic-link project files are not inspected.");

        var settings = new XmlReaderSettings
        {
            DtdProcessing = DtdProcessing.Prohibit,
            XmlResolver = null,
            MaxCharactersInDocument = MaximumProjectBytes,
            IgnoreComments = true
        };

        using var stream = file.OpenRead();
        using var reader = XmlReader.Create(stream, settings);
        var document = XDocument.Load(reader);
        var root = document.Root ?? throw new InvalidDataException("C# project has no root element.");

        var sdk = (string?)root.Attribute("Sdk") ?? string.Empty;
        var properties = new SortedDictionary<string, string>(StringComparer.OrdinalIgnoreCase);

        foreach (var group in root.Elements().Where(element =>
                     element.Name.LocalName == "PropertyGroup"))
        {
            foreach (var property in group.Elements())
                properties[property.Name.LocalName] = property.Value.Trim();
        }

        static string? ReadElementValue(XElement element, string name)
        {
            var child = element.Elements().FirstOrDefault(
                candidate => candidate.Name.LocalName == name);

            return child?.Value.Trim();
        }

        var detailedPackages = root
            .Descendants()
            .Where(element => element.Name.LocalName == "PackageReference")
            .Select(element =>
            {
                var id = (string?)element.Attribute("Include") ??
                         (string?)element.Attribute("Update");

                if (string.IsNullOrWhiteSpace(id))
                    return null;

                return new SpitPackageReference(
                    id.Trim(),
                    (string?)element.Attribute("Version") ?? ReadElementValue(element, "Version"),
                    (string?)element.Attribute("VersionOverride") ?? ReadElementValue(element, "VersionOverride"),
                    (string?)element.Attribute("Condition") ??
                    (string?)element.Parent?.Attribute("Condition"));
            })
            .Where(item => item is not null)
            .Select(item => item!)
            .OrderBy(item => item.Id, StringComparer.OrdinalIgnoreCase)
            .ThenBy(item => item.Version, StringComparer.Ordinal)
            .ToArray();

        var packageReferences = detailedPackages
            .Select(item => item.Id)
            .Distinct(StringComparer.OrdinalIgnoreCase)
            .OrderBy(value => value, StringComparer.OrdinalIgnoreCase)
            .ToArray();

        var projectReferences = root
            .Descendants()
            .Where(element => element.Name.LocalName == "ProjectReference")
            .Select(element =>
            {
                var include = (string?)element.Attribute("Include");
                return string.IsNullOrWhiteSpace(include)
                    ? null
                    : new SpitProjectReference(
                        include.Trim(),
                        (string?)element.Attribute("Condition") ??
                    (string?)element.Parent?.Attribute("Condition"));
            })
            .Where(item => item is not null)
            .Select(item => item!)
            .OrderBy(item => item.Include, StringComparer.OrdinalIgnoreCase)
            .ToArray();

        var targetFrameworks = new List<string>();

        if (properties.TryGetValue("TargetFramework", out var targetFramework) &&
            !string.IsNullOrWhiteSpace(targetFramework))
        {
            targetFrameworks.Add(targetFramework);
        }

        if (properties.TryGetValue("TargetFrameworks", out var targetFrameworksValue))
        {
            targetFrameworks.AddRange(
                targetFrameworksValue.Split(
                    ';',
                    StringSplitOptions.TrimEntries | StringSplitOptions.RemoveEmptyEntries));
        }

        return new SpitProjectDescriptor(
            fullPath,
            sdk,
            new ReadOnlyDictionary<string, string>(properties),
            Array.AsReadOnly(packageReferences),
            targetFrameworks.Distinct(StringComparer.Ordinal).ToArray())
        {
            DetailedPackageReferences = Array.AsReadOnly(detailedPackages),
            ProjectReferences = Array.AsReadOnly(projectReferences)
        };
    }
}
