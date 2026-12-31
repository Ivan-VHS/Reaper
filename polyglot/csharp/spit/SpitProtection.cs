using System.Collections.ObjectModel;

namespace Reaper.SPIT;

public enum SpitDataClassification
{
    Public,
    Internal,
    Confidential,
    Secret
}

/// <summary>
/// Redacts classified values from diagnostics. It is not a cryptographic key store.
/// </summary>
public sealed class SpitProtectionPolicy
{
    private readonly HashSet<string> _secretNames;
    private readonly HashSet<string> _confidentialNames;

    public SpitProtectionPolicy(
        IEnumerable<string>? secretNames = null,
        IEnumerable<string>? confidentialNames = null)
    {
        _secretNames = new HashSet<string>(
            secretNames ?? ["password", "token", "secret", "privatekey", "apikey", "authorization"],
            StringComparer.OrdinalIgnoreCase);

        _confidentialNames = new HashSet<string>(
            confidentialNames ?? ["email", "phone", "address", "account"],
            StringComparer.OrdinalIgnoreCase);
    }

    public static SpitProtectionPolicy Default { get; } = new();

    public SpitDataClassification Classify(string name)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(name);

        if (_secretNames.Contains(name))
            return SpitDataClassification.Secret;

        if (_confidentialNames.Contains(name))
            return SpitDataClassification.Confidential;

        return SpitDataClassification.Internal;
    }

    public string Redact(string name, string? value)
    {
        if (value is null)
            return string.Empty;

        return Classify(name) >= SpitDataClassification.Confidential
            ? "[REDACTED]"
            : value;
    }

    public IReadOnlyDictionary<string, string> Redact(
        IReadOnlyDictionary<string, string?> values)
    {
        ArgumentNullException.ThrowIfNull(values);

        var result = new SortedDictionary<string, string>(StringComparer.Ordinal);

        foreach (var pair in values)
            result[pair.Key] = Redact(pair.Key, pair.Value);

        return new ReadOnlyDictionary<string, string>(result);
    }
}
