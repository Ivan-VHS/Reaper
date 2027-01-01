using System.Runtime.InteropServices;

internal readonly record struct CheckedValue(bool Success, int Value);

internal static class NativeMethods
{
    private const string NativeLibraryName = "ivhs_native_interop";
    [DllImport(NativeLibraryName, EntryPoint = "ivhs_checked_add_i32", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    [return: MarshalAs(UnmanagedType.I1)]
    internal static extern bool CheckedAddI32(int lhs, int rhs, out int result);
    [DllImport(NativeLibraryName, EntryPoint = "ivhs_checked_add_i32", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    [return: MarshalAs(UnmanagedType.I1)]
    internal static extern bool CheckedAddI32WithPointer(int lhs, int rhs, IntPtr result);
}

internal static class Program
{
    private static CheckedValue Add(int lhs, int rhs)
    {
        bool success = NativeMethods.CheckedAddI32(lhs, rhs, out int value);
        return new CheckedValue(success, value);
    }
    private static void Ensure(bool condition, string message)
    {
        if (!condition) throw new InvalidOperationException(message);
    }
    private static int Main()
    {
        Ensure(Add(19, 23) is { Success: true, Value: 42 }, "positive addition failed");
        Ensure(Add(-8, 3) is { Success: true, Value: -5 }, "negative addition failed");
        Ensure(!Add(int.MaxValue, 1).Success, "overflow must be rejected");
        Ensure(!NativeMethods.CheckedAddI32WithPointer(1, 2, IntPtr.Zero), "null pointer must be rejected");
        Console.WriteLine("C# 12 / .NET 8 P/Invoke interoperability: PASS");
        return 0;
    }
}
