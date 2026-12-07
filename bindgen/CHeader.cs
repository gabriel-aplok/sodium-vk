using System.Text.RegularExpressions;

namespace Sodium.BindGen;

internal sealed class CStruct
{
    public required string Name { get; init; }
    public bool Opaque { get; init; }
    public List<CField> Fields { get; } = new();
}

internal sealed class CField
{
    public required string Type { get; init; }
    public required string Name { get; init; }
    public int ArrayLength { get; init; }
}

internal sealed class CEnum
{
    public required string Name { get; init; }
    public List<CEnumerator> Values { get; } = new();
}

internal sealed class CEnumerator
{
    public required string Name { get; init; }
    public string? Expression { get; init; }
}

internal sealed class CFunction
{
    public required string Library { get; init; }
    public required string ReturnType { get; init; }
    public required string Name { get; init; }
    public List<CParameter> Parameters { get; } = new();
    public bool Unsupported { get; init; }
    public string? UnsupportedReason { get; init; }
}

internal sealed class CParameter
{
    public required string Type { get; init; }
    public required string Name { get; init; }
}

internal sealed class CFunctionPointer
{
    public required string Library { get; init; }
    public required string Name { get; init; }
    public required string ReturnType { get; init; }
    public List<CParameter> Parameters { get; } = new();
}

internal sealed class CDefine
{
    public required string Name { get; init; }
    public required string Value { get; init; }
}

internal sealed class CHeader
{
    public required string Library { get; init; }
    public List<CStruct> Structs { get; } = new();
    public List<CEnum> Enums { get; } = new();
    public List<CFunctionPointer> FunctionPointers { get; } = new();
    public List<CFunction> Functions { get; } = new();
    public List<CDefine> Defines { get; } = new();
}

internal static class CHeaderParser
{
    private static readonly Regex CommentBlock = new(@"/\*.*?\*/", RegexOptions.Singleline);
    private static readonly Regex CommentLine = new(@"//[^\n]*");
    private static readonly Regex DefinePattern = new(@"^#define\s+(\w+)\s+(.+)$");
    private static readonly Regex OpaquePattern = new(@"^typedef\s+struct\s+(\w+)\s+(\w+)\s*;$");
    private static readonly Regex StructStart = new(@"^typedef\s+struct\s+(\w+)\s*\{$");
    private static readonly Regex EnumStart = new(@"^typedef\s+enum\s+(\w+)\s*\{$");
    private static readonly Regex FieldPattern = new(@"^(.*?)\b([A-Za-z_]\w*)(?:\[(\d+)\])?;$");
    private static readonly Regex PointerPattern = new(@"^typedef\s+(.*?)\s*\(\s*\*\s*(\w+)\s*\)\s*\((.*)\)\s*;$");

    private static readonly HashSet<string> IgnoredDefines = new(StringComparer.Ordinal)
    {
        "SODIUM_H",
        "SODIUM_AUDIO_H"
    };

