using System;
using System.Diagnostics;
using System.IO;
using System.Windows.Forms;

internal static class PlayLatestGame
{
    private static readonly Version MinimumRuntime = new Version(14, 44);
    private const string LatestPackage = @"Distribution\Latest Game\Windows";
    private const string MicrosoftDownload = "https://aka.ms/vc14/vc_redist.x64.exe";

    internal static bool HasGameRuntime(string directory)
    {
        foreach (string name in new[] { "vcruntime140.dll", "vcruntime140_1.dll", "msvcp140.dll" })
        {
            string path = Path.Combine(directory, name);
            if (!File.Exists(path))
                return false;

            FileVersionInfo version = FileVersionInfo.GetVersionInfo(path);
            if (new Version(version.FileMajorPart, version.FileMinorPart) < MinimumRuntime)
                return false;
        }
        return true;
    }

    [STAThread]
    private static void Main()
    {
        string root = AppDomain.CurrentDomain.BaseDirectory;
        bool packaged = Directory.Exists(Path.Combine(root, @"DarkCloudRebirth\Binaries\Win64"));
        string gameFolder = packaged ? root : Path.Combine(root, LatestPackage);
        string game = Path.Combine(gameFolder, "DarkCloudRebirth.exe");
        try
        {
            if (!File.Exists(game))
                throw new FileNotFoundException("The Windows game files are missing. Extract the full package and keep its folders together.", game);

            if (!HasGameRuntime(Environment.SystemDirectory))
            {
                string setup = Path.Combine(root, "vc_redist.x64.exe");
                if (!File.Exists(setup))
                    setup = Path.Combine(gameFolder, "vc_redist.x64.exe");

                bool bundled = File.Exists(setup);
                string action = bundled ? "Open the included Microsoft installer now?" : "Open Microsoft's official installer download now?";
                if (MessageBox.Show(
                    "This game needs the Microsoft Visual C++ v14 Redistributable (x64).\n\n" +
                    "Install or repair it, restart Windows if asked, then open the game again.\n\n" + action,
                    "Dark Cloud Rebirth - Setup required", MessageBoxButtons.YesNo, MessageBoxIcon.Information) == DialogResult.Yes)
                    Process.Start(new ProcessStartInfo(bundled ? setup : MicrosoftDownload) { UseShellExecute = true });
                return;
            }

            Process.Start(new ProcessStartInfo(game) { WorkingDirectory = gameFolder, UseShellExecute = true });
        }
        catch (Exception error)
        {
            MessageBox.Show(error.Message + Environment.NewLine + game, "Dark Cloud Rebirth",
                MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }
}

