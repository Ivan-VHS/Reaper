using System.Reflection;
using System.Runtime.InteropServices;

namespace Vhs.Polyglot;

[StructLayout(LayoutKind.Sequential)]
internal struct VhsPolyglotModuleV1
{
    internal uint AbiVersion;
    internal uint StructSize;
    internal nint ModuleIdUtf8;
    internal nint ModuleVersionUtf8;
    internal ulong Capabilities;
}

internal static class VhsPolyglotNative
{
    private const string LibraryName = "vhs_polyglot";

    static VhsPolyglotNative()
    {
        NativeLibrary.SetDllImportResolver(typeof(VhsPolyglotNative).Assembly, ResolveLibrary);
    }

    [DllImport(LibraryName, EntryPoint = "vhs_polyglot_abi_version", ExactSpelling = true,
        CallingConvention = CallingConvention.Cdecl)]
    internal static extern uint AbiVersion();

    [DllImport(LibraryName, EntryPoint = "vhs_polyglot_validate_module_v1", ExactSpelling = true,
        CallingConvention = CallingConvention.Cdecl)]
    internal static extern int ValidateModule(ref VhsPolyglotModuleV1 module);

    [DllImport(LibraryName, EntryPoint = "vhs_polyglot_validate_module_v1", ExactSpelling = true,
        CallingConvention = CallingConvention.Cdecl)]
    internal static extern int ValidateModulePointer(nint module);

    [DllImport(LibraryName, EntryPoint = "vhs_polyglot_status_name", ExactSpelling = true,
        CallingConvention = CallingConvention.Cdecl)]
    internal static extern nint StatusName(int status);

    private static nint ResolveLibrary(
        string libraryName, Assembly assembly, DllImportSearchPath? searchPath)
    {
        _ = assembly;
        _ = searchPath;

        if (!string.Equals(libraryName, LibraryName, StringComparison.Ordinal))
        {
            return nint.Zero;
        }

        string? directory = Environment.GetEnvironmentVariable("VHS_POLYGLOT_NATIVE_DIR");
        if (string.IsNullOrWhiteSpace(directory))
        {
            return nint.Zero;
        }

        string fileName = OperatingSystem.IsWindows()
            ? "vhs_polyglot.dll"
            : OperatingSystem.IsMacOS()
                ? "libvhs_polyglot.dylib"
                : "libvhs_polyglot.so";

        return NativeLibrary.Load(Path.Combine(directory, fileName));
    }
}
