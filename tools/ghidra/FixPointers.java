// For the variables listed in untype.tsv (tools/past_end.py): their object is bigger than the structure Ghidra took it for, so they
// become void * and Ghidra prints plain offsets instead of wrong field names. Run after ApplyTypes.java. Argument: untype.tsv.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;
import java.nio.file.*;
import java.util.*;
public class FixPointers extends GhidraScript {
  public void run() throws Exception {
    Map<String, Set<String>> want = new TreeMap<>(); int done = 0, not = 0;
    for (String l : Files.readAllLines(Paths.get(getScriptArgs()[0]))) { String[] p = l.split("\t"); want.computeIfAbsent(p[0], k -> new TreeSet<>()).add(p[1]); }
    DataType vp = new PointerDataType(VoidDataType.dataType, 4, currentProgram.getDataTypeManager());
    DecompInterface d = new DecompInterface(); d.openProgram(currentProgram);
    for (String a : want.keySet()) { Function f = getFunctionAt(toAddr(a)); Set<String> todo = new TreeSet<>(want.get(a));
      if (f.getSignatureSource() == SourceType.USER_DEFINED) for (Parameter p : f.getParameters()) if (todo.remove(p.getName())) { p.setDataType(vp, SourceType.USER_DEFINED); done++; }
      for (String v : todo) { HighFunction h = d.decompileFunction(f, 60, monitor).getHighFunction(); HighSymbol s = null; if (h == null) { not++; continue; }
        for (Iterator<HighSymbol> it = h.getLocalSymbolMap().getSymbols(); it.hasNext();) { HighSymbol x = it.next(); if (x.getName().equals(v)) s = x; }
        if (s == null) { not++; println("NOT FOUND " + a + " " + v); continue; }
        try { if (s.isParameter() && f.getSignatureSource() != SourceType.USER_DEFINED) { HighFunctionDBUtil.commitParamsToDatabase(h, true, HighFunctionDBUtil.ReturnCommitOption.NO_COMMIT, SourceType.USER_DEFINED); 
            for (Parameter p : f.getParameters()) if (p.getName().equals(v)) p.setDataType(vp, SourceType.USER_DEFINED); }
          else HighFunctionDBUtil.updateDBVariable(s, s.getName(), vp, SourceType.USER_DEFINED); done++; }
        catch (Exception e) { not++; println("FAILED " + a + " " + v + " " + e.getMessage()); } } }
    println("UNTYPED " + done + " not " + not);
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
