using System.Security.Cryptography;
using System.Text;
using System.Text.Json;
using Microsoft.CodeAnalysis;
using Microsoft.CodeAnalysis.CSharp;
using Microsoft.CodeAnalysis.CSharp.Syntax;

namespace Reaper.SPIT.Roslyn;

public sealed record SpitApiMember(
    string Id, string Kind, string Signature, string SourcePath, int Line, bool IsAbstractContract);

public sealed record SpitApiDiagnostic(string Code, string Message, string SourcePath, int Line);

public sealed record SpitApiSnapshot(
    int FormatVersion,
    string ProjectFile,
    IReadOnlyList<string> TargetFrameworks,
    string SourceDigest,
    IReadOnlyList<SpitApiMember> Members,
    IReadOnlyList<SpitApiDiagnostic> Diagnostics,
    bool IsComplete,
    string Digest)
{
    public const int CurrentFormatVersion = 1;

    private static readonly JsonSerializerOptions JsonOptions = new()
    {
        PropertyNamingPolicy = JsonNamingPolicy.CamelCase,
        WriteIndented = true,
        MaxDepth = 32
    };

    public string ToJson() => JsonSerializer.Serialize(this, JsonOptions);

    public static SpitApiSnapshot Read(string path)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(path);
        var fullPath = Path.GetFullPath(path);
        var file = new FileInfo(fullPath);
        if (!file.Exists) throw new FileNotFoundException("SPIT API baseline was not found.", fullPath);
        if ((file.Attributes & FileAttributes.ReparsePoint) != 0)
            throw new InvalidOperationException("SPIT does not read API baselines through symbolic links.");
        if (file.Length > 32 * 1024 * 1024)
            throw new InvalidDataException("SPIT API baseline exceeds the 32 MB limit.");

        var snapshot = JsonSerializer.Deserialize<SpitApiSnapshot>(File.ReadAllText(fullPath, Encoding.UTF8), JsonOptions)
            ?? throw new InvalidDataException("SPIT API baseline is empty.");
        if (snapshot.FormatVersion != CurrentFormatVersion)
            throw new InvalidDataException("Unsupported SPIT API snapshot format version.");
        if (snapshot.Members is null || snapshot.Diagnostics is null || snapshot.TargetFrameworks is null)
            throw new InvalidDataException("SPIT API baseline is missing required collections.");
        if (string.IsNullOrWhiteSpace(snapshot.ProjectFile) ||
            string.IsNullOrWhiteSpace(snapshot.SourceDigest) ||
            string.IsNullOrWhiteSpace(snapshot.Digest) ||
            snapshot.TargetFrameworks.Any(string.IsNullOrWhiteSpace) ||
            snapshot.Members.Any(member => member is null || string.IsNullOrWhiteSpace(member.Id) ||
                string.IsNullOrWhiteSpace(member.Kind) || member.Signature is null || member.SourcePath is null) ||
            snapshot.Diagnostics.Any(item => item is null || string.IsNullOrWhiteSpace(item.Code) ||
                item.Message is null || item.SourcePath is null))
            throw new InvalidDataException("SPIT API baseline contains missing or invalid fields.");
        if (snapshot.Members.GroupBy(member => member.Id, StringComparer.Ordinal).Any(group => group.Count() > 1))
            throw new InvalidDataException("SPIT API baseline contains duplicate member identities.");
        if (!string.Equals(snapshot.ComputeDigest(), snapshot.Digest, StringComparison.Ordinal))
            throw new InvalidDataException("SPIT API baseline digest is invalid.");
        return snapshot;
    }

    internal static SpitApiSnapshot Create(
        string projectFile, IReadOnlyList<string> frameworks, string sourceDigest,
        IReadOnlyList<SpitApiMember> members, IReadOnlyList<SpitApiDiagnostic> diagnostics, bool complete)
    {
        var result = new SpitApiSnapshot(CurrentFormatVersion, projectFile, frameworks,
            sourceDigest, members, diagnostics, complete, string.Empty);
        return result with { Digest = result.ComputeDigest() };
    }

    private string ComputeDigest()
    {
        var canonical = new StringBuilder();
        Add(canonical, FormatVersion.ToString(System.Globalization.CultureInfo.InvariantCulture));
        Add(canonical, ProjectFile);
        Add(canonical, SourceDigest);
        Add(canonical, IsComplete ? "complete" : "incomplete");
        foreach (var framework in TargetFrameworks.OrderBy(value => value, StringComparer.Ordinal)) Add(canonical, framework);
        foreach (var member in Members.OrderBy(value => value.Id, StringComparer.Ordinal))
        {
            Add(canonical, member.Id);
            Add(canonical, member.Kind);
            Add(canonical, member.Signature);
            Add(canonical, member.SourcePath);
            Add(canonical, member.Line.ToString(System.Globalization.CultureInfo.InvariantCulture));
            Add(canonical, member.IsAbstractContract ? "abstract" : "concrete");
        }
        foreach (var diagnostic in Diagnostics.OrderBy(value => value.SourcePath, StringComparer.Ordinal)
                     .ThenBy(value => value.Line).ThenBy(value => value.Code, StringComparer.Ordinal))
        {
            Add(canonical, diagnostic.Code);
            Add(canonical, diagnostic.Message);
            Add(canonical, diagnostic.SourcePath);
            Add(canonical, diagnostic.Line.ToString(System.Globalization.CultureInfo.InvariantCulture));
        }
        return Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(canonical.ToString()))).ToLowerInvariant();
    }

    private static void Add(StringBuilder builder, string value) =>
        builder.Append(value.Length.ToString(System.Globalization.CultureInfo.InvariantCulture))
            .Append(':').Append(value).Append(';');
}

