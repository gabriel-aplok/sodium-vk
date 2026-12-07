using Sodium.Native;

namespace Sodium;

/// <summary>Creates the window and drives the frame loop.</summary>
public static class Window
{
    /// <summary>Creates the window and renderer. Returns false on failure.</summary>
    public static bool Init(int width, int height, string title)
    {
        DeferredReleases.Drain();
        if (SodiumNative.SodiumInitWindow(width, height, title) == 0)
        {
            return false;
        }
        DeferredReleases.SetRendererAlive();
        return true;
    }

    /// <summary>Closes the window and releases renderer resources.</summary>
    public static void Close()
    {
        DeferredReleases.Shutdown(SodiumNative.SodiumCloseWindow);
    }

    /// <summary>Returns true when the user asked to close the window.</summary>
    public static bool ShouldClose()
    {
        return SodiumNative.SodiumWindowShouldClose() != 0;
    }

    /// <summary>Sets the window title.</summary>
    public static void SetTitle(string title)
    {
        SodiumNative.SodiumSetWindowTitle(title);
    }

    /// <summary>Resizes the window. Returns false when the size is rejected.</summary>
    public static bool SetSize(int width, int height)
    {
        return SodiumNative.SodiumSetWindowSize(width, height) != 0;
    }

    /// <summary>Sets the frame rate cap. Zero removes the software cap.</summary>
    public static void SetTargetFps(int framesPerSecond)
    {
        SodiumNative.SodiumSetTargetFPS(framesPerSecond);
    }

    /// <summary>Returns the measured frames per second.</summary>
    public static int Fps => SodiumNative.SodiumGetFPS();

    /// <summary>Returns the last frame time in seconds.</summary>
    public static double FrameTime => SodiumNative.SodiumGetFrameTime();

    /// <summary>Returns seconds since the library started.</summary>
    public static double Time => SodiumNative.SodiumGetTime();

    /// <summary>Returns the screen width in pixels.</summary>
    public static int ScreenWidth => SodiumNative.SodiumGetScreenWidth();

    /// <summary>Returns the screen height in pixels.</summary>
    public static int ScreenHeight => SodiumNative.SodiumGetScreenHeight();

    /// <summary>Returns true when the window is ready.</summary>
    public static bool IsReady => SodiumNative.SodiumIsWindowReady() != 0;

    /// <summary>Returns true when the window was resized this frame.</summary>
    public static bool IsResized => SodiumNative.SodiumIsWindowResized() != 0;

    /// <summary>Returns true when the window has focus.</summary>
    public static bool IsFocused => SodiumNative.SodiumIsWindowFocused() != 0;

    /// <summary>Returns true in fullscreen mode.</summary>
    public static bool IsFullscreen => SodiumNative.SodiumIsWindowFullscreen() != 0;

    /// <summary>Returns true when maximized.</summary>
    public static bool IsMaximized => SodiumNative.SodiumIsWindowMaximized() != 0;

    /// <summary>Returns true when minimized.</summary>
    public static bool IsMinimized => SodiumNative.SodiumIsWindowMinimized() != 0;

    /// <summary>Returns true when the window is resizable.</summary>
    public static bool IsResizable => SodiumNative.SodiumIsWindowResizable() != 0;

    /// <summary>Returns true when the window has no border.</summary>
    public static bool IsBorderless => SodiumNative.SodiumIsWindowBorderless() != 0;

    /// <summary>Returns true when the window stays above others.</summary>
    public static bool IsAlwaysOnTop => SodiumNative.SodiumIsWindowAlwaysOnTop() != 0;

    /// <summary>Returns the window position.</summary>
    public static SodiumVec2 Position => SodiumNative.SodiumGetWindowPosition();

    /// <summary>Returns the window content scale.</summary>
    public static float Scale => SodiumNative.SodiumGetWindowScale();

    /// <summary>
    /// Returns the usable content area in pixels. It excludes notches, status
    /// bars, and rounded corners. Call it after init and after a resize.
    /// </summary>
    public static SodiumRectangle SafeArea => SodiumNative.SodiumGetWindowSafeArea();

    /// <summary>Returns the window opacity from 0 to 1.</summary>
    public static float Opacity => SodiumNative.SodiumGetWindowOpacity();

    /// <summary>Returns the window state flags.</summary>
    public static uint State => SodiumNative.SodiumGetWindowState();

    /// <summary>Reads the minimum window size.</summary>
    public static unsafe void GetMinimumSize(out int width, out int height)
    {
        int valueWidth;
        int valueHeight;
        SodiumNative.SodiumGetWindowMinimumSize(&valueWidth, &valueHeight);
        width = valueWidth;
        height = valueHeight;
    }

    /// <summary>Sets fullscreen mode. Returns false on failure.</summary>
    public static bool SetFullscreen(bool fullscreen)
    {
        return SodiumNative.SodiumSetWindowFullscreen(fullscreen ? 1 : 0) != 0;
    }

    /// <summary>Sets whether the window is resizable.</summary>
    public static bool SetResizable(bool resizable)
    {
        return SodiumNative.SodiumSetWindowResizable(resizable ? 1 : 0) != 0;
    }

    /// <summary>Sets whether the window has no border.</summary>
    public static bool SetBorderless(bool borderless)
    {
        return SodiumNative.SodiumSetWindowBorderless(borderless ? 1 : 0) != 0;
    }

