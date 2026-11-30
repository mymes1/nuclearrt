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
	/// The MFA is preferred because its layout for these objects is verified
	/// against the real game; the CCN copy is used as a fall back.
	/// </summary>
	public static string SubApplicationArguments(CTFAK.CCN.Chunks.Objects.ObjectInfo objectInfo)
	{
		var fromMfa = FromMfa(objectInfo.name);
		if (fromMfa != null)
			return $"{fromMfa.Value.width}, {fromMfa.Value.height}, {fromMfa.Value.startFrame}";

		if (objectInfo.properties is CTFAK.CCN.Chunks.Objects.ObjectCommon common &&
			common.SubApplication != null)
		{
			var sub = common.SubApplication;
			return $"{Math.Max(0, sub.odCx)}, {Math.Max(0, sub.odCy)}, {sub.odNStartFrame}";
		}

		return "0, 0, 0";
	}

	private static (int width, int height, int startFrame)? FromMfa(string objectName)
	{
		try
		{
			var mfa = Exporter.Instance?.MfaData;
			if (mfa?.Frames == null)
				return null;

			// Frames is only filled when the MFA could be read; when it could not
			// (an undecodable object anywhere in the file), the CCN copy is used.

			foreach (var frame in mfa.Frames)
			{
				foreach (var obj in frame.Items)
				{
					if (obj.ObjectType != 9 || obj.Name != objectName)
						continue;

					if (obj.Loader is CTFAK.Core.MFA.MFAObjectLoaders.MFASubApplication sub)
						return (Math.Max(0, sub.width), Math.Max(0, sub.height), sub.startFrame);
				}
			}
		}
		catch
		{
			// A frame that failed to load should not stop the export; the CCN copy
			// is still there.
		}

		return null;
	}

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
