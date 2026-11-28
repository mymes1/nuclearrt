using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.Memory;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the Store X object: a fixed size integer array that can be saved
/// to and loaded from an INI file.
/// </summary>
public class StoreXExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "strx";
	public override string ExtensionName => "Store X";
	public override string CppClassName => "StoreXExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		ByteReader reader = new(extensionData);

		// Creation data holds the number of integer slots.
		reader.Skip(4);
		int count = reader.ReadInt32();

		return CreateExtension($"{count}");
	}

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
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
			case 0: // Set integer number
				result.AppendLine($"{instance}->SetNumber({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)});");
				break;
			case 1: // Clear array of integers
				result.AppendLine($"{instance}->Clear();");
				break;
			case 2: // Save all to file
				result.AppendLine($"{instance}->SaveAll({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 3: // Load all from file
				result.AppendLine($"{instance}->LoadAll({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			default:
				result.AppendLine($"// Store X action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	#endregion

	#region Expressions

	public override string ExportExpression(Expression expression, EventBase? eventBase = null)
	{
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		return expression.Num switch
		{
			0 => $"{instance}->GetNumber({EvaluateExpression(eventBase, 0)})",
			_ => $"0 /* Store X expression {expression.Num} not implemented */",
		};
	}

	#endregion
}