    public static CHeader Parse(string path, string library)
    {
        string text = File.ReadAllText(path);
        text = CommentBlock.Replace(text, "");
        text = CommentLine.Replace(text, "");
        string[] lines = text.Split('\n').Select(line => line.Trim()).ToArray();

        CHeader header = new() { Library = library };
        int index = 0;
        while (index < lines.Length)
        {
            string line = lines[index];
            if (line.Length == 0 || line.StartsWith('#'))
            {
                if (line.StartsWith("#define", StringComparison.Ordinal))
                {
                    Match match = DefinePattern.Match(line);
                    if (match.Success && !IgnoredDefines.Contains(match.Groups[1].Value))
                    {
                        header.Defines.Add(new CDefine
                        {
                            Name = match.Groups[1].Value,
                            Value = match.Groups[2].Value.Trim()
                        });
                    }
                }
                index++;
                continue;
            }

            if (line is "extern \"C\" {" or "}")
            {
                index++;
                continue;
            }

            Match opaque = OpaquePattern.Match(line);
            if (opaque.Success)
            {
                header.Structs.Add(new CStruct
                {
                    Name = opaque.Groups[1].Value,
                    Opaque = true
                });
                index++;
                continue;
            }

            Match structStart = StructStart.Match(line);
            if (structStart.Success)
            {
                CStruct item = new() { Name = structStart.Groups[1].Value };
                index++;
                while (index < lines.Length && !lines[index].StartsWith('}'))
                {
                    string fieldLine = lines[index];
                    if (fieldLine.Length > 0)
                    {
                        Match field = FieldPattern.Match(fieldLine);
                        if (!field.Success)
                        {
                            throw new InvalidOperationException(
                                $"cannot parse struct field '{fieldLine}' in {path}");
                        }
                        item.Fields.Add(new CField
                        {
                            Type = field.Groups[1].Value.Trim(),
                            Name = field.Groups[2].Value,
                            ArrayLength = field.Groups[3].Success
                                ? int.Parse(field.Groups[3].Value)
                                : 0
                        });
                    }
                    index++;
                }
                index++;
                header.Structs.Add(item);
                continue;
            }

            Match enumStart = EnumStart.Match(line);
            if (enumStart.Success)
            {
                CEnum item = new() { Name = enumStart.Groups[1].Value };
                index++;
                while (index < lines.Length && !lines[index].StartsWith('}'))
                {
                    string valueLine = lines[index].TrimEnd(',');
                    if (valueLine.Length > 0)
                    {
                        int equals = valueLine.IndexOf('=');
                        item.Values.Add(new CEnumerator
                        {
                            Name = equals >= 0
                                ? valueLine[..equals].Trim()
                                : valueLine.Trim(),
                            Expression = equals >= 0
                                ? valueLine[(equals + 1)..].Trim()
                                : null
                        });
                    }
                    index++;
                }
                index++;
                header.Enums.Add(item);
                continue;
            }

            if (line.StartsWith("typedef", StringComparison.Ordinal))
            {
                string statement = ReadStatement(lines, ref index);
                Match pointer = PointerPattern.Match(statement);
                if (!pointer.Success)
                {
                    throw new InvalidOperationException($"cannot parse typedef '{statement}' in {path}");
                }
                CFunctionPointer functionPointer = new()
                {
                    Library = library,
                    Name = pointer.Groups[2].Value,
                    ReturnType = pointer.Groups[1].Value.Trim()
                };
                AddParameters(functionPointer.Parameters, pointer.Groups[3].Value);
                header.FunctionPointers.Add(functionPointer);
                continue;
            }

            string declaration = ReadStatement(lines, ref index);
            (string returnType, string name, string parameterText) = SplitDeclaration(declaration);
            CFunction function = new()
            {
                Library = library,
                ReturnType = returnType,
                Name = name
            };
            bool variadic = false;
            if (parameterText.Contains("...", StringComparison.Ordinal))
            {
                variadic = true;
            }
            else
            {
                AddParameters(function.Parameters, parameterText);
            }
            if (function.Parameters.Any(parameter => parameter.Type.Contains("va_list", StringComparison.Ordinal)))
            {
                function = new CFunction
                {
                    Library = library,
                    ReturnType = returnType,
                    Name = name,
                    Unsupported = true,
                    UnsupportedReason = "va_list parameter"
                };
            }
            else if (variadic)
            {
                function = new CFunction
                {
                    Library = library,
                    ReturnType = returnType,
                    Name = name,
                    Unsupported = true,
                    UnsupportedReason = "variadic"
                };
            }
            header.Functions.Add(function);
        }

        header.Functions.Sort((left, right) => string.CompareOrdinal(left.Name, right.Name));
        header.Structs.Sort((left, right) => string.CompareOrdinal(left.Name, right.Name));
        header.Enums.Sort((left, right) => string.CompareOrdinal(left.Name, right.Name));
        header.FunctionPointers.Sort((left, right) => string.CompareOrdinal(left.Name, right.Name));
        return header;
    }

    private static string ReadStatement(string[] lines, ref int index)
    {
        string statement = lines[index];
        while (!statement.EndsWith(';'))
        {
            index++;
            if (index >= lines.Length)
            {
                throw new InvalidOperationException($"unterminated declaration '{statement}'");
            }
            statement += " " + lines[index];
        }
        index++;
        return statement.Trim();
    }

    private static (string ReturnType, string Name, string Parameters) SplitDeclaration(string declaration)
    {
        int paren = declaration.IndexOf('(');
        if (paren < 0)
        {
            throw new InvalidOperationException($"not a function declaration '{declaration}'");
        }
        string before = declaration[..paren].Trim();
        int nameStart = before.LastIndexOf(' ');
        if (nameStart < 0)
        {
            throw new InvalidOperationException($"cannot find function name in '{declaration}'");
        }
        string returnType = before[..nameStart].Trim();
        string name = before[(nameStart + 1)..].Trim();
        int close = declaration.LastIndexOf(')');
        string parameters = declaration[(paren + 1)..close].Trim();
        return (returnType, name, parameters);
    }

    private static void AddParameters(List<CParameter> target, string text)
    {
        if (text.Length == 0 || text == "void")
        {
            return;
        }
        foreach (string part in text.Split(','))
        {
            string parameter = part.Trim();
            if (parameter.Length == 0)
            {
                continue;
            }
            int nameStart = parameter.LastIndexOfAny(new[] { ' ', '*' });
            if (nameStart < 0)
            {
                throw new InvalidOperationException($"cannot parse parameter '{parameter}'");
            }
            string type = parameter[..nameStart].Trim();
            string name = parameter[(nameStart + 1)..].Trim();
            if (type.Length == 0)
            {
                throw new InvalidOperationException($"cannot parse parameter type in '{parameter}'");
            }
            target.Add(new CParameter { Type = type, Name = name });
        }
    }
}
