using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the Zip Object. The game opens an archive, adds files, closes it
/// and extracts archives it has written.
/// </summary>
public class ZipExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "zip ";
	public override string ExtensionName => "Zip Object";
	public override string CppClassName => "ZipExtension";

	public override string ExportExtension(byte[] extensionData) => CreateExtension("");

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		// The game only issues actions on this object.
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
			case 0: // Open Zip
				result.AppendLine($"{instance}->OpenZip({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 1: // Add File
				result.AppendLine($"{instance}->AddFile({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 2: // Close Zip
				result.AppendLine($"{instance}->CloseZip();");
				break;
			case 3: // Unzip To
				result.AppendLine($"{instance}->UnzipTo({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 4: // Set Password
				result.AppendLine($"{instance}->SetPassword({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			default:
				result.AppendLine($"// Zip action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	#endregion
}
