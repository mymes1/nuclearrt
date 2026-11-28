using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.Memory;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the Viewport object. The viewport shows a region of the frame and
/// can be resized, pointed at a source region and mirrored.
/// </summary>
public class ViewportExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "vwpt";
	public override string ExtensionName => "Viewport";
	public override string CppClassName => "ViewportExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		ByteReader reader = new(extensionData);

		reader.Skip(4);
		int width = reader.ReadInt32();
		int height = reader.ReadInt32();

		return CreateExtension($"{width}, {height}");
	}

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		// The viewport only responds to actions in this game.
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
			case 0: // Destroy
				result.AppendLine($"{instance}->Destroy();");
				break;
			case 1: // Set width
				result.AppendLine($"{instance}->SetWidth({EvaluateExpression(eventBase, 0)});");
				break;
			case 2: // Set height
				result.AppendLine($"{instance}->SetHeight({EvaluateExpression(eventBase, 0)});");
				break;
			case 3: // Set source region
				result.AppendLine($"{instance}->SetSourceRegion({EvaluateExpression(eventBase, 0)}, {EvaluateExpression(eventBase, 1)}, {EvaluateExpression(eventBase, 2)}, {EvaluateExpression(eventBase, 3)});");
				break;
			case 4: // Horizontal flip on
				result.AppendLine($"{instance}->SetHorizontalFlip(1);");
				break;
			case 5: // Horizontal flip off
				result.AppendLine($"{instance}->SetHorizontalFlip(0);");
				break;
			case 6: // Bring to front
				result.AppendLine($"{instance}->BringToFront();");
				break;
			default:
				result.AppendLine($"// Viewport action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	#endregion
}