public sealed record SpitApiChange(
    string Code, string MemberId, string Message, bool IsBreaking,
    SpitApiMember? Before, SpitApiMember? After);

public sealed record SpitApiComparison(
    string BaselineDigest, string CurrentDigest, bool IsComplete, IReadOnlyList<SpitApiChange> Changes)
{
    public int BreakingChangeCount => Changes.Count(change => change.IsBreaking);

    public string ToMarkdown()
    {
        var builder = new StringBuilder();
        builder.AppendLine("# SPIT API compatibility");
        builder.AppendLine();
        builder.AppendLine("- Baseline digest: " + BaselineDigest);
        builder.AppendLine("- Current digest: " + CurrentDigest);
        builder.AppendLine("- Complete analysis: " + (IsComplete ? "yes" : "no"));
        builder.AppendLine("- Breaking changes: " + BreakingChangeCount);
        builder.AppendLine();
        if (!IsComplete)
            builder.AppendLine("> Analysis is incomplete. This result cannot prove compatibility.");
        if (Changes.Count == 0) builder.AppendLine("No public API differences were found.");
        foreach (var change in Changes)
            builder.AppendLine("- " + (change.IsBreaking ? "BREAKING " : "INFO ") +
                change.MemberId + " — " + change.Message);
        return builder.ToString();
    }
}

/// <summary>
/// Builds a bounded, deterministic source-level API snapshot and compares it with a reviewed baseline.
/// It does not evaluate MSBuild, compile the project, execute code or modify the workspace.
/// </summary>
public static class SpitApiRadar
{
    private static readonly HashSet<string> IgnoredDirectories = new(StringComparer.OrdinalIgnoreCase)
    {
        ".git", ".vs", ".idea", "bin", "obj", "node_modules", "packages", "TestResults", "artifacts"
    };

    public static SpitApiSnapshot AnalyzeProject(string projectPath, int maximumFiles = 5_000)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(projectPath);
        if (maximumFiles is < 1 or > 50_000) throw new ArgumentOutOfRangeException(nameof(maximumFiles));

        var descriptor = SpitProjectInspector.Inspect(projectPath);
        var fullPath = Path.GetFullPath(projectPath);
        var root = Path.GetDirectoryName(fullPath) ?? throw new InvalidOperationException("Project has no directory.");
        if ((new DirectoryInfo(root).Attributes & FileAttributes.ReparsePoint) != 0)
            throw new InvalidOperationException("SPIT does not traverse a symbolic-link project directory.");

        var diagnostics = new List<SpitApiDiagnostic>();
        var members = new SortedDictionary<string, SpitApiMember>(StringComparer.Ordinal);
        var sourceHash = new StringBuilder();
        var sourceFiles = FindSourceFiles(root, maximumFiles, diagnostics);
        var complete = diagnostics.Count == 0;
        long totalBytes = 0;

