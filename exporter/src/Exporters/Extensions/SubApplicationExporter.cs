using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the built in Sub-Application object.
///
/// A sub-application hosts another Fusion application inside a frame. The game
/// only ever uses it to load its level expansions:
///
///   Sub-Application : Set application Appdrive$ + Appdir$ + "LevelExpansion.ccn"
///   Sub-Application : Resume application
///
/// and it destroys them again when the file is not there. There are no
/// conditions and no expressions on these objects anywhere in the game.
///
/// Running a Fusion application out of a separate file is not something the
/// runtime does, so the object is modelled: it remembers the path it was pointed
/// at, tests that file the same way the File object does, and only reports
/// itself as running when the file is present. The game's own "NOT File: ...
/// exists" branches then destroy these objects and fall back to the level
/// select, which is the behaviour that matters.
/// </summary>
public class SubApplicationExporter : ExtensionExporter
{
	// CCN stores this identifier for built in sub-applications. It is a system
	// object rather than an extension, so the name lookup never reaches here and
	// the identifier is the only key that matches.
	public override string ObjectIdentifier => "CCA ";
	public override string ExtensionName => "Sub-Application";
	public override string CppClassName => "SubApplicationExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		// The object geometry lives in ObjectCommon.SubApplication, not in the
		// extension data, so there is nothing to read here. Constructor
		// arguments come from SubApplicationArguments below instead.
		return CreateExtension("");
	}

	/// <summary>
	/// Builds the extra constructor arguments for a sub-application object:
	/// width, height and the frame it starts on.
	///
	/// The geometry comes from ObjectCommon.SubApplication, which is the CCN's
	/// representation of this object. The MFA cannot supply it: CTFAK never builds
	/// an MFASubApplication (its object dispatch throws before reaching the type),
	/// so there is no decoded copy to prefer.
	/// </summary>
	public static string SubApplicationArguments(CTFAK.CCN.Chunks.Objects.ObjectInfo objectInfo)
	{
		if (objectInfo.properties is CTFAK.CCN.Chunks.Objects.ObjectCommon common &&
			common.SubApplication != null)
		{
			var sub = common.SubApplication;

			// This layout is CTFAK's reading of the CCN side and has not been
			// verified against a real file the way the MFA layout was, so the
			// values are clamped. They only describe the rectangle the object would
			// occupy; the runtime draws nothing there, so a clamped value costs
			// nothing while a wild one would produce a nonsense instance size.
			int width = ClampDimension(sub.odCx);
			int height = ClampDimension(sub.odCy);
			return $"{width}, {height}, {Math.Max(0, (int)sub.odNStartFrame)}";
		}

		return "0, 0, 0";
	}

	// Frames in this engine are comfortably under 16384 in each direction.
	private static int ClampDimension(int value) => Math.Clamp(value, 0, 16384);

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		// The game does not test sub-applications.
		return string.Empty;
	}

	#endregion

	#region Actions

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		StringBuilder result = new();
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		switch (actionNum)
		{
			case 0: // Set application <path>
				result.AppendLine($"{instance}->SetApplication({EvaluateExpression(eventBase, 0)});");
				break;
			case 1: // Resume application
				result.AppendLine($"{instance}->ResumeApplication();");
				break;
			case 3: // Stop application
				result.AppendLine($"{instance}->StopApplication();");
				break;
			case 24: // Destroy
				result.AppendLine($"{instance}->Destroy();");
				break;
			default:
				result.AppendLine($"// Sub-Application action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	#endregion
}
