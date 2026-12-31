// Writes refs.tsv: for each function, in code order, its calls (c:address), offsets inside data structures (o:value), data addresses (d:address) and plain numbers (n:value). Argument: output file.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.scalar.Scalar;
import java.io.*;
public class ExportRefs extends GhidraScript {
  public void run() throws Exception {
    try (PrintWriter w = new PrintWriter(new File(getScriptArgs()[0]))) {
      for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
        StringBuilder s = new StringBuilder(f.getEntryPoint().toString()); int count = 0;
        for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) {
          count++;
          boolean ref = false;
          for (Reference r : i.getReferencesFrom()) {
            if (r.getReferenceType().isCall() || (r.getReferenceType().isJump() && getFunctionAt(r.getToAddress()) != null && !f.getBody().contains(r.getToAddress()))) { s.append("\tc:").append(r.getToAddress()); ref = true; }
            else if (r.getToAddress().isMemoryAddress() && !r.getReferenceType().isFlow()) { s.append("\td:").append(r.getToAddress()); ref = true; }
          }
          for (int k = 0; k < i.getNumOperands(); k++) { // [register+offset], leaving out the stack
            boolean mem = i.getDefaultOperandRepresentation(k).contains("["), stack = false; Scalar off = null;
            for (Object o : i.getOpObjects(k)) { if (o instanceof ghidra.program.model.lang.Register) { String g = o.toString(); if (g.equals("ESP") || g.equals("EBP")) stack = true; } else if (o instanceof Scalar) off = (Scalar) o; }
            if (mem && !stack && off != null) s.append("\to:").append(Long.toHexString(off.getUnsignedValue()));
          }
          if (!ref) for (int k = 0; k < i.getNumOperands(); k++) { Scalar v = i.getScalar(k); if (v != null) s.append("\tn:").append(Long.toHexString(v.getUnsignedValue())); }
        }
        w.println(s + "\tI:" + count);
      }
    }
    println("REFS done");
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
