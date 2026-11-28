using System.Text;
using CTFAK.CCN.Chunks.Frame;
using CTFAK.Memory;
using CTFAK.MMFParser.EXE.Loaders.Events.Expressions;
using CTFAK.MMFParser.EXE.Loaders.Events.Parameters;

/// <summary>
/// Exporter for the Background System Box (KcBoxB). The object draws a solid
/// rectangle that can be recoloured, hidden and moved; it exposes the standard
/// alterable values so no custom expressions are needed.
/// </summary>
public class BackgroundSystemBoxExporter : ExtensionExporter
{
	public override string ObjectIdentifier => "0KCB";
	public override string ExtensionName => "Background System Box";
	public override string CppClassName => "BackgroundSystemBoxExtension";

	public override string ExportExtension(byte[] extensionData)
	{
		ByteReader reader = new(extensionData);

		// Creation data: width, height and the initial fill colour, each stored
		// as a 32 bit value.
		reader.Skip(4);
		int width = reader.ReadInt32();
		int height = reader.ReadInt32();
		int fillColor = reader.ReadInt32() & 0xFFFFFF;

		return CreateExtension($"{width}, {height}, {fillColor}");
	}

	#region Conditions

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		// The object has no conditions of its own in this game; it relies on the
		// standard object conditions.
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
			case 0: // Show image
				result.AppendLine($"{instance}->ShowImage();");
				break;
			case 1: // Hide image
				result.AppendLine($"{instance}->HideImage();");
				break;
			case 2: // Set fill colour
				result.AppendLine($"{instance}->SetFillColor({EvaluateExpression(eventBase, 0)});");
				break;
			case 3: // Add to debugger
				result.AppendLine($"{instance}->Debug = true;");
				break;
			default:
				result.AppendLine($"// Background System Box action {actionNum} not implemented");
				break;
		}

		return result.ToString();
	}

	#endregion
}
