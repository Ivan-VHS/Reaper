using System.Collections.ObjectModel;
using System.Security.Cryptography;
using System.Text;

namespace Reaper.SPIT;

public enum SpitNodeKind
{
    State,
    Service,
    Interface,
    Data,
    Event,
    Framework,
    Operation,
    Project,
    Package
}

public enum SpitDiagnosticSeverity
{
    Info,
    Warning,
    Error
}

public sealed record SpitDiagnostic(
    string Code,
    string Message,
    SpitDiagnosticSeverity Severity = SpitDiagnosticSeverity.Error);

public sealed class SpitNode
{
    private readonly ReadOnlyDictionary<string, string> _metadata;

    private SpitNode(
        string id,
        SpitNodeKind kind,
        string contract,
        SortedDictionary<string, string> metadata)
    {
        Id = id;
        Kind = kind;
        Contract = contract;
        _metadata = new ReadOnlyDictionary<string, string>(metadata);
        Digest = ComputeDigest();
    }

    public string Id { get; }
    public SpitNodeKind Kind { get; }
    public string Contract { get; }
    public IReadOnlyDictionary<string, string> Metadata => _metadata;
    public string Digest { get; }

    public static SpitNode Create(
        string id,
        SpitNodeKind kind,
        string contract,
        IReadOnlyDictionary<string, string>? metadata = null)
    {
        if (string.IsNullOrWhiteSpace(id) || id.Length > 128)
            throw new ArgumentException("Node ID must contain between 1 and 128 characters.", nameof(id));

        if (string.IsNullOrWhiteSpace(contract) || contract.Length > 256)
            throw new ArgumentException("Contract must contain between 1 and 256 characters.", nameof(contract));

        var copied = new SortedDictionary<string, string>(StringComparer.Ordinal);

        if (metadata is not null)
        {
            foreach (var pair in metadata)
            {
                if (string.IsNullOrWhiteSpace(pair.Key) || pair.Key.Length > 128)
                    throw new ArgumentException("Metadata keys must contain between 1 and 128 characters.", nameof(metadata));

                if (pair.Value is null || pair.Value.Length > 16_384)
                    throw new ArgumentException("Metadata values must be non-null and no longer than 16384 characters.", nameof(metadata));

                copied.Add(pair.Key, pair.Value);
            }
        }

        return new SpitNode(id, kind, contract, copied);
    }

    private string ComputeDigest()
    {
        var canonical = new StringBuilder();
        Append(canonical, Id);
        Append(canonical, Kind.ToString());
        Append(canonical, Contract);

        foreach (var pair in _metadata)
        {
            Append(canonical, pair.Key);
            Append(canonical, pair.Value);
        }

        return Convert.ToHexString(
            SHA256.HashData(Encoding.UTF8.GetBytes(canonical.ToString())))
            .ToLowerInvariant();
    }

    internal static void Append(StringBuilder builder, string value)
    {
        builder.Append(value.Length);
        builder.Append(':');
        builder.Append(value);
        builder.Append(';');
    }
}

public sealed record SpitEdge(string From, string To, string Port = "input");

public sealed record SpitGraphValidation(
    bool IsValid,
    IReadOnlyList<SpitDiagnostic> Diagnostics,
    IReadOnlyList<string> TopologicalOrder);

/// <summary>
/// Immutable, deterministically ordered graph used by the Atomic State Weave.
/// </summary>
public sealed class SpitGraph
{
    private readonly SortedDictionary<string, SpitNode> _nodes;
    private readonly SpitEdge[] _edges;

    private SpitGraph(
        SortedDictionary<string, SpitNode> nodes,
        IEnumerable<SpitEdge> edges)
    {
        _nodes = nodes;
        _edges = edges
            .OrderBy(edge => edge.From, StringComparer.Ordinal)
            .ThenBy(edge => edge.To, StringComparer.Ordinal)
            .ThenBy(edge => edge.Port, StringComparer.Ordinal)
            .ToArray();

        Digest = ComputeDigest();
    }

    public static SpitGraph Empty { get; } =
        new(new SortedDictionary<string, SpitNode>(StringComparer.Ordinal), []);

