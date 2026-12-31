// Writes functions.tsv, strings.tsv and one decompiled .c per function. Argument: output folder.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.app.decompiler.parallel.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;
public class ExportAll extends GhidraScript {
  public void run() throws Exception {
    File out = new File(getScriptArgs()[0]); File c = new File(out, "c"); c.mkdirs();
    List<Function> fs = new ArrayList<>();
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) fs.add(f);
    try (PrintWriter w = new PrintWriter(new File(out, "functions.tsv"))) {
      w.println("address\tsize\tname\tsource\tthunk\tcallers\tcallees");
      for (Function f : fs) w.println(f.getEntryPoint()+"\t"+f.getBody().getNumAddresses()+"\t"+f.getName()+"\t"+f.getSymbol().getSource()
        +"\t"+f.isThunk()+"\t"+f.getCallingFunctions(monitor).size()+"\t"+f.getCalledFunctions(monitor).size());
    }
    try (PrintWriter w = new PrintWriter(new File(out, "strings.tsv"))) {
      w.println("address\ttext\tused_by");
      for (Data d : currentProgram.getListing().getDefinedData(true)) if (d.hasStringValue()) {
        Set<String> u = new TreeSet<>();
        for (Reference r : getReferencesTo(d.getAddress())) { Function f = getFunctionContaining(r.getFromAddress()); if (f != null) u.add(f.getName()); }
        w.println(d.getAddress()+"\t"+String.valueOf(d.getValue()).replaceAll("\\s"," ")+"\t"+String.join(",", u));
      }
    }
    final int[] n = new int[2];
    DecompilerCallback<Void> cb = new DecompilerCallback<Void>(currentProgram, d -> d.toggleCCode(true)) {
      public Void process(DecompileResults r, ghidra.util.task.TaskMonitor m) throws Exception {
        boolean ok = r.decompileCompleted() && r.getDecompiledFunction() != null;
        synchronized (n) { n[ok ? 0 : 1]++; }
        if (ok) try (PrintWriter w = new PrintWriter(new File(c, r.getFunction().getEntryPoint()+".c"))) { w.print(r.getDecompiledFunction().getC()); }
        else println("FAILED "+r.getFunction().getEntryPoint()+" "+r.getErrorMessage());
        return null;
      }};
    cb.setTimeout(60);
    try { ParallelDecompiler.decompileFunctions(cb, fs, monitor); } finally { cb.dispose(); }
    println("EXPORT functions="+fs.size()+" decompiled="+n[0]+" failed="+n[1]);
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