        foreach (var path in sourceFiles)
        {
            var info = new FileInfo(path);
            if ((info.Attributes & FileAttributes.ReparsePoint) != 0) continue;
            if (info.Length > 2 * 1024 * 1024)
            {
                diagnostics.Add(new SpitApiDiagnostic("SPIT-API-E0002", "Source file exceeds the 2 MB limit.", Relative(root, path), 0));
                complete = false;
                continue;
            }
            totalBytes += info.Length;
            if (totalBytes > 64 * 1024 * 1024)
            {
                diagnostics.Add(new SpitApiDiagnostic("SPIT-API-E0003", "Workspace source exceeds the 64 MB limit.", Relative(root, path), 0));
                complete = false;
                break;
            }

            byte[] bytes;
            string source;
            try
            {
                bytes = File.ReadAllBytes(path);
                source = new UTF8Encoding(false, true).GetString(bytes);
            }
            catch (Exception error) when (error is IOException or UnauthorizedAccessException or DecoderFallbackException)
            {
                diagnostics.Add(new SpitApiDiagnostic("SPIT-API-E0004", "Source file could not be read as UTF-8: " + error.Message, Relative(root, path), 0));
                complete = false;
                continue;
            }

            Add(sourceHash, Relative(root, path));
            Add(sourceHash, Convert.ToHexString(SHA256.HashData(bytes)).ToLowerInvariant());

            var tree = CSharpSyntaxTree.ParseText(source,
                new CSharpParseOptions(LanguageVersion.CSharp14, DocumentationMode.Parse, SourceCodeKind.Regular), path);
            var syntaxRoot = tree.GetCompilationUnitRoot();

            if (syntaxRoot.DescendantTrivia(descendIntoTrivia: true).Any(trivia =>
                    trivia.GetStructure() is IfDirectiveTriviaSyntax or ElifDirectiveTriviaSyntax or ElseDirectiveTriviaSyntax or EndIfDirectiveTriviaSyntax))
            {
                diagnostics.Add(new SpitApiDiagnostic("SPIT-API-W0001",
                    "Conditional compilation is present; define symbols and target-specific compilation before treating this snapshot as complete.",
                    Relative(root, path), 0));
                complete = false;
            }

            foreach (var error in tree.GetDiagnostics().Where(item => item.Severity == DiagnosticSeverity.Error))
            {
                diagnostics.Add(new SpitApiDiagnostic("SPIT-API-E1001",
                    error.GetMessage(System.Globalization.CultureInfo.InvariantCulture),
                    Relative(root, path), error.Location.GetLineSpan().StartLinePosition.Line + 1));
                complete = false;
            }

            CollectPublicApi(syntaxRoot, Relative(root, path), members, diagnostics, ref complete);
        }

        var sortedMembers = members.Values.OrderBy(member => member.Id, StringComparer.Ordinal).ToArray();
        var sortedDiagnostics = diagnostics.OrderBy(item => item.SourcePath, StringComparer.Ordinal)
            .ThenBy(item => item.Line).ThenBy(item => item.Code, StringComparer.Ordinal).ToArray();
        var digest = Convert.ToHexString(SHA256.HashData(Encoding.UTF8.GetBytes(sourceHash.ToString()))).ToLowerInvariant();

