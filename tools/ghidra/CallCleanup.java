// For each direct call: how many bytes the caller takes off the stack right after it (the caller cleans up in this program).
// Writes: called function, place of the call, bytes ('-' when nothing is taken off before the next call or jump; the caller may do it
// later for several calls at once, so a number is 'at least all of this call's parameters'). Argument: output file.
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import java.io.*;
public class CallCleanup extends GhidraScript {
  public void run() throws Exception {
    try (PrintWriter w = new PrintWriter(new File(getScriptArgs()[0]))) {
      for (Instruction i : currentProgram.getListing().getInstructions(true)) {
        if (!i.getMnemonicString().equals("CALL") || i.getFlows().length != 1) continue;
        String s = "-"; Instruction n = i.getNext();
        for (int k = 0; k < 12 && n != null; k++, n = n.getNext()) {
          String t = n.toString();
          if (t.startsWith("ADD ESP,")) { s = "" + Long.decode(t.substring(8)); break; }
          if (k == 0 && t.equals("POP ECX")) { int c = 0; while (n != null && n.toString().equals("POP ECX")) { c += 4; n = n.getNext(); } s = "" + c; break; }
          if (n.getFlowType().isCall() || n.getFlowType().isJump() || n.getFlowType().isTerminal() || t.startsWith("PUSH") || t.startsWith("POP") || t.contains("ESP,")) break;
        }
        w.println(i.getFlows()[0] + "\t" + i.getAddress() + "\t" + s);
      }
    }
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
