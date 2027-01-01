using System.Collections.ObjectModel;

namespace Reaper.SPIT;

public enum SpitUiRole
{
    Window,
    Panel,
    Group,
    Text,
    Button,
    Input,
    List
}

public sealed class SpitUiNode
{
    private readonly ReadOnlyDictionary<string, string> _properties;
    private readonly SpitUiNode[] _children;

    private SpitUiNode(
        string id,
        SpitUiRole role,
        string text,
        SortedDictionary<string, string> properties,
        IEnumerable<SpitUiNode> children)
    {
        Id = id;
        Role = role;
        Text = text;
        _properties = new ReadOnlyDictionary<string, string>(properties);
        _children = children.ToArray();
    }

    public string Id { get; }
    public SpitUiRole Role { get; }
    public string Text { get; }
    public IReadOnlyDictionary<string, string> Properties => _properties;
    public IReadOnlyList<SpitUiNode> Children => Array.AsReadOnly(_children);

    public static SpitUiNode Create(
        string id,
        SpitUiRole role,
        string text = "",
        IReadOnlyDictionary<string, string>? properties = null,
        IEnumerable<SpitUiNode>? children = null)
    {
        if (string.IsNullOrWhiteSpace(id) || id.Length > 128)
            throw new ArgumentException("UI node ID must contain between 1 and 128 characters.", nameof(id));

        ArgumentNullException.ThrowIfNull(text);

        if (text.Length > 16_384)
            throw new ArgumentException("UI text exceeds the supported size.", nameof(text));

        var copied = new SortedDictionary<string, string>(StringComparer.Ordinal);

        if (properties is not null)
        {
            foreach (var pair in properties)
            {
                if (string.IsNullOrWhiteSpace(pair.Key) || pair.Value is null)
                    throw new ArgumentException("UI properties require non-empty keys and non-null values.", nameof(properties));

                copied.Add(pair.Key, pair.Value);
            }
        }

        var childArray = (children ?? []).ToArray();
        if (childArray.Any(child => child is null))
            throw new ArgumentException("UI children cannot contain null entries.", nameof(children));

        return new SpitUiNode(id, role, text, copied, childArray);
    }
}

public sealed record SpitUiValidation(
    bool IsValid,
    IReadOnlyList<SpitDiagnostic> Diagnostics,
    int NodeCount);

public sealed class SpitUiTree
{
    private const int MaximumNodes = 10_000;
    private const int MaximumDepth = 128;

    private SpitUiTree(SpitUiNode root)
    {
        Root = root;
    }

    public SpitUiNode Root { get; }

    public static SpitUiTree Create(SpitUiNode root)
    {
        ArgumentNullException.ThrowIfNull(root);

        if (root.Role != SpitUiRole.Window)
            throw new ArgumentException("A native UI tree must start with a Window node.", nameof(root));

        return new SpitUiTree(root);
    }

    public SpitUiValidation Validate()
    {
        var diagnostics = new List<SpitDiagnostic>();
        var ids = new HashSet<string>(StringComparer.Ordinal);
        var pending = new Stack<(SpitUiNode Node, int Depth)>();
        pending.Push((Root, 0));

        var count = 0;

        while (pending.Count > 0)
        {
            var (node, depth) = pending.Pop();
            count++;

            if (count > MaximumNodes)
            {
                diagnostics.Add(new SpitDiagnostic(
                    "SPIT-E3001",
                    $"UI tree exceeds the {MaximumNodes} node limit."));
                break;
            }

            if (depth > MaximumDepth)
            {
                diagnostics.Add(new SpitDiagnostic(
                    "SPIT-E3002",
                    $"UI tree exceeds the {MaximumDepth} level depth limit."));
                continue;
            }

            if (!ids.Add(node.Id))
            {
                diagnostics.Add(new SpitDiagnostic(
                    "SPIT-E3003",
                    $"UI node IDs must be unique: {node.Id}."));
            }

            for (var index = node.Children.Count - 1; index >= 0; index--)
                pending.Push((node.Children[index], depth + 1));
        }

        return new SpitUiValidation(
            diagnostics.Count == 0,
            diagnostics.AsReadOnly(),
            count);
    }
}

public interface ISpitUiBackend
{
    ValueTask RenderAsync(SpitUiTree tree, CancellationToken cancellationToken);
}
