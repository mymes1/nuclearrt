using CTFAK.CCN.Chunks.Frame;

/// <summary>
/// Base exporter for extensions whose objects appear in a game but are never
/// driven by events. The object has to be created with the right runtime class
/// so counts, selection and collision pick up the right instances; there is
/// nothing to translate for actions, conditions or expressions.
/// </summary>
public abstract class PassiveExporter : ExtensionExporter
{
	// Passive objects carry no creation data.
	public override string ExportExtension(byte[] extensionData) => CreateExtension("");

	public override string ExportCondition(EventBase eventBase, int conditionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, string ifStatement = "if (", bool isGlobal = false)
	{
		return $"// {ExtensionName} has no conditions in this game";
	}

	public override string ExportAction(EventBase eventBase, int actionNum, ref string nextLabel, ref int orIndex, Dictionary<string, object>? parameters = null, bool isGlobal = false)
	{
		return $"// {ExtensionName} has no actions in this game";
	}

	public override string ExportExpression(CTFAK.MMFParser.EXE.Loaders.Events.Expressions.Expression expression, EventBase? eventBase = null)
	{
		return $"0 /* {ExtensionName} has no expressions in this game */";
	}
}

/// <summary>Exporter for the Cypher Object.</summary>
public class CypherObjectExporter : PassiveExporter
{
	public override string ObjectIdentifier => "cyph";
	public override string ExtensionName => "Cypher Object";
	public override string CppClassName => "CypherObjectExtension";
}

/// <summary>Exporter for the MooClick online multiplayer object.</summary>
public class MooClickExporter : PassiveExporter
{
	public override string ObjectIdentifier => "mooc";
	public override string ExtensionName => "MooClick";
	public override string CppClassName => "MooClickExtension";
}

/// <summary>Exporter for the String Parser object.</summary>
public class StringParserExporter : PassiveExporter
{
	public override string ObjectIdentifier => "pars";
	public override string ExtensionName => "String Parser";
	public override string CppClassName => "StringParserExtension";
}
