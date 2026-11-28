using CTFAK.Memory;
using CTFAK.CCN.Chunks.Frame;
using System.Text;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the Clickteam Array object (KcArray). Covers every condition,
/// action and expression the extension exposes.
/// </summary>
public class ArrayExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "0RRA";
	public override string ExtensionName => "KcArray";
	public override string CppClassName => "ArrayExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		ByteReader reader = new ByteReader(extensionData);

		int dimensionX = reader.ReadInt32();
		int dimensionY = reader.ReadInt32();
		int dimensionZ = reader.ReadInt32();
		int flags = reader.ReadInt32();

		return CreateExtension($"{dimensionX}, {dimensionY}, {dimensionZ}, {flags}");
	}

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		StringBuilder result = new();
		string instance = GetExtensionInstance(eventBase.ObjectInfo, eventBase.ObjectType);

		switch (conditionNum)
		{
			case 0: // Is the index to the X dimension at end?
				result.AppendLine($"{ifStatement} {instance}->Data->IsXAtEnd()) goto {nextLabel};");
				break;
			case 1: // Is the index to the Y dimension at end?
				result.AppendLine($"{ifStatement} {instance}->Data->IsYAtEnd()) goto {nextLabel};");
				break;
			case 2: // Is the index to the Z dimension at end?
				result.AppendLine($"{ifStatement} {instance}->Data->IsZAtEnd()) goto {nextLabel};");
				break;
			default:
				result.AppendLine($"// Array condition {conditionNum} not implemented");
				result.AppendLine($"goto {nextLabel};");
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
			case 0: // Set X index
				result.AppendLine($"{instance}->Data->SetIndexA({EvaluateExpression(eventBase, 0)});");
				break;
			case 1: // Set Y index
				result.AppendLine($"{instance}->Data->SetIndexB({EvaluateExpression(eventBase, 0)});");
				break;
			case 2: // Set Z index
				result.AppendLine($"{instance}->Data->SetIndexC({EvaluateExpression(eventBase, 0)});");
				break;
			case 3: // Add to X index
				result.AppendLine($"{instance}->Data->AddIndexA({EvaluateExpression(eventBase, 0)});");
				break;
			case 4: // Add to Y index
				result.AppendLine($"{instance}->Data->AddIndexB({EvaluateExpression(eventBase, 0)});");
				break;
			case 5: // Add to Z index
				result.AppendLine($"{instance}->Data->AddIndexC({EvaluateExpression(eventBase, 0)});");
				break;
			case 6: // Write value at the current index
			case 7: // Write string at the current index
				result.AppendLine($"{instance}->Data->WriteValueAtIndex({EvaluateExpression(eventBase, 0)});");
				break;
			case 8: // Clear
				result.AppendLine($"{instance}->Data->Clear();");
				break;
			case 9: // Load from file
				result.AppendLine($"{instance}->Data->Load({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 10: // Load from file, into the selected instance
				result.AppendLine($"for (ObjectIterator it(GetSelector(({eventBase.ObjectInfo}), ({eventBase.ObjectType}))); !it.end(); ++it) {{ auto instance = *it; ((ArrayExtension*)instance)->Data->Load({EvaluateExpression(eventBase, 0)}.GetStringValue()); }}");
				break;
			case 11: // Save to file
				result.AppendLine($"{instance}->Data->Save({EvaluateExpression(eventBase, 0)}.GetStringValue());");
				break;
			case 12: // Save to file, from the selected instance
				result.AppendLine($"for (ObjectIterator it(GetSelector(({eventBase.ObjectInfo}), ({eventBase.ObjectType}))); !it.end(); ++it) {{ auto instance = *it; ((ArrayExtension*)instance)->Data->Save({EvaluateExpression(eventBase, 0)}.GetStringValue()); }}");
				break;
			case 13: // Write value at X
			case 16: // Write string at X
				result.AppendLine($"{instance}->Data->WriteX({EvaluateExpression(eventBase, 1)}, {EvaluateExpression(eventBase, 0)});");
				break;
			case 14: // Write value at XY
			case 17: // Write string at XY
				result.AppendLine($"{instance}->Data->WriteXY({EvaluateExpression(eventBase, 1)}, {EvaluateExpression(eventBase, 2)}, {EvaluateExpression(eventBase, 0)});");
				break;
			case 15: // Write value at XYZ
			case 18: // Write string at XYZ
				result.AppendLine($"{instance}->Data->WriteXYZ({EvaluateExpression(eventBase, 1)}, {EvaluateExpression(eventBase, 2)}, {EvaluateExpression(eventBase, 3)}, {EvaluateExpression(eventBase, 0)});");
				break;
			default:
				result.AppendLine($"// Array action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	#endregion

	#region Expressions

	public override string ExportExpression(Expression expression, EventBase eventBase = null)
	{
		string instance = GetExtensionInstance(expression.ObjectInfo, expression.ObjectType);

		return expression.Num switch
		{
			0 => $"{instance}->Data->GetXIndex()",                    // X index
			1 => $"{instance}->Data->GetYIndex()",                    // Y index
			2 => $"{instance}->Data->GetZIndex()",                    // Z index
			3 => $"{instance}->Data->GetValueAtIndex()",              // Value at the current index
			4 => $"{instance}->Data->GetValueAtIndex().GetStringValue()", // String at the current index
			5 => $"{instance}->Data->GetValueAtX(",                   // Value at X
			6 => $"{instance}->Data->GetValueAtXY(",                  // Value at XY
			7 => $"{instance}->Data->GetValueAtXYZ(",                 // Value at XYZ
			8 => $"{instance}->Data->GetValueAtX(",                   // String at X
			9 => $"{instance}->Data->GetValueAtXY(",                  // String at XY
			10 => $"{instance}->Data->GetValueAtXYZ(",                // String at XYZ
			11 => $"{instance}->Data->GetXDimension()",               // X dimension
			12 => $"{instance}->Data->GetYDimension()",               // Y dimension
			13 => $"{instance}->Data->GetZDimension()",               // Z dimension
			_ => $"0 /* Array expression {expression.Num} not implemented */",
		};
	}

	#endregion
}
