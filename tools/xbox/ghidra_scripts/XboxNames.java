// Runs after Ghidra's analysis of the Xbox program and after XboxStarts.java: names functions and variables and marks Microsoft's library
// code. Arguments: names.tsv, ranges.tsv (written by tools/xbox/ghidra.py, which says what stands in them).
// Names of an earlier run are taken away first, so the script can be run again when the map has changed.
import ghidra.app.script.GhidraScript;
import ghidra.app.util.NamespaceUtils;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.nio.file.*;
import java.util.*;
public class XboxNames extends GhidraScript {
  static final String TAG = "Microsoft library";
  public void run() throws Exception {
    String[] a = getScriptArgs(); FunctionManager fm = currentProgram.getFunctionManager(); SymbolTable st = currentProgram.getSymbolTable();
    // 1. names of an earlier run
    List<Symbol> old = new ArrayList<>();
    for (Symbol s : st.getAllSymbols(false)) if (s.getSource() == SourceType.USER_DEFINED && !s.isExternal()) old.add(s);
    Namespace global = currentProgram.getGlobalNamespace();
    for (Symbol s : old) {
      if (s.getSymbolType() == SymbolType.FUNCTION) { s.setName(null, SourceType.DEFAULT); if (!s.getParentNamespace().equals(global)) s.setNamespace(global); }
      else if (s.getSymbolType() == SymbolType.LABEL) s.delete();
    }
    for (Function f : fm.getFunctions(true)) {
      if (f.getComment() != null) f.setComment(null); f.removeTag(TAG);
      for (FunctionTag g : f.getTags()) if (g.getName().startsWith("no list has it")) f.setComment("No list has this beginning (not tools/xbox/starts.py, not the map). tools/xbox/ghidra.py made the function; work/xbox/ghidra/starts-report.tsv says why.");
    }
    // 2. names
    int nf = 0, nl = 0, nd = 0, miss = 0;
    for (String l : Files.readAllLines(Paths.get(a[0]))) {
      String[] p = l.split("\t", -1); if (p[0].equals("kind")) continue;
      Address at = toAddr(Long.decode(p[1])); String name = p[2], note = p[3].replace("\\n", "\n"); Namespace ns = global;
      int k = name.lastIndexOf("::");   // Class::method: the class becomes a namespace, so that Ghidra's C text writes the name as it is
      if (k > 0) { ns = NamespaceUtils.createNamespaceHierarchy(name.substring(0, k), null, currentProgram, SourceType.USER_DEFINED); name = name.substring(k + 2); }
      if (p[0].equals("function")) {          // the name the function goes by
        Function f = getFunctionAt(at); if (f == null) { miss++; println("NO FUNCTION at " + p[1] + " for " + p[2]); continue; }
        if (!name.isEmpty() && !(f.getName().equals(name) && f.getParentNamespace().equals(ns))) {
          for (Symbol s : st.getSymbols(at)) if (s.getSymbolType() == SymbolType.LABEL && s.getName().equals(name)) s.delete();   // Ghidra's library search may have put the same name there as a label
          f.getSymbol().setNameAndNamespace(name, ns, SourceType.USER_DEFINED);
        }
        if (!note.isEmpty()) f.setComment(note + (f.getComment() == null ? "" : "\n" + f.getComment())); nf++;
      } else if (p[0].equals("label")) {      // a further name of the same place
        if (getSymbolAt(at) == null) { miss++; continue; }
        st.createLabel(at, name, ns, SourceType.USER_DEFINED); nl++;
      } else {                                // a variable
        if (getInstructionContaining(at) != null) { miss++; println("NO DATA at " + p[1] + " for " + name + ": code stands there"); continue; }
        Symbol s = st.createLabel(at, name, ns, SourceType.USER_DEFINED); s.setPrimary(); if (!note.isEmpty()) setEOLComment(at, note); nd++;
      }
    }
    println("NAMED functions=" + nf + " further_names=" + nl + " variables=" + nd + " missing=" + miss);
    // 3. Microsoft's library code
    int lib = 0, libnamed = 0;
    for (String l : Files.readAllLines(Paths.get(a[1]))) {
      String[] p = l.split("\t"); if (p[0].equals("first") || !p[2].equals("microsoft")) continue;
      for (Function f : fm.getFunctions(new AddressSet(toAddr(Long.decode(p[0])), toAddr(Long.decode(p[1]))), true)) {
        f.addTag(TAG); lib++;
        if (f.getSymbol().getSource() == SourceType.DEFAULT) { f.setName("ms_" + p[3] + "_" + f.getEntryPoint(), SourceType.USER_DEFINED); libnamed++; }
        String c = f.getComment(); f.setComment((c == null ? "" : c + "\n") + "Microsoft library code (" + p[4] + "), not the game's");
      }
    }
    println("LIBRARY functions=" + lib + " given_a_ms_name=" + libnamed);
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