    /// <summary>
    /// Creates a graph in linear construction time without repeated immutable-copy steps.
    /// Cycles are retained for callers to inspect through Validate().
    /// </summary>
    public static SpitGraph Create(
        IEnumerable<SpitNode> nodes,
        IEnumerable<SpitEdge>? edges = null)
    {
        ArgumentNullException.ThrowIfNull(nodes);

        var indexedNodes = new SortedDictionary<string, SpitNode>(StringComparer.Ordinal);
        foreach (var node in nodes)
        {
            ArgumentNullException.ThrowIfNull(node);

            if (!indexedNodes.TryAdd(node.Id, node))
                throw new InvalidOperationException($"Node already exists: {node.Id}");
        }

        var indexedEdges = new List<SpitEdge>();
        var uniqueEdges = new HashSet<SpitEdge>();

        foreach (var edge in edges ?? Array.Empty<SpitEdge>())
        {
            ArgumentNullException.ThrowIfNull(edge);

            if (!indexedNodes.ContainsKey(edge.From) || !indexedNodes.ContainsKey(edge.To))
                throw new ArgumentException("Every graph edge must reference nodes in the graph.", nameof(edges));

            if (string.IsNullOrWhiteSpace(edge.Port) || edge.Port.Length > 64)
                throw new ArgumentException("Edge ports must contain between 1 and 64 characters.", nameof(edges));

            if (!uniqueEdges.Add(edge))
                throw new InvalidOperationException($"Edge already exists: {edge.From} -> {edge.To} ({edge.Port})");

            indexedEdges.Add(edge);
        }

        return new SpitGraph(indexedNodes, indexedEdges);
    }

    public IReadOnlyCollection<SpitNode> Nodes => _nodes.Values;
    public IReadOnlyList<SpitEdge> Edges => Array.AsReadOnly(_edges);
    public string Digest { get; }

    public SpitGraph AddNode(SpitNode node)
    {
        ArgumentNullException.ThrowIfNull(node);

        if (_nodes.ContainsKey(node.Id))
            throw new InvalidOperationException($"Node already exists: {node.Id}");

        var nodes = new SortedDictionary<string, SpitNode>(_nodes, StringComparer.Ordinal)
        {
            [node.Id] = node
        };

        return new SpitGraph(nodes, _edges);
    }

    public SpitGraph ReplaceNode(SpitNode node)
    {
        ArgumentNullException.ThrowIfNull(node);

        if (!_nodes.ContainsKey(node.Id))
            throw new KeyNotFoundException($"Node does not exist: {node.Id}");

        var nodes = new SortedDictionary<string, SpitNode>(_nodes, StringComparer.Ordinal)
        {
            [node.Id] = node
        };

        return new SpitGraph(nodes, _edges);
    }

    public SpitGraph Connect(string from, string to, string port = "input")
    {
        if (string.IsNullOrWhiteSpace(from) || !_nodes.ContainsKey(from))
            throw new ArgumentException("The source node must exist in the graph.", nameof(from));

        if (string.IsNullOrWhiteSpace(to) || !_nodes.ContainsKey(to))
            throw new ArgumentException("The target node must exist in the graph.", nameof(to));

        if (string.IsNullOrWhiteSpace(port) || port.Length > 64)
            throw new ArgumentException("Port must contain between 1 and 64 characters.", nameof(port));

        var edge = new SpitEdge(from, to, port);
        if (_edges.Contains(edge))
            throw new InvalidOperationException($"Edge already exists: {from} -> {to} ({port})");

        return new SpitGraph(
            new SortedDictionary<string, SpitNode>(_nodes, StringComparer.Ordinal),
            _edges.Append(edge));
    }

