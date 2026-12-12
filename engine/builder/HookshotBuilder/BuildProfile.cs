using System.Diagnostics;
using System.IO;
using System.Text.Json;

namespace HookshotBuilder;

// Optional settings for a local Windows checkout. The release installer continues to use its bundled tools.
sealed record BuildProfile(string Python, string LlvmMinGw, string Cpm, string OutputDirectory,
                           string StateDirectory, string TempDirectory, string[] ToolPaths)
{
    static readonly Lazy<BuildProfile?> Profile = new(Load);
    public static BuildProfile? Local => Profile.Value;

    static BuildProfile? Load()
    {
        var path = Path.Combine(AppContext.BaseDirectory, "kairos-build.json");
        if (!File.Exists(path)) return null;

        var profile = JsonSerializer.Deserialize<BuildProfile>(File.ReadAllText(path));
        if (profile == null || profile.ToolPaths == null || !new[] { profile.Python, profile.LlvmMinGw, profile.Cpm,
            profile.OutputDirectory, profile.StateDirectory, profile.TempDirectory }.Concat(profile.ToolPaths)
            .All(p => !string.IsNullOrWhiteSpace(p) && Path.IsPathFullyQualified(p)))
            throw new InvalidDataException($"Use absolute paths in {path}.");
        return profile;
    }

    public string? MissingTool()
    {
        var bin = Path.Combine(LlvmMinGw, "bin");
        return new[] { Python, Path.Combine(bin, "clang.exe"), Path.Combine(bin, "clang++.exe"), Path.Combine(bin, "ld.lld.exe") }
            .FirstOrDefault(executable => !File.Exists(executable));
    }

    public void Apply(ProcessStartInfo process)
    {
        var bin = Path.Combine(LlvmMinGw, "bin");
        if (MissingTool() is { } missing) throw new FileNotFoundException($"KAIROS build tool is missing at {missing}.");

        Directory.CreateDirectory(TempDirectory);
        process.Environment["HOOKSHOT_MINGW"] = LlvmMinGw;
        process.Environment["RX_CPM"] = Cpm;
        process.Environment["TEMP"] = TempDirectory;
        process.Environment["TMP"] = TempDirectory;
        process.Environment.TryGetValue("PATH", out var inheritedPath);
        process.Environment["PATH"] = string.Join(Path.PathSeparator, new[] { bin }.Concat(ToolPaths).Append(inheritedPath));

        // Build the checkout's Vulkan back end instead of inheriting an unrelated prebuilt or renderer-only mode.
        process.Environment.Remove("HOOKSHOT_VK_PREBUILT");
        process.Environment.Remove("RX_VK_ONLY");
        process.Environment.Remove("HOOKSHOT_MSVC");
    }
}
