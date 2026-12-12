// Copyright (C) 2026 Sacrappy

using System.Windows;
using System.IO;
using System.Text.Json;

namespace HookshotBuilder;

public partial class App : Application
{
    /// --cli <make_game.py's arguments>: the build without a window (HeadlessCli.cs), for RecompLauncher. No window is made
    protected override void OnStartup(StartupEventArgs e)
    {
        try { _ = BuildProfile.Local; }
        catch (Exception error) when (error is IOException or InvalidDataException or UnauthorizedAccessException or JsonException)
        {
            if (e.Args.Length > 0 && e.Args[0] == "--cli") Console.Error.WriteLine(error.Message);
            else MessageBox.Show(error.Message, "KAIROS build profile", MessageBoxButton.OK, MessageBoxImage.Error);
            Shutdown(2);
            return;
        }
        if (e.Args.Length > 0 && e.Args[0] == "--cli")
        {
            Environment.Exit(HeadlessCli.Run(e.Args[1..]));
            return;
        }
        base.OnStartup(e);
    }
}