    public SpitGraphValidation Validate()
    {
        var diagnostics = new List<SpitDiagnostic>();
        var outgoing = _nodes.Keys.ToDictionary(
            id => id,
            _ => new List<string>(),
            StringComparer.Ordinal);
        var incoming = _nodes.Keys.ToDictionary(
            id => id,
            _ => 0,
            StringComparer.Ordinal);

        foreach (var edge in _edges)
        {
            if (!_nodes.ContainsKey(edge.From) || !_nodes.ContainsKey(edge.To))
            {
                diagnostics.Add(new SpitDiagnostic(
                    "SPIT-E1001",
                    $"Edge references a missing endpoint: {edge.From} -> {edge.To}."));
                continue;
            }

            if (string.Equals(edge.From, edge.To, StringComparison.Ordinal))
            {
                diagnostics.Add(new SpitDiagnostic(
                    "SPIT-E1002",
                    $"Self-referencing edge is not allowed: {edge.From}."));
                continue;
            }

            outgoing[edge.From].Add(edge.To);
            incoming[edge.To]++;
        }

        var ready = new SortedSet<string>(
            incoming.Where(pair => pair.Value == 0).Select(pair => pair.Key),
            StringComparer.Ordinal);
        var order = new List<string>(_nodes.Count);

        while (ready.Count > 0)
        {
            var current = ready.Min!;
            ready.Remove(current);
            order.Add(current);

            foreach (var next in outgoing[current].OrderBy(value => value, StringComparer.Ordinal))
            {
                incoming[next]--;
                if (incoming[next] == 0)
                    ready.Add(next);
            }
        }

        if (order.Count != _nodes.Count)
        {
            diagnostics.Add(new SpitDiagnostic(
                "SPIT-E1003",
                "The application graph contains a cycle."));
        }

        return new SpitGraphValidation(
            diagnostics.Count == 0,
            diagnostics.AsReadOnly(),
            order.AsReadOnly());
    }

    public IReadOnlyList<string> GetTopologicalOrder()
    {
        var validation = Validate();
        if (!validation.IsValid)
            throw new InvalidOperationException(validation.Diagnostics[0].Message);

        return validation.TopologicalOrder;
    }

    private string ComputeDigest()
    {
        var canonical = new StringBuilder();

        foreach (var node in _nodes.Values)
        {
            SpitNode.Append(canonical, "node");
            SpitNode.Append(canonical, node.Digest);
        }

        foreach (var edge in _edges)
        {
            SpitNode.Append(canonical, "edge");
            SpitNode.Append(canonical, edge.From);
            SpitNode.Append(canonical, edge.To);
            SpitNode.Append(canonical, edge.Port);
        }

        return Convert.ToHexString(
            SHA256.HashData(Encoding.UTF8.GetBytes(canonical.ToString())))
            .ToLowerInvariant();
    }
}

public sealed record SpitSnapshot(long Generation, SpitGraph Graph)
{
    public string Digest => Graph.Digest;
}

public enum SpitCommitStatus
{
    Committed,
    Conflict,
    InvalidGraph,
    Closed
}

public sealed record SpitCommitResult(
    SpitCommitStatus Status,
    SpitSnapshot? Snapshot,
    IReadOnlyList<SpitDiagnostic> Diagnostics);

public sealed class SpitGraphStore
{
    private readonly object _gate = new();
    private SpitSnapshot _current = new(0, SpitGraph.Empty);

    public SpitSnapshot Current
    {
        get
        {
            lock (_gate)
                return _current;
        }
    }

    public SpitGraphTransaction BeginTransaction()
    {
        var snapshot = Current;
        return new SpitGraphTransaction(this, snapshot);
    }

    internal SpitCommitResult Commit(long expectedGeneration, SpitGraph graph)
    {
        lock (_gate)
        {
            if (_current.Generation != expectedGeneration)
            {
                return new SpitCommitResult(
                    SpitCommitStatus.Conflict,
                    _current,
                    [new SpitDiagnostic(
                        "SPIT-E1101",
                        "The graph changed after this transaction began.")]);
            }

            var validation = graph.Validate();
            if (!validation.IsValid)
            {
                return new SpitCommitResult(
                    SpitCommitStatus.InvalidGraph,
                    _current,
                    validation.Diagnostics);
            }

            _current = new SpitSnapshot(_current.Generation + 1, graph);
            return new SpitCommitResult(
                SpitCommitStatus.Committed,
                _current,
                []);
        }
    }

    public SpitCommitResult Restore(SpitSnapshot snapshot, long expectedGeneration)
    {
        ArgumentNullException.ThrowIfNull(snapshot);

        lock (_gate)
        {
            if (_current.Generation != expectedGeneration)
            {
                return new SpitCommitResult(
                    SpitCommitStatus.Conflict,
                    _current,
                    [new SpitDiagnostic(
                        "SPIT-E1101",
                        "The graph changed before the restore operation.")]);
            }

            var validation = snapshot.Graph.Validate();
            if (!validation.IsValid)
            {
                return new SpitCommitResult(
                    SpitCommitStatus.InvalidGraph,
                    _current,
                    validation.Diagnostics);
            }

            _current = new SpitSnapshot(_current.Generation + 1, snapshot.Graph);
            return new SpitCommitResult(SpitCommitStatus.Committed, _current, []);
        }
    }
}

