using System;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Windows.Forms;

class Launcher {
    [STAThread]
    static int Main() {
        string dir = Path.Combine(Path.GetTempPath(), "CubeThai-" + Guid.NewGuid().ToString("N"));
        try {
            using (var stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("package"))
            using (var zip = new ZipArchive(stream)) zip.ExtractToDirectory(dir);
            string shell = Path.Combine(Environment.SystemDirectory, @"WindowsPowerShell\v1.0\powershell.exe");
            var start = new ProcessStartInfo(shell, "-NoProfile -STA -ExecutionPolicy Bypass -File \"" + Path.Combine(dir, "ThaiSetup.ps1") + "\"");
            start.UseShellExecute = false;
            start.CreateNoWindow = true;
            start.RedirectStandardError = true;
            using (var p = Process.Start(start)) {
                string error = p.StandardError.ReadToEnd();
                p.WaitForExit();
                if (p.ExitCode != 0) throw new Exception(error);
            }
            return 0;
        } catch(Exception e) {
            MessageBox.Show("เปิดตัวติดตั้งไม่ได้ กรุณาลองดาวน์โหลดใหม่\n" + e.Message, "Cube World ภาษาไทย", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 1;
        } finally {
            try { if (Directory.Exists(dir)) Directory.Delete(dir, true); } catch (IOException) {} catch (UnauthorizedAccessException) {}
        }
    }
}