        return SpitApiSnapshot.Create(Path.GetFileName(fullPath),
            descriptor.TargetFrameworks.OrderBy(value => value, StringComparer.Ordinal).ToArray(),
            digest, sortedMembers, sortedDiagnostics, complete);
    }

    public static SpitApiComparison Compare(SpitApiSnapshot baseline, SpitApiSnapshot current)
    {
        ArgumentNullException.ThrowIfNull(baseline);
        ArgumentNullException.ThrowIfNull(current);
        if (baseline.FormatVersion != current.FormatVersion)
            throw new InvalidOperationException("API snapshot formats are incompatible.");

        var oldMembers = baseline.Members.ToDictionary(member => member.Id, StringComparer.Ordinal);
        var newMembers = current.Members.ToDictionary(member => member.Id, StringComparer.Ordinal);
        var changes = new List<SpitApiChange>();

        foreach (var oldMember in oldMembers.Values.OrderBy(member => member.Id, StringComparer.Ordinal))
        {
            if (!newMembers.TryGetValue(oldMember.Id, out var newMember))
            {
                changes.Add(new SpitApiChange("SPIT-API-B1001", oldMember.Id,
                    "Removed public API member " + oldMember.Id + ".", true, oldMember, null));
            }
            else if (!string.Equals(oldMember.Signature, newMember.Signature, StringComparison.Ordinal))
            {
                changes.Add(new SpitApiChange("SPIT-API-B1002", oldMember.Id,
                    "Changed public API signature for " + oldMember.Id + ".", true, oldMember, newMember));
            }
        }

        foreach (var newMember in newMembers.Values.Where(member => !oldMembers.ContainsKey(member.Id))
                     .OrderBy(member => member.Id, StringComparer.Ordinal))
        {
            var breaking = newMember.IsAbstractContract;
            changes.Add(new SpitApiChange(breaking ? "SPIT-API-B1003" : "SPIT-API-I1003",
                newMember.Id, breaking
                    ? "Added an abstract contract member that may require downstream implementations."
                    : "Added a public API member.", breaking, null, newMember));
        }

        var sameTargets = baseline.TargetFrameworks.SequenceEqual(current.TargetFrameworks, StringComparer.Ordinal);
        return new SpitApiComparison(baseline.Digest, current.Digest,
            baseline.IsComplete && current.IsComplete && sameTargets,
            changes.OrderByDescending(change => change.IsBreaking).ThenBy(change => change.MemberId, StringComparer.Ordinal).ToArray());
    }

    private static List<string> FindSourceFiles(string root, int maximumFiles, List<SpitApiDiagnostic> diagnostics)
    {
        var files = new List<string>();
        var pending = new Stack<string>();
        pending.Push(root);
        var visited = 0;

        while (pending.Count > 0)
        {
            var directory = pending.Pop();
            string[] entries;
            try { entries = Directory.GetFileSystemEntries(directory).OrderBy(Path.GetFileName, StringComparer.Ordinal).ToArray(); }
            catch (Exception error) when (error is IOException or UnauthorizedAccessException)
            {
                diagnostics.Add(new SpitApiDiagnostic("SPIT-API-E0005", "Directory could not be inspected: " + error.Message, Relative(root, directory), 0));
                continue;
            }

            foreach (var entry in entries)
            {
                if (++visited > 20_000)
                {
                    diagnostics.Add(new SpitApiDiagnostic("SPIT-API-E0006", "Workspace traversal exceeds the 20,000 entry limit.", Relative(root, directory), 0));
                    return files;
                }
                FileAttributes attributes;
                try { attributes = File.GetAttributes(entry); }
                catch (Exception error) when (error is IOException or UnauthorizedAccessException)
                {
                    diagnostics.Add(new SpitApiDiagnostic("SPIT-API-E0005", "Entry could not be inspected: " + error.Message, Relative(root, entry), 0));
                    continue;
                }
                if ((attributes & FileAttributes.ReparsePoint) != 0)
                {
                    diagnostics.Add(new SpitApiDiagnostic("SPIT-API-W0002",
                        "Symbolic-link source or directory entry was skipped.", Relative(root, entry), 0));
                    continue;
                }
                if ((attributes & FileAttributes.Directory) != 0)
                {
                    if (!IgnoredDirectories.Contains(Path.GetFileName(entry))) pending.Push(entry);
                }
                else if (Path.GetExtension(entry).Equals(".cs", StringComparison.OrdinalIgnoreCase))
                {
                    files.Add(entry);
                    if (files.Count > maximumFiles)
                    {
                        diagnostics.Add(new SpitApiDiagnostic("SPIT-API-E0007", "Workspace exceeds the source-file limit of " + maximumFiles + ".", Relative(root, directory), 0));
                        return files;
                    }
                }
            }
        }

        files.Sort(StringComparer.Ordinal);
        return files;
    }

    private static void CollectPublicApi(
        CompilationUnitSyntax root, string sourcePath,
        IDictionary<string, SpitApiMember> members, List<SpitApiDiagnostic> diagnostics, ref bool complete)
    {
        foreach (var type in root.DescendantNodes().OfType<BaseTypeDeclarationSyntax>())
        {
            if (!IsVisibleType(type)) continue;
            var qualified = QualifiedType(type);
            var typeSignature = type switch
            {
                TypeDeclarationSyntax declaration => declaration.WithMembers(default)
                    .WithModifiers(SyntaxFactory.TokenList(declaration.Modifiers.Where(token => !token.IsKind(SyntaxKind.PartialKeyword))))
                    .WithoutTrivia().NormalizeWhitespace().ToFullString(),
                EnumDeclarationSyntax enumeration => enumeration.WithMembers(default).WithoutTrivia().NormalizeWhitespace().ToFullString(),
                _ => type.WithoutTrivia().NormalizeWhitespace().ToFullString()
            };
            Add(members, diagnostics, ref complete, MakeMember("T:" + qualified, "type", typeSignature, sourcePath, type.GetLocation(), false));

            if (type is EnumDeclarationSyntax enumType)
            {
                foreach (var enumMember in enumType.Members)
                    Add(members, diagnostics, ref complete, MakeMember(
                        "E:" + qualified + "." + enumMember.Identifier.ValueText, "enum-member",
                        enumMember.WithoutTrivia().NormalizeWhitespace().ToFullString(), sourcePath, enumMember.GetLocation(), false));
                continue;
            }

            if (type is not TypeDeclarationSyntax declarationType) continue;
            var isInterface = type is InterfaceDeclarationSyntax;
            foreach (var member in declarationType.Members)
            {
                switch (member)
                {
                    case MethodDeclarationSyntax method when Visible(method.Modifiers, isInterface):
                    {
                        var parameterTypes = string.Join(",", method.ParameterList.Parameters.Select(ParameterIdentity));
                        var arity = method.TypeParameterList?.Parameters.Count ?? 0;
                        var id = "M:" + qualified + "." + method.Identifier.ValueText + "/" + arity + "(" + parameterTypes + ")";
                        var signature = method.WithBody(null).WithExpressionBody(null)
                            .WithSemicolonToken(SyntaxFactory.Token(SyntaxKind.SemicolonToken))
                            .WithModifiers(SyntaxFactory.TokenList(method.Modifiers.Where(token =>
                                !token.IsKind(SyntaxKind.AsyncKeyword) && !token.IsKind(SyntaxKind.PartialKeyword))))
                            .WithoutTrivia().NormalizeWhitespace().ToFullString();
                        var abstractContract = method.Modifiers.Any(token => token.IsKind(SyntaxKind.AbstractKeyword)) ||
                    isInterface && method.Body is null && method.ExpressionBody is null;
                        Add(members, diagnostics, ref complete, MakeMember(id, "method", signature, sourcePath, method.GetLocation(), abstractContract));
                        break;
                    }
                    case ConstructorDeclarationSyntax constructor when Visible(constructor.Modifiers, isInterface):
                    {
                        var id = "C:" + qualified + ".ctor(" + string.Join(",", constructor.ParameterList.Parameters.Select(ParameterIdentity)) + ")";
                        var signature = constructor.WithBody(null).WithExpressionBody(null)
                            .WithSemicolonToken(SyntaxFactory.Token(SyntaxKind.SemicolonToken))
                            .WithoutTrivia().NormalizeWhitespace().ToFullString();
                        Add(members, diagnostics, ref complete, MakeMember(id, "constructor", signature, sourcePath, constructor.GetLocation(), false));
                        break;
                    }
                    case PropertyDeclarationSyntax property when Visible(property.Modifiers, isInterface):
                    {
                        var accessors = property.AccessorList;
                        if (accessors is not null)
                            accessors = accessors.WithAccessors(SyntaxFactory.List(accessors.Accessors.Select(StripAccessor)));
                        var signature = property.WithAccessorList(accessors).WithExpressionBody(null).WithInitializer(null)
                            .WithSemicolonToken(SyntaxFactory.Token(SyntaxKind.SemicolonToken))
                            .WithoutTrivia().NormalizeWhitespace().ToFullString();
                        Add(members, diagnostics, ref complete, MakeMember(
                            "P:" + qualified + "." + property.Identifier.ValueText, "property", signature,
                            sourcePath, property.GetLocation(), property.Modifiers.Any(token => token.IsKind(SyntaxKind.AbstractKeyword)) ||
                                isInterface && accessors is not null && accessors.Accessors.All(accessor => accessor.Body is null && accessor.ExpressionBody is null)));
                        break;
                    }
                    case IndexerDeclarationSyntax indexer when Visible(indexer.Modifiers, isInterface):
                    {
                        var signature = indexer.WithAccessorList(indexer.AccessorList.WithAccessors(
                                SyntaxFactory.List(indexer.AccessorList.Accessors.Select(StripAccessor))))
                            .WithExpressionBody(null).WithSemicolonToken(SyntaxFactory.Token(SyntaxKind.SemicolonToken))
                            .WithoutTrivia().NormalizeWhitespace().ToFullString();
                        var id = "P:" + qualified + ".this[" + string.Join(",", indexer.ParameterList.Parameters.Select(ParameterIdentity)) + "]";
                        Add(members, diagnostics, ref complete, MakeMember(id, "indexer", signature, sourcePath, indexer.GetLocation(), isInterface));
                        break;
                    }
                    case FieldDeclarationSyntax field when Visible(field.Modifiers, isInterface):
                        foreach (var variable in field.Declaration.Variables)
                        {
                            var keepValue = field.Modifiers.Any(token => token.IsKind(SyntaxKind.ConstKeyword));
                            var declaration = field.Declaration.WithVariables(SyntaxFactory.SingletonSeparatedList(
                                variable.WithInitializer(keepValue ? variable.Initializer : null)));
                            var signature = field.WithDeclaration(declaration).WithoutTrivia().NormalizeWhitespace().ToFullString();
                            Add(members, diagnostics, ref complete, MakeMember(
                                "F:" + qualified + "." + variable.Identifier.ValueText, "field", signature,
                                sourcePath, variable.GetLocation(), false));
                        }
                        break;
                    case EventFieldDeclarationSyntax eventField when Visible(eventField.Modifiers, isInterface):
                        foreach (var variable in eventField.Declaration.Variables)
                        {
                            var declaration = eventField.Declaration.WithVariables(SyntaxFactory.SingletonSeparatedList(variable.WithInitializer(null)));
                            var signature = eventField.WithDeclaration(declaration).WithoutTrivia().NormalizeWhitespace().ToFullString();
                            Add(members, diagnostics, ref complete, MakeMember(
                                "E:" + qualified + "." + variable.Identifier.ValueText, "event", signature,
                                sourcePath, variable.GetLocation(), isInterface));
                        }
                        break;
                    case EventDeclarationSyntax eventDeclaration when Visible(eventDeclaration.Modifiers, isInterface):
                    {
                        var signature = eventDeclaration.WithAccessorList(eventDeclaration.AccessorList.WithAccessors(
                                SyntaxFactory.List(eventDeclaration.AccessorList.Accessors.Select(StripAccessor))))
                            .WithoutTrivia().NormalizeWhitespace().ToFullString();
                        Add(members, diagnostics, ref complete, MakeMember(
                            "E:" + qualified + "." + eventDeclaration.Identifier.ValueText, "event", signature,
                            sourcePath, eventDeclaration.GetLocation(), eventDeclaration.Modifiers.Any(token => token.IsKind(SyntaxKind.AbstractKeyword)) ||
                                isInterface && eventDeclaration.AccessorList.Accessors.All(accessor => accessor.Body is null && accessor.ExpressionBody is null)));
                        break;
                    }
                    case DelegateDeclarationSyntax nestedDelegate when Visible(nestedDelegate.Modifiers, isInterface):
                    {
                        var name = nestedDelegate.Identifier.ValueText;
                        var arity = nestedDelegate.TypeParameterList?.Parameters.Count ?? 0;
                        var id = "T:" + qualified + "." + name + "/" + arity;
                        Add(members, diagnostics, ref complete, MakeMember(id, "delegate",
                            nestedDelegate.WithoutTrivia().NormalizeWhitespace().ToFullString(),
                            sourcePath, nestedDelegate.GetLocation(), false));
                        break;
                    }
                }
            }
        }

        foreach (var declaration in root.DescendantNodes().OfType<DelegateDeclarationSyntax>()
                     .Where(item => item.Parent is not TypeDeclarationSyntax &&
                                    item.Modifiers.Any(token => token.IsKind(SyntaxKind.PublicKeyword))))
        {
            var namespaceName = string.Join(".", declaration.Ancestors().OfType<BaseNamespaceDeclarationSyntax>()
                .Reverse().Select(item => item.Name.ToString()));
            var name = declaration.Identifier.ValueText;
            var arity = declaration.TypeParameterList?.Parameters.Count ?? 0;
            var identity = arity == 0 ? name : name + "/" + arity;
            var qualified = string.IsNullOrEmpty(namespaceName) ? identity : namespaceName + "." + identity;
            Add(members, diagnostics, ref complete, MakeMember("T:" + qualified, "delegate",
                declaration.WithoutTrivia().NormalizeWhitespace().ToFullString(), sourcePath, declaration.GetLocation(), false));
        }
    }

    private static AccessorDeclarationSyntax StripAccessor(AccessorDeclarationSyntax accessor) =>
        accessor.WithBody(null).WithExpressionBody(null).WithSemicolonToken(SyntaxFactory.Token(SyntaxKind.SemicolonToken));

    private static bool IsVisibleType(BaseTypeDeclarationSyntax type)
    {
        var parent = type.Ancestors().OfType<BaseTypeDeclarationSyntax>().FirstOrDefault();
        if (parent is null)
            return type.Modifiers.Any(token => token.IsKind(SyntaxKind.PublicKeyword));

        var visibleWithinParentInterface = parent is InterfaceDeclarationSyntax &&
            !type.Modifiers.Any(token => token.IsKind(SyntaxKind.PrivateKeyword) || token.IsKind(SyntaxKind.InternalKeyword));
        return (visibleWithinParentInterface || IsExternallyAccessible(type.Modifiers)) && IsVisibleType(parent);
    }

    private static string QualifiedType(BaseTypeDeclarationSyntax type)
    {
        var ns = string.Join(".", type.Ancestors().OfType<BaseNamespaceDeclarationSyntax>()
            .Reverse().Select(item => item.Name.ToString()));
        var types = type.Ancestors().OfType<BaseTypeDeclarationSyntax>().Reverse().Append(type)
            .Select(TypeIdentityName);
        var name = string.Join(".", types);
        return string.IsNullOrEmpty(ns) ? name : ns + "." + name;
    }

    private static string TypeIdentityName(BaseTypeDeclarationSyntax type)
    {
        var name = type.Identifier.ValueText;
        if (type is TypeDeclarationSyntax declaration && declaration.TypeParameterList is { Parameters.Count: > 0 } parameters)
            name += "_g" + parameters.Parameters.Count.ToString(System.Globalization.CultureInfo.InvariantCulture);
        return name;
    }

    private static bool Visible(SyntaxTokenList modifiers, bool isInterface) =>
        isInterface
            ? !modifiers.Any(token => token.IsKind(SyntaxKind.PrivateKeyword) || token.IsKind(SyntaxKind.InternalKeyword))
            : IsExternallyAccessible(modifiers);

    private static bool IsExternallyAccessible(SyntaxTokenList modifiers) =>
        modifiers.Any(token => token.IsKind(SyntaxKind.PublicKeyword)) ||
        modifiers.Any(token => token.IsKind(SyntaxKind.ProtectedKeyword)) &&
        !modifiers.Any(token => token.IsKind(SyntaxKind.PrivateKeyword));

    private static string ParameterIdentity(ParameterSyntax parameter)
    {
        var modifier = string.Join(" ", parameter.Modifiers.Select(token => token.ValueText));
        var type = parameter.Type?.WithoutTrivia().NormalizeWhitespace().ToFullString() ?? "?";
        return modifier.Length == 0 ? type : modifier + " " + type;
    }

    private static SpitApiMember MakeMember(
        string id, string kind, string signature, string path, Location location, bool abstractContract) =>
        new(id, kind, signature, path, location.GetLineSpan().StartLinePosition.Line + 1, abstractContract);

    private static void Add(
        IDictionary<string, SpitApiMember> members, List<SpitApiDiagnostic> diagnostics,
        ref bool complete, SpitApiMember member)
    {
        if (members.TryGetValue(member.Id, out var existing))
        {
            if (string.Equals(existing.Signature, member.Signature, StringComparison.Ordinal) &&
                string.Equals(existing.Kind, member.Kind, StringComparison.Ordinal))
                return;
            diagnostics.Add(new SpitApiDiagnostic("SPIT-API-E1002",
                "Conflicting declarations share public API identity: " + member.Id, member.SourcePath, member.Line));
            complete = false;
            return;
        }
        members.Add(member.Id, member);
    }

    private static string Relative(string root, string path) =>
        Path.GetRelativePath(root, path).Replace(Path.DirectorySeparatorChar, '/').Replace(Path.AltDirectorySeparatorChar, '/');

    private static void Add(StringBuilder builder, string value) =>
        builder.Append(value.Length.ToString(System.Globalization.CultureInfo.InvariantCulture)).Append(':').Append(value).Append(';');
}
