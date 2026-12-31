// Which offsets does each function read or write through its parameters and through the results of its calls?
// Writes one line per access: function, path, offset, bytes, r or w, f when the value is used as a float.
// A path is where the pointer came from: "a0" = first 4-byte parameter slot, "r:address" = result of a call to that address,
// "a0.408" = the pointer read at offset 0x408 of what a0 points to. Accesses with a running index are written with offset 'x'+base.
// Arguments: output file.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.app.decompiler.parallel.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.address.*;
import java.io.*;
import java.util.*;
public class TracePointers extends GhidraScript {
  static class P { String path; long off; boolean idx; P(String p, long o, boolean i) { path = p; off = o; idx = i; }
    String key() { return path + "|" + off + "|" + idx; } }
  static boolean isFloat(int op) { return op >= PcodeOp.FLOAT_EQUAL && op <= PcodeOp.FLOAT_ROUND && op != PcodeOp.FLOAT_INT2FLOAT; }
  void trace(HighFunction h, Varnode v, P p, Set<String> seen, List<String> out, int depth) {
    if (depth > 60 || !seen.add(System.identityHashCode(v) + "|" + p.key())) return;
    Iterator<PcodeOp> it = v.getDescendants();
    while (it != null && it.hasNext()) {
      PcodeOp op = it.next(); Varnode o = op.getOutput(); int c = op.getOpcode();
      switch (c) {
        case PcodeOp.COPY: case PcodeOp.CAST: case PcodeOp.INDIRECT: case PcodeOp.MULTIEQUAL:
          if (c == PcodeOp.INDIRECT && op.getInput(0) != v) break;
          if (o != null) trace(h, o, p, seen, out, depth + 1); break;
        case PcodeOp.INT_ADD: { Varnode k = op.getInput(op.getInput(0) == v ? 1 : 0);
          if (k.isConstant()) trace(h, o, new P(p.path, p.off + (int) k.getOffset(), p.idx), seen, out, depth + 1);
          else if (o.getSize() == 4) trace(h, o, new P(p.path, p.off, true), seen, out, depth + 1); break; }
        case PcodeOp.PTRSUB: if (op.getInput(0) == v) trace(h, o, new P(p.path, p.off + (int) op.getInput(1).getOffset(), p.idx), seen, out, depth + 1); break;
        case PcodeOp.PTRADD: if (op.getInput(0) == v) { Varnode k = op.getInput(1); long m = op.getInput(2).getOffset();
          if (k.isConstant()) trace(h, o, new P(p.path, p.off + (int) k.getOffset() * m, p.idx), seen, out, depth + 1);
          else trace(h, o, new P(p.path, p.off, true), seen, out, depth + 1); } break;
        case PcodeOp.LOAD: if (op.getInput(1) == v) { boolean f = false; Iterator<PcodeOp> u = o.getDescendants();
            while (u.hasNext()) f |= isFloat(u.next().getOpcode());
            emit(h, p, o.getSize(), "r", f, out);
            if (o.getSize() == 4 && !p.idx && p.path.chars().filter(x -> x == '.').count() < 2)
              trace(h, o, new P(p.path + "." + Long.toHexString(p.off), 0, false), seen, out, depth + 1); } break;
        case PcodeOp.STORE: if (op.getInput(1) == v) { Varnode w = op.getInput(2); boolean f = w.getDef() != null && isFloat(w.getDef().getOpcode());
            emit(h, p, w.getSize(), "w", f, out); } break;
        default:
      }
    }
  }
  void emit(HighFunction h, P p, int size, String rw, boolean f, List<String> out) {
    out.add(h.getFunction().getEntryPoint() + "\t" + p.path + "\t" + (p.idx ? "x" : "") + Long.toHexString(p.off) + "\t" + size + "\t" + rw + (f ? "f" : "")); }
  public void run() throws Exception {
    List<Function> fs = new ArrayList<>(); for (Function f : currentProgram.getFunctionManager().getFunctions(true)) fs.add(f);
    final TreeMap<String, List<String>> all = new TreeMap<>(); final List<String> par = Collections.synchronizedList(new ArrayList<>());
    DecompilerCallback<Void> cb = new DecompilerCallback<Void>(currentProgram, d -> { d.toggleCCode(true); }) {
      public Void process(DecompileResults r, ghidra.util.task.TaskMonitor m) throws Exception {
        HighFunction h = r.getHighFunction(); if (h == null) return null; List<String> out = new ArrayList<>(); Set<String> seen = new HashSet<>();
        LocalSymbolMap L = h.getLocalSymbolMap(); StringBuilder s = new StringBuilder(h.getFunction().getEntryPoint() + "\t" + h.getFunction().getCallingConventionName() + "\t" + h.getFunction().getStackPurgeSize());
        for (int i = 0; i < L.getNumParams(); i++) { HighVariable hv = L.getParam(i); HighSymbol y = L.getParamSymbol(i); VariableStorage st = y.getStorage();
          String slot = st.isStackStorage() ? "a" + (st.getStackOffset() - 4) / 4 : "reg:" + st.getFirstVarnode().getAddress();
          boolean used = false; for (Varnode q : hv == null ? new Varnode[0] : hv.getInstances()) used |= q.getDescendants().hasNext();
          s.append("\t" + slot + ":" + y.getSize() + ":" + y.getDataType().getName() + (used ? "" : ":unused"));
          if (hv != null) for (Varnode v : hv.getInstances()) if (v.isInput()) trace(h, v, new P(slot, 0, false), seen, out, 0); }
        s.append("\tret:" + h.getFunctionPrototype().getReturnType().getName());
        for (Iterator<PcodeOpAST> it = h.getPcodeOps(); it.hasNext();) { PcodeOpAST op = it.next();
          if (op.getOpcode() == PcodeOp.CALL && op.getOutput() != null && op.getOutput().getSize() == 4) trace(h, op.getOutput(), new P("r:" + op.getInput(0).getAddress(), 0, false), seen, out, 0); }
        par.add(s.toString()); synchronized (all) { all.put(h.getFunction().getEntryPoint().toString(), new ArrayList<>(new LinkedHashSet<>(out))); }
        return null;
      }};
    cb.setTimeout(60);
    try { ParallelDecompiler.decompileFunctions(cb, fs, monitor); } finally { cb.dispose(); }
    try (PrintWriter w = new PrintWriter(new File(getScriptArgs()[0]))) { for (List<String> l : all.values()) for (String s : l) w.println(s); }
    Collections.sort(par);
    try (PrintWriter w = new PrintWriter(new File(getScriptArgs()[0] + ".params"))) { for (String s : par) w.println(s); }
    println("TRACE functions=" + all.size());
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