/// <summary>
/// A single-writer transaction. A commit is accepted only against its base generation.
/// </summary>
public sealed class SpitGraphTransaction : IDisposable
{
    private readonly SpitGraphStore _store;
    private readonly long _baseGeneration;
    private SpitGraph _workingGraph;
    private bool _completed;

    internal SpitGraphTransaction(SpitGraphStore store, SpitSnapshot snapshot)
    {
        _store = store;
        _baseGeneration = snapshot.Generation;
        _workingGraph = snapshot.Graph;
        BaseSnapshot = snapshot;
    }

    public SpitSnapshot BaseSnapshot { get; }
    public SpitGraph WorkingGraph => _workingGraph;

    public SpitGraphTransaction Add(SpitNode node)
    {
        EnsureOpen();
        _workingGraph = _workingGraph.AddNode(node);
        return this;
    }

    public SpitGraphTransaction Replace(SpitNode node)
    {
        EnsureOpen();
        _workingGraph = _workingGraph.ReplaceNode(node);
        return this;
    }

    public SpitGraphTransaction Connect(string from, string to, string port = "input")
    {
        EnsureOpen();
        _workingGraph = _workingGraph.Connect(from, to, port);
        return this;
    }

    public SpitCommitResult Commit()
    {
        if (_completed)
        {
            return new SpitCommitResult(
                SpitCommitStatus.Closed,
                _store.Current,
                [new SpitDiagnostic("SPIT-E1102", "Transaction is already closed.")]);
        }

        _completed = true;
        return _store.Commit(_baseGeneration, _workingGraph);
    }

    public void Rollback()
    {
        _completed = true;
    }

    public void Dispose() => Rollback();

    private void EnsureOpen()
    {
        if (_completed)
            throw new InvalidOperationException("Transaction is already closed.");
    }
}

public sealed record SpitSnapshotDiff(
    IReadOnlyList<string> Added,
    IReadOnlyList<string> Removed,
    IReadOnlyList<string> Changed,
    IReadOnlyList<SpitEdge> AddedEdges,
    IReadOnlyList<SpitEdge> RemovedEdges)
{
    public static SpitSnapshotDiff Compare(SpitSnapshot before, SpitSnapshot after)
    {
        ArgumentNullException.ThrowIfNull(before);
        ArgumentNullException.ThrowIfNull(after);

        var oldNodes = before.Graph.Nodes.ToDictionary(node => node.Id, StringComparer.Ordinal);
        var newNodes = after.Graph.Nodes.ToDictionary(node => node.Id, StringComparer.Ordinal);

        var added = newNodes.Keys
            .Except(oldNodes.Keys, StringComparer.Ordinal)
            .OrderBy(id => id, StringComparer.Ordinal)
            .ToArray();

        var removed = oldNodes.Keys
            .Except(newNodes.Keys, StringComparer.Ordinal)
            .OrderBy(id => id, StringComparer.Ordinal)
            .ToArray();

        var changed = oldNodes.Keys
            .Intersect(newNodes.Keys, StringComparer.Ordinal)
            .Where(id => !string.Equals(oldNodes[id].Digest, newNodes[id].Digest, StringComparison.Ordinal))
            .OrderBy(id => id, StringComparer.Ordinal)
            .ToArray();

        var oldEdges = before.Graph.Edges.ToHashSet();
        var newEdges = after.Graph.Edges.ToHashSet();
        var addedEdges = newEdges.Except(oldEdges)
            .OrderBy(edge => edge.From, StringComparer.Ordinal)
            .ThenBy(edge => edge.To, StringComparer.Ordinal)
            .ThenBy(edge => edge.Port, StringComparer.Ordinal)
            .ToArray();
        var removedEdges = oldEdges.Except(newEdges)
            .OrderBy(edge => edge.From, StringComparer.Ordinal)
            .ThenBy(edge => edge.To, StringComparer.Ordinal)
            .ThenBy(edge => edge.Port, StringComparer.Ordinal)
            .ToArray();

        return new SpitSnapshotDiff(
            Array.AsReadOnly(added),
            Array.AsReadOnly(removed),
            Array.AsReadOnly(changed),
            Array.AsReadOnly(addedEdges),
            Array.AsReadOnly(removedEdges));
    }
}
