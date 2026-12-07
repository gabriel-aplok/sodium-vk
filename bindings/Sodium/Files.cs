using Sodium.Native;

namespace Sodium;

/// <summary>Reads and writes files, directories, paths, and dialogs.</summary>
public static class Files
{
    /// <summary>Returns true when the file exists.</summary>
    public static bool Exists(string fileName)
    {
        return SodiumNative.SodiumFileExists(fileName) != 0;
    }

    /// <summary>Returns true when the directory exists.</summary>
    public static bool DirectoryExists(string directory)
    {
        return SodiumNative.SodiumDirectoryExists(directory) != 0;
    }

    /// <summary>Compares the file extension without case sensitivity.</summary>
    public static bool IsExtension(string fileName, string extension)
    {
        return SodiumNative.SodiumIsFileExtension(fileName, extension) != 0;
    }

    /// <summary>Loads a UTF-8 text file. Returns null on failure.</summary>
    public static string? LoadText(string fileName)
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumLoadFileText(fileName));
    }

    /// <summary>Saves UTF-8 text to a file. Returns false on failure.</summary>
    public static bool SaveText(string fileName, string text)
    {
        return SodiumNative.SodiumSaveFileText(fileName, text) != 0;
    }

    /// <summary>Returns the extension of a path, including the dot.</summary>
    public static string GetExtension(string fileName)
    {
        return Path.GetExtension(fileName);
    }

    /// <summary>Returns the file name of a path.</summary>
    public static string GetFileName(string filePath)
    {
        return Path.GetFileName(filePath);
    }

    /// <summary>Returns the file name without its extension.</summary>
    public static string? GetFileNameWithoutExtension(string filePath)
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumGetFileNameWithoutExt(filePath));
    }

    /// <summary>Returns the directory part of a path.</summary>
    public static string? GetDirectoryPath(string filePath)
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumGetDirectoryPath(filePath));
    }

    /// <summary>Returns the current working directory.</summary>
    public static string? GetWorkingDirectory()
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumGetWorkingDirectory());
    }

    /// <summary>Returns the writable preferences directory for an application.</summary>
    public static string? GetPreferencesPath(string organization, string application)
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumGetPrefPath(organization, application));
    }

    /// <summary>Creates a directory when missing. Returns false on failure.</summary>
    public static bool MakeDirectory(string directory)
    {
        return SodiumNative.SodiumMakeDirectory(directory) != 0;
    }

    /// <summary>Returns the file size in bytes, or 0 on failure.</summary>
    public static int GetLength(string fileName)
    {
        return SodiumNative.SodiumGetFileLength(fileName);
    }

    /// <summary>Returns the file modification time in Unix seconds, or 0.</summary>
    public static long GetModificationTime(string fileName)
    {
        return SodiumNative.SodiumGetFileModTime(fileName);
    }

    /// <summary>Opens a URL with the system handler. Returns false on failure.</summary>
    public static bool OpenUrl(string url)
    {
        return SodiumNative.SodiumOpenURL(url) != 0;
    }

    /// <summary>Shows a blocking open-file dialog. Returns null on cancel.</summary>
    public static string? OpenFileDialog(string title, string filterName, string filterPattern,
                                         string defaultPath)
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumOpenFileDialog(title, filterName,
                                                                     filterPattern, defaultPath));
    }

    /// <summary>Shows a blocking save-file dialog. Returns null on cancel.</summary>
    public static string? SaveFileDialog(string title, string filterName, string filterPattern,
                                         string defaultPath)
    {
        return NativeText.TakeUtf8(SodiumNative.SodiumSaveFileDialog(title, filterName,
                                                                     filterPattern, defaultPath));
    }

    /// <summary>Enumerates the base names in a directory.</summary>
    public static IEnumerable<string> Enumerate(string directory)
    {
        nint handle = SodiumNative.SodiumOpenDirectory(directory);
        if (handle == 0)
        {
            yield break;
        }
        try
        {
            while (true)
            {
                string? name = ReadDirectory(handle);
                if (name is null)
                {
                    yield break;
                }
                yield return name;
            }
        }
        finally
        {
            CloseDirectory(handle);
        }
    }

    private static unsafe string? ReadDirectory(nint handle)
    {
        return NativeText.FromUtf8(SodiumNative.SodiumReadDirectory((SodiumDir*)handle));
    }

    private static unsafe void CloseDirectory(nint handle)
    {
        SodiumNative.SodiumCloseDirectory((SodiumDir*)handle);
    }

}
