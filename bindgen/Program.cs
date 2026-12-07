namespace Sodium.BindGen;

internal static class Program
{
    private static int Main(string[] args)
    {
        string root = Directory.GetCurrentDirectory();
        string? output = null;
        bool check = false;

        for (int index = 0; index < args.Length; index++)
        {
            switch (args[index])
            {
                case "--root":
                    root = Path.GetFullPath(args[++index]);
                    break;
                case "--out":
                    output = Path.GetFullPath(args[++index]);
                    break;
                case "--check":
                    check = true;
                    break;
                default:
                    Console.Error.WriteLine($"unknown argument: {args[index]}");
                    return 2;
            }
        }

        output ??= Path.Combine(root, "bindings", "Sodium.Native", "Generated");

        string sodiumHeader = Path.Combine(root, "include", "sodium.h");
        string audioHeader = Path.Combine(root, "include", "sodium_audio.h");

        try
        {
            CHeader sodium = CHeaderParser.Parse(sodiumHeader, "sodium");
            CHeader audio = CHeaderParser.Parse(audioHeader, "sodium_audio");
            EmitResult result = new();
            Add(result, Emitter.Emit(sodium));
            Add(result, Emitter.Emit(audio));
            result.Files["AbiLayout.c"] = Emitter.EmitAbi(sodium, audio);

            if (check)
            {
                return Check(output, result);
            }

            Write(output, result);
            int functions = sodium.Functions.Count(item => !item.Unsupported) +
                            audio.Functions.Count(item => !item.Unsupported);
            Console.WriteLine($"generated {functions} functions and {result.Files.Count} files into {output}");
            return 0;
        }
        catch (Exception error)
        {
            Console.Error.WriteLine(error.Message);
            return 2;
        }
    }

    private static void Add(EmitResult target, EmitResult source)
    {
        foreach ((string name, string content) in source.Files)
        {
            target.Files[name] = content;
        }
    }

    private static void Write(string output, EmitResult result)
    {
        Directory.CreateDirectory(output);
        foreach (string existing in Directory.GetFiles(output, "*.g.cs"))
        {
            File.Delete(existing);
        }
        foreach (string existing in Directory.GetFiles(output, "Unsupported-*.txt"))
        {
            File.Delete(existing);
        }
        foreach ((string name, string content) in result.Files)
        {
            File.WriteAllText(Path.Combine(output, name), content);
        }
    }

    private static int Check(string output, EmitResult result)
    {
        bool failed = false;
        foreach ((string name, string content) in result.Files)
        {
            string path = Path.Combine(output, name);
            if (!File.Exists(path))
            {
                Console.Error.WriteLine($"missing generated file: {path}");
                failed = true;
                continue;
            }
            if (File.ReadAllText(path) != content)
            {
                Console.Error.WriteLine($"out of date: {path}");
                failed = true;
            }
        }
        if (Directory.Exists(output))
        {
            foreach (string path in Directory.GetFiles(output))
            {
                string name = Path.GetFileName(path);
                bool generated = name.EndsWith(".g.cs", StringComparison.Ordinal) ||
                                 name.StartsWith("Unsupported-", StringComparison.Ordinal);
                if (generated && !result.Files.ContainsKey(name))
                {
                    Console.Error.WriteLine($"stale generated file: {path}");
                    failed = true;
                }
            }
        }
        if (failed)
        {
            return 1;
        }
        Console.WriteLine("generated bindings are up to date");
        return 0;
    }
}
