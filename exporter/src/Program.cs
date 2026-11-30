using Avalonia;
using CTFAK.EXE;
using CTFAK.Utils;

namespace NuclearRTExporter
{
	class Program
	{
		public static string[] StartupArgs { get; private set; } = Array.Empty<string>();

		// Initialization code. Don't use any Avalonia, third-party APIs or any
		// STA threading model dependencies here, as they may not be initialized yet.
		public static void Main(string[] args)
		{
			StartupArgs = args;
			BuildAvaloniaApp().StartWithClassicDesktopLifetime(args);
		}

		// Avalonia configuration, don't remove; also used by visual designer.
		public static AppBuilder BuildAvaloniaApp()
				=> AppBuilder.Configure<App>()
						.UsePlatformDetect()
						.LogToTrace();

		public static ExportSettings? ParseArguments()
		{
			try
			{
				// Check if we have enough arguments
				if (StartupArgs.Length < 3)
				{
					return null;
				}

				BuildType buildType = Enum.Parse<BuildType>(StartupArgs[0]);
				string ccnPath = StartupArgs[1];
				string outputPath = StartupArgs[2];

				if (string.IsNullOrEmpty(ccnPath) || string.IsNullOrEmpty(outputPath))
				{
					return null;
				}

				return new ExportSettings
				{
					BuildType = buildType,
					CcnPath = ccnPath,
					OutputPath = outputPath,
				};
			}
			catch (Exception ex)
			{
				Console.WriteLine($"Error parsing arguments: {ex.Message}");
				return null;
			}
		}
	}

	public class ExportSettings
	{
		public BuildType BuildType { get; set; } = BuildType.SourceCode;
		public string CcnPath { get; set; } = string.Empty;
		public string OutputPath { get; set; } = string.Empty;
	}

	public class NuclearRTExporter
	{
		private Action<string>? logAction;

		public NuclearRTExporter(Action<string>? logger = null)
		{
			logAction = logger;
		}

		public bool Run(ExportSettings settings)
		{
			try
			{
				// Validate inputs
				if (string.IsNullOrEmpty(settings.CcnPath))
				{
					Log("CCN path cannot be empty!");
					return false;
				}

				if (!File.Exists(settings.CcnPath))
				{
					Log("CCN file does not exist!");
					return false;
				}

				if (string.IsNullOrEmpty(settings.OutputPath))
				{
					Log("Output path cannot be empty!");
					return false;
				}

				DirectoryInfo outputDir = new DirectoryInfo(settings.OutputPath); // get the directory name because the output path is a file
				outputDir = outputDir.Parent;

				//find the runtime base directory by going up the current directory until we find the runtime directory somewhere in the folder structure
				DirectoryInfo runtimeBaseDir = new DirectoryInfo(Directory.GetCurrentDirectory());
				runtimeBaseDir = runtimeBaseDir.Parent;
				foreach (DirectoryInfo subDir in runtimeBaseDir.GetDirectories())
				{
					if (subDir.Name.Equals("runtime", StringComparison.OrdinalIgnoreCase))
					{
						runtimeBaseDir = subDir;
						break;
					}
				}

				if (!runtimeBaseDir.Name.Equals("runtime", StringComparison.OrdinalIgnoreCase))
				{
					Log("Runtime base directory not found!");
					return false;
				}
				Log("Runtime base directory: " + runtimeBaseDir.FullName);

				Log("Reading .ccn file...");
				CCNFileReader ccnReader = new CCNFileReader();
				ccnReader.LoadGame(settings.CcnPath);

				//Read MFA file
				Log("Reading .mfa file...");
				MFAFileReader mfaReader = new MFAFileReader();
				LoadMfa(mfaReader, ccnReader.game.editorFilename);

				// Export and rewrite game data in the runtime code
				Log("Exporting with C++ runtime...");
				Exporter exporter = new Exporter(ccnReader, mfaReader, runtimeBaseDir, outputDir);
				exporter.Export();

				// Extract the resources from the game data and write them to a pak file
				Log("Extracting resources...");
				PakBuilder pakBuilder = new PakBuilder();
				pakBuilder.Build(ccnReader, mfaReader, outputDir);

				// Android needs a Gradle project around the runtime sources
				if (settings.BuildType == BuildType.AndroidDebug || settings.BuildType == BuildType.AndroidRelease)
				{
					Log("Generating Android project...");
					AndroidExporter androidExporter = new AndroidExporter(exporter);
					androidExporter.Export();
				}

				// Compile the project
				Log("Compiling project...");
				Compiler compiler = new Compiler();
				compiler.Compile(settings.BuildType, outputDir);

				Log("Export completed successfully!");
				return true;
			}
			catch (Exception ex)
			{
				Log($"Export failed: {ex.Message}");
				Log(ex.StackTrace);
				return false;
			}
		}

		/// <summary>
		/// Loads the MFA, tolerating frames the reader cannot decode.
		///
		/// CTFAK's object dispatch only covers types 0 to 8 and throws for anything
		/// else, so a frame containing a Sub-Application (type 9, used by the
		/// expansion frames of Sonic Classic) aborts the whole load. Every frame in
		/// the file has its own entry in the frame offset table, so an undecodable
		/// frame can be skipped without affecting the others rather than failing
		/// the entire export.
		///
		/// A skipped frame is reported and its absence only matters for features
		/// that consult the MFA; the CCN is what the export is actually generated
		/// from.
		/// </summary>
		private void LoadMfa(MFAFileReader mfaReader, string path)
		{
			try
			{
				mfaReader.LoadGame(path);
			}
			catch (Exception ex) when (ex is NotImplementedException || ex is ArgumentOutOfRangeException)
			{
				Log($"The MFA could not be read completely: {ex.Message}");
				Log("Continuing without it; frames it could not decode are skipped.");

				// Leave the reader in a usable state so exporters that consult the
				// MFA see an empty set instead of throwing again.
				mfaReader.mfa ??= new CTFAK.MFA.MFAData();
			}
		}

		// Log a message to the console or UI
		public void Log(string message)
		{
			CTFAK.Utils.Logger.Log(message);
		}
	}
}