    /// <summary>Sets whether the window stays above others.</summary>
    public static bool SetAlwaysOnTop(bool onTop)
    {
        return SodiumNative.SodiumSetWindowAlwaysOnTop(onTop ? 1 : 0) != 0;
    }

    /// <summary>Sets the window opacity from 0 to 1.</summary>
    public static bool SetOpacity(float opacity)
    {
        return SodiumNative.SodiumSetWindowOpacity(opacity) != 0;
    }

    /// <summary>Sets the minimum window size.</summary>
    public static bool SetMinimumSize(int width, int height)
    {
        return SodiumNative.SodiumSetWindowMinimumSize(width, height) != 0;
    }

    /// <summary>Sets the maximum window size.</summary>
    public static bool SetMaximumSize(int width, int height)
    {
        return SodiumNative.SodiumSetWindowMaximumSize(width, height) != 0;
    }

    /// <summary>Moves the window.</summary>
    public static bool SetPosition(int x, int y)
    {
        return SodiumNative.SodiumSetWindowPosition(x, y) != 0;
    }

    /// <summary>Moves the window to a monitor.</summary>
    public static bool SetMonitor(int monitor)
    {
        return SodiumNative.SodiumSetWindowMonitor(monitor) != 0;
    }

    /// <summary>Sets the window icon from a file.</summary>
    public static bool SetIcon(string fileName)
    {
        return SodiumNative.SodiumSetWindowIcon(fileName) != 0;
    }

    /// <summary>Gives the window focus.</summary>
    public static void Focus()
    {
        SodiumNative.SodiumSetWindowFocused();
    }

    /// <summary>Maximizes the window.</summary>
    public static void Maximize()
    {
        SodiumNative.SodiumMaximizeWindow();
    }

    /// <summary>Minimizes the window.</summary>
    public static void Minimize()
    {
        SodiumNative.SodiumMinimizeWindow();
    }

    /// <summary>Restores the window from minimized or maximized.</summary>
    public static void Restore()
    {
        SodiumNative.SodiumRestoreWindow();
    }

    /// <summary>Returns the clipboard text, or null.</summary>
    public static string? ClipboardText => NativeText.FromUtf8(SodiumNative.SodiumGetClipboardText());

    /// <summary>Sets the clipboard text. Returns false on failure.</summary>
    public static bool SetClipboardText(string text)
    {
        return SodiumNative.SodiumSetClipboardText(text) != 0;
    }

    /// <summary>Returns the current mouse cursor shape.</summary>
    public static SodiumMouseCursor Cursor => SodiumNative.SodiumGetMouseCursor();

    /// <summary>Sets the mouse cursor shape. Returns false on failure.</summary>
    public static bool SetCursor(SodiumMouseCursor cursor)
    {
        return SodiumNative.SodiumSetMouseCursor(cursor) != 0;
    }

    /// <summary>Shows the mouse cursor.</summary>
    public static void ShowCursor()
    {
        SodiumNative.SodiumShowCursor();
    }

    /// <summary>Hides the mouse cursor.</summary>
    public static void HideCursor()
    {
        SodiumNative.SodiumHideCursor();
    }

    /// <summary>Returns true when the cursor is hidden.</summary>
    public static bool IsCursorHidden => SodiumNative.SodiumIsCursorHidden() != 0;

    /// <summary>Returns true when the cursor is inside the window.</summary>
    public static bool IsCursorOnScreen => SodiumNative.SodiumIsCursorOnScreen() != 0;

    /// <summary>Returns the monitor count.</summary>
    public static int MonitorCount => SodiumNative.SodiumGetMonitorCount();

    /// <summary>Returns the monitor that holds the window.</summary>
    public static int CurrentMonitor => SodiumNative.SodiumGetCurrentMonitor();

    /// <summary>Returns the bounds of a monitor in screen coordinates.</summary>
    public static SodiumRectangle GetMonitorBounds(int monitor)
    {
        return SodiumNative.SodiumGetMonitorBounds(monitor);
    }

    /// <summary>Returns the monitor name.</summary>
    public static string? GetMonitorName(int monitor)
    {
        return NativeText.FromUtf8(SodiumNative.SodiumGetMonitorName(monitor));
    }

    /// <summary>Returns the monitor refresh rate in hertz.</summary>
    public static int GetMonitorRefreshRate(int monitor)
    {
        return SodiumNative.SodiumGetMonitorRefreshRate(monitor);
    }

    /// <summary>Returns the monitor content scale.</summary>
    public static float GetMonitorScale(int monitor)
    {
        return SodiumNative.SodiumGetMonitorScale(monitor);
    }
}

/// <summary>Reads the last error and writes trace messages.</summary>
public static class Diagnostics
{
    /// <summary>Returns the last error text, or null when there is none.</summary>
    public static string? LastError => NativeText.FromUtf8(SodiumNative.SodiumGetLastError());

    /// <summary>Sets the minimum level that trace calls write.</summary>
    public static void SetLogLevel(SodiumLogLevel level)
    {
        SodiumNative.SodiumSetLogLevel(level);
    }

    /// <summary>Writes a plain message to stderr without formatting.</summary>
    public static void Log(SodiumLogLevel level, string message)
    {
        SodiumNative.SodiumTraceLogMessage(level, message);
    }
}
