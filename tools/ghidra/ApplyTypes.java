// Loads the types and signatures of pc_types.json (made by tools/check_types.py) and gives the signatures to the named functions.
// It first takes back everything an earlier run gave, so it can be run again. Argument: pc_types.json.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.SourceType;
import com.google.gson.*;
import java.nio.file.*;
import java.util.*;
public class ApplyTypes extends GhidraScript {
  static final CategoryPath CAT = new CategoryPath("/sh4");
  Map<String, DataType> made = new HashMap<>(); DataTypeManager dm;
  DataType basic(String n) {
    switch (n) {
      case "char": return CharDataType.dataType; case "signed char": return SignedCharDataType.dataType; case "unsigned char": return UnsignedCharDataType.dataType;
      case "short": return ShortDataType.dataType; case "unsigned short": return UnsignedShortDataType.dataType; case "int": return IntegerDataType.dataType;
      case "unsigned int": return UnsignedIntegerDataType.dataType; case "__int64": return LongLongDataType.dataType; case "unsigned __int64": return UnsignedLongLongDataType.dataType;
      case "float": return FloatDataType.dataType; case "double": return DoubleDataType.dataType; case "void": return VoidDataType.dataType; case "u128": return made.get("u128"); }
    throw new RuntimeException("unknown basic type " + n);
  }
  DataType type(JsonArray t) {
    String k = t.get(0).getAsString();
    if (k.equals("f")) return basic(t.get(1).getAsString());
    if (k.equals("t")) { DataType d = made.get(t.get(1).getAsString()); if (d == null) throw new RuntimeException("missing " + t); return d; }
    if (k.equals("p")) return new PointerDataType(type(t.get(1).getAsJsonArray()), 4, dm);
    if (k.equals("a")) { DataType e = type(t.get(2).getAsJsonArray()); int n = t.get(1).getAsInt(); return new ArrayDataType(e, n, e.getLength(), dm); }
    DataType have = made.get(t.get(3).getAsString()); if (have != null) return have;
    FunctionDefinitionDataType f = new FunctionDefinitionDataType(CAT, t.get(3).getAsString(), dm);
    f.setReturnType(type(t.get(1).getAsJsonArray())); List<ParameterDefinition> ps = new ArrayList<>(); int i = 0;
    for (JsonElement p : t.get(2).getAsJsonArray()) ps.add(new ParameterDefinitionImpl("p" + (++i), type(p.getAsJsonArray()), null));
    f.setArguments(ps.toArray(new ParameterDefinition[0])); DataType r = dm.resolve(f, DataTypeConflictHandler.REPLACE_HANDLER); made.put(t.get(3).getAsString(), r); return r;
  }
  public void run() throws Exception {
    dm = currentProgram.getDataTypeManager(); JsonObject J = JsonParser.parseString(Files.readString(Paths.get(getScriptArgs()[0]))).getAsJsonObject();
    int back = 0;
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) for (Variable v : f.getLocalVariables()) if (v.getSource() == SourceType.USER_DEFINED) f.removeVariable(v);   // given by FixPointers.java
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) if (f.getSignatureSource() == SourceType.USER_DEFINED) {
      f.updateFunction("unknown", new ReturnParameterImpl(DataType.DEFAULT, currentProgram), new ArrayList<>(), Function.FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.DEFAULT);
      f.setSignatureSource(SourceType.DEFAULT); back++; }
    Category old = dm.getCategory(CAT); if (old != null) dm.getRootCategory().removeCategory("sh4", monitor);
    StructureDataType q = new StructureDataType(CAT, "u128", 0, dm); q.add(new ArrayDataType(UnsignedIntegerDataType.dataType, 4, 4), "w", null); made.put("u128", dm.resolve(q, null));
    JsonObject T = J.getAsJsonObject("types"); JsonArray order = J.getAsJsonArray("order");
    for (JsonElement e : order) { String n = e.getAsString(); JsonObject x = T.getAsJsonObject(n); String k = x.get("kind").getAsString(); int z = x.get("size").getAsInt(); DataType d;
      if (k.equals("enum")) { EnumDataType en = new EnumDataType(CAT, n, 4, dm); for (JsonElement v : x.getAsJsonArray("values")) en.add(v.getAsJsonArray().get(0).getAsString(), v.getAsJsonArray().get(1).getAsInt()); d = en; }
      else if (k.equals("union")) d = new UnionDataType(CAT, n, dm); else d = new StructureDataType(CAT, n, z, dm);
      made.put(n, dm.resolve(d, DataTypeConflictHandler.REPLACE_HANDLER)); }
    int bad = 0;
    for (JsonElement e : order) { String n = e.getAsString(); JsonObject x = T.getAsJsonObject(n); if (x.get("kind").getAsString().equals("enum")) continue; Composite c = (Composite) made.get(n);
      for (JsonElement me : x.getAsJsonArray("members")) { JsonArray m = me.getAsJsonArray(); DataType t = type(m.get(2).getAsJsonArray()); String nm = m.get(1).getAsString();
        if (c instanceof Union) c.add(t, nm, null); else if (t.isZeroLength() || t.getLength() <= 0 && t instanceof Array) { ((Structure) c).insertAtOffset(m.get(0).getAsInt(), t, 0, nm, null); } else ((Structure) c).replaceAtOffset(m.get(0).getAsInt(), t, t.getLength(), nm, null); }
      int z = x.get("size").getAsInt(); if (!(c instanceof Union) && z > 0 && c.getLength() != z) { bad++; println("SIZE " + n + " " + c.getLength() + " wanted " + z); } }
    int n = 0, miss = 0;
    for (JsonElement e : J.getAsJsonArray("functions")) { JsonObject x = e.getAsJsonObject(); Function f = getFunctionAt(toAddr(x.get("address").getAsString())); if (f == null) { miss++; continue; }
      List<Variable> ps = new ArrayList<>(); Set<String> used = new HashSet<>(); int i = 0;
      for (JsonElement p : x.getAsJsonArray("params")) { JsonArray a = p.getAsJsonArray(); String nm = a.get(0).getAsString(); i++; if (!used.add(nm)) nm = nm + "_" + i; ps.add(new ParameterImpl(nm, type(a.get(1).getAsJsonArray()), currentProgram)); }
      f.updateFunction("__cdecl", new ReturnParameterImpl(type(x.getAsJsonArray("ret")), currentProgram), ps, Function.FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.USER_DEFINED); n++; }
    println("TYPES " + made.size() + " wrong size " + bad + " signatures " + n + " no such function " + miss + " taken back " + back);
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
