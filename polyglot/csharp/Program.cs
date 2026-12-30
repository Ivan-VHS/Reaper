using System.Runtime.InteropServices;
using Vhs.Polyglot;

internal static class Program
{
    private static int Main()
    {
        if (VhsPolyglotNative.AbiVersion() != 1u)
        {
            Console.Error.WriteLine("Unexpected native ABI version.");
            return 1;
        }

        nint moduleId = Marshal.StringToCoTaskMemUTF8("vhs.polyglot.csharp-smoke");
        nint moduleVersion = Marshal.StringToCoTaskMemUTF8("1.0.0");
        nint empty = Marshal.StringToCoTaskMemUTF8(string.Empty);

        try
        {
            var module = new VhsPolyglotModuleV1
            {
                AbiVersion = 1u,
                StructSize = (uint)Marshal.SizeOf<VhsPolyglotModuleV1>(),
                ModuleIdUtf8 = moduleId,
                ModuleVersionUtf8 = moduleVersion,
                Capabilities = 0UL
            };

            if (!ExpectStatus(VhsPolyglotNative.ValidateModule(ref module), 0, "valid descriptor"))
                return 2;

            module.AbiVersion = 99u;
            if (!ExpectStatus(VhsPolyglotNative.ValidateModule(ref module), 2, "ABI mismatch"))
                return 3;
            module.AbiVersion = 1u;

            module.StructSize = 4u;
            if (!ExpectStatus(VhsPolyglotNative.ValidateModule(ref module), 3, "undersized descriptor"))
                return 4;
            module.StructSize = (uint)Marshal.SizeOf<VhsPolyglotModuleV1>();

            module.ModuleIdUtf8 = empty;
            if (!ExpectStatus(VhsPolyglotNative.ValidateModule(ref module), 4, "empty module ID"))
                return 5;
            module.ModuleIdUtf8 = moduleId;

            module.ModuleVersionUtf8 = empty;
            if (!ExpectStatus(VhsPolyglotNative.ValidateModule(ref module), 5, "empty module version"))
                return 6;

            if (!ExpectStatus(VhsPolyglotNative.ValidateModulePointer(nint.Zero), 1, "null descriptor"))
                return 7;

            string? successName = Marshal.PtrToStringUTF8(VhsPolyglotNative.StatusName(0));
            string? unknownName = Marshal.PtrToStringUTF8(VhsPolyglotNative.StatusName(999));
            if (successName != "ok" || unknownName != "unknown_status")
            {
                Console.Error.WriteLine("Stable native status names were not preserved.");
                return 8;
            }

            Console.WriteLine("C# 14 / .NET 10 VHS Polyglot ABI v1 smoke test passed.");
            return 0;
        }
        finally
        {
            Marshal.FreeCoTaskMem(moduleId);
            Marshal.FreeCoTaskMem(moduleVersion);
            Marshal.FreeCoTaskMem(empty);
        }
    }

    private static bool ExpectStatus(int actual, int expected, string label)
    {
        if (actual == expected)
        {
            return true;
        }

        string? statusName = Marshal.PtrToStringUTF8(VhsPolyglotNative.StatusName(actual));
        Console.Error.WriteLine($"{label}: expected status {expected}, received {actual} ({statusName ?? "unknown"}).");
        return false;
    }
}
