// Gives PC functions the names in names.tsv and notes the source file and the evidence above each. Argument: names.tsv.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import java.nio.file.*;
import java.util.*;
public class ApplyNames extends GhidraScript {
  public void run() throws Exception {
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) // clear names from an earlier run
      if (f.getSymbol().getSource() == SourceType.USER_DEFINED) { f.setName(null, SourceType.DEFAULT); f.setComment(null); }
    int n = 0; Set<String> seen = new HashSet<>();
    for (String l : Files.readAllLines(Paths.get(getScriptArgs()[0]))) {
      String[] p = l.split("\t"); if (p[0].equals("pc_address")) continue;
      Function f = getFunctionAt(toAddr(p[0])); if (f == null) continue;
      f.setName(seen.add(p[1]) ? p[1] : p[1] + "_" + p[0], SourceType.USER_DEFINED);
      f.setComment("PS2 prototype: " + p[2] + "\nname carried over by: " + p[3] + " (score " + p[4] + "); a guess unless 'text'");
      n++;
    }
    println("NAMED " + n);
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
