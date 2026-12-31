// Creates the functions Ghidra did not find by itself. Argument: missed.tsv (tools/missed.py).
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import java.nio.file.*;
public class AddMissed extends GhidraScript {
  public void run() throws Exception {
    int made = 0, bad = 0;
    for (String l : Files.readAllLines(Paths.get(getScriptArgs()[0]))) {
      String[] p = l.split("\t"); if (p[0].equals("address")) continue;
      Address a = toAddr(p[0]); if (a.getOffset() % 16 != 0 || getFunctionAt(a) != null) continue;
      if (getInstructionAt(a) == null) { clearListing(a, a.add(Long.parseLong(p[1]) - 1)); disassemble(a); }
      Function f = getInstructionAt(a) == null ? null : createFunction(a, null);
      if (f == null) { bad++; println("NOT MADE " + p[0] + " " + p[1] + " " + p[2]); } else made++;
    }
    println("ADDED " + made + " failed " + bad);
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
