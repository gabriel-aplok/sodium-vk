using System.Reflection;
using System.Runtime.InteropServices;
using Sodium.Native;

if (args.Length != 1)
{
    Console.Error.WriteLine("usage: Sodium.AbiCheck <abi_layout.txt>");
    return 2;
}

string[] lines = File.ReadAllLines(args[0]);
Dictionary<string, Type> structs = typeof(SodiumNative).Assembly.GetTypes()
    .Where(type => type.Namespace == "Sodium.Native" && type.IsValueType && !type.IsEnum)
    .ToDictionary(type => type.Name, StringComparer.Ordinal);

int failures = 0;
int checkedStructs = 0;
int checkedFields = 0;

foreach (string line in lines)
{
    string[] parts = line.Split(' ');
    if (parts.Length == 3 && parts[0] == "struct")
    {
        if (!structs.TryGetValue(parts[1], out Type? type))
        {
            Console.Error.WriteLine($"missing generated struct: {parts[1]}");
            failures++;
            continue;
        }
        long expected = long.Parse(parts[2]);
        long actual = Marshal.SizeOf(type);
        if (expected != actual)
        {
            Console.Error.WriteLine($"size mismatch {parts[1]}: c={expected} dotnet={actual}");
            failures++;
        }
        checkedStructs++;
        continue;
    }

    if (parts.Length == 4 && parts[0] == "field")
    {
        if (!structs.TryGetValue(parts[1], out Type? type))
        {
            Console.Error.WriteLine($"missing generated struct: {parts[1]}");
            failures++;
            continue;
        }
        FieldInfo? field = type.GetField(parts[2], BindingFlags.Public | BindingFlags.Instance);
        if (field is null)
        {
            Console.Error.WriteLine($"missing generated field: {parts[1]}.{parts[2]}");
            failures++;
            continue;
        }
        long expected = long.Parse(parts[3]);
        long actual = (long)Marshal.OffsetOf(type, parts[2]);
        if (expected != actual)
        {
            Console.Error.WriteLine($"offset mismatch {parts[1]}.{parts[2]}: c={expected} dotnet={actual}");
            failures++;
        }
        checkedFields++;
    }
}

if (failures > 0)
{
    Console.Error.WriteLine($"{failures} abi mismatches");
    return 1;
}

Console.WriteLine($"abi ok: {checkedStructs} structs, {checkedFields} fields");
return 0;
