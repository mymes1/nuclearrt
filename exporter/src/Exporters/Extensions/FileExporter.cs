using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the File object (kcfile). It performs filesystem operations and
/// reports the outcome through its conditions.
/// </summary>
public class FileExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "kcfl";
	public override string ExtensionName => "File";
	public override string CppClassName => "FileExtension";

	// The object has no creation data.
	public override string ExportExtension(byte[] extensionData) => CreateExtension("");

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		switch (conditionNum)
		{
			case 0: // Does the file exist?
				result.AppendLine($"{ifStatement} {instance}->FileExists({EvaluateExpression(eventBase, 0)}.GetStringValue())) goto {nextLabel};");
				break;
			case 1: // Does the directory exist?
				result.AppendLine($"{ifStatement} {instance}->DirectoryExists({EvaluateExpression(eventBase, 0)}.GetStringValue())) goto {nextLabel};");
				break;
			default:
				result.AppendLine($"// File condition {conditionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	#endregion

	#region Actions

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		StringBuilder result = new();
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		switch (actionNum)
		{
			case 0: // Delete the file
				result.AppendLine($"{instance}->DeleteFile({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 1: // Create the directory
				result.AppendLine($"{instance}->CreateDirectory({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			default:
				result.AppendLine($"// File action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	#endregion
}
