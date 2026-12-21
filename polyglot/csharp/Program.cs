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

            int status = VhsPolyglotNative.ValidateModule(ref module);
            if (status != 0)
            {
                string? name = Marshal.PtrToStringUTF8(VhsPolyglotNative.StatusName(status));
                Console.Error.WriteLine($"Valid descriptor rejected: {name ?? status.ToString()}");
                return 2;
            }

            module.AbiVersion = 99u;
            status = VhsPolyglotNative.ValidateModule(ref module);
            if (status != 2)
            {
                Console.Error.WriteLine("ABI mismatch was not rejected.");
                return 3;
            }

            Console.WriteLine("C# P/Invoke ABI smoke test passed.");
            return 0;
        }
        finally
        {
            Marshal.FreeCoTaskMem(moduleId);
            Marshal.FreeCoTaskMem(moduleVersion);
        }
    }
}
