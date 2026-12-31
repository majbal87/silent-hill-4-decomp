// For tools/automatch.py. Finds each function's real parameters (also the ones in registers, which this compiler uses for static
// functions), stores them, decompiles again so the callers show every argument, and writes one file per round:
//   round<N>/<address>.c = the C text; first lines "//G name<TAB>type" = Ghidra's type of every global used, "//P name<TAB>storage" = parameters.
// Works on its own copy of the project. Arguments: output folder, number of rounds, last address (hex).
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.app.decompiler.parallel.*;
import ghidra.program.model.address.*;
import ghidra.program.model.data.*;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.*;
import ghidra.program.model.pcode.*;
import ghidra.program.model.symbol.SourceType;
import java.io.*;
import java.util.*;
import java.util.concurrent.*;
public class AutoExport extends GhidraScript {
  static class P { String name; DataType type; VariableStorage st; P(String n, DataType t, VariableStorage s) { name = n; type = t; st = s; } }
  static final Set<String> REGS = new HashSet<>(Arrays.asList("EAX","ECX","EDX","EBX","ESI","EDI","AX","CX","DX","BX","SI","DI","AL","CL","DL","BL"));
  boolean savedFirst(Function f, String reg) { // not a parameter: kept for the caller ('push reg' ... 'pop reg'), or written before it is read
    Register r = currentProgram.getRegister(reg).getBaseRegister();
    if ("EBX ESI EDI".contains(r.getName())) for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) if (i.getMnemonicString().equals("POP") && r.equals(i.getRegister(0))) return true;
    for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) {
      boolean uses = false;
      for (Object o : i.getInputObjects()) if (o instanceof Register && ((Register) o).getBaseRegister().equals(r)) uses = true;
      if (!uses) for (Object o : i.getResultObjects()) if (o instanceof Register && ((Register) o).getBaseRegister().equals(r)) return true; // written first
      if (uses) return false;
    }
    return true;
  }
  DataType usedAs(HighSymbol s) { // a parameter stored as 'undefined4' that the text only reads through a cast gets the cast's type
    DataType t = s.getDataType(); if (!Undefined.isUndefined(t) || s.getHighVariable() == null) return t;
    for (Varnode v : s.getHighVariable().getInstances()) for (Iterator<PcodeOp> it = v.getDescendants(); it != null && it.hasNext();) { PcodeOp op = it.next();
      if (op.getOpcode() == PcodeOp.CAST && op.getOutput().getHigh() != null) { DataType c = op.getOutput().getHigh().getDataType(); if (c.getLength() == t.getLength() && !Undefined.isUndefined(c)) return c; } }
    return t; }
  static final Map<String, String[]> KNOWN = new HashMap<>();
  static { KNOWN.put("00575e30", new String[]{"crt_ftol2", "EAX", "ST0"}); KNOWN.put("005766b0", new String[]{"crt_CIpow", "ST0", "ST1", "ST0"}); }
  String conv(Function f) { String c = f.getCallingConventionName(); return c == null || c.equals("unknown") || c.equals("default") ? "__cdecl" : c; }
  public void run() throws Exception {
    File out = new File(getScriptArgs()[0]); int rounds = Integer.parseInt(getScriptArgs()[1]); Address last = toAddr(getScriptArgs()[2]);
    List<Function> fs = new ArrayList<>();
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) if (f.getEntryPoint().compareTo(last) < 0) fs.add(f);
    for (Function f : fs) if (f.getSymbol().getSource() == SourceType.USER_DEFINED) { f.setName(null, SourceType.DEFAULT); f.setComment(null); } // addresses are unambiguous, carried-over names are not
    Map<String, Integer> count = new HashMap<>(); // names that stand for more than one address get the address added
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) count.merge(f.getName(), 1, Integer::sum);
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) if (f.isThunk() || count.get(f.getName()) > 1) f.setName((f.isThunk() ? "thk" : f.getName().replaceAll("\\W", "_")) + "_" + f.getEntryPoint(), SourceType.USER_DEFINED);
    for (Map.Entry<String, String[]> e : KNOWN.entrySet()) { Function f = getFunctionAt(toAddr(e.getKey())); if (f == null) throw new Exception("no function at " + e.getKey()); List<Variable> vs = new ArrayList<>(); String[] k = e.getValue(); // the compiler's own helpers, which take their numbers on the float stack
      for (int i = 2; i < k.length; i++) vs.add(new ParameterImpl("x" + i, Float10DataType.dataType, new VariableStorage(currentProgram, currentProgram.getRegister(k[i])), currentProgram));
      f.updateFunction("__cdecl", new ReturnParameterImpl(k[1].equals("EAX") ? IntegerDataType.dataType : Float10DataType.dataType, new VariableStorage(currentProgram, currentProgram.getRegister(k[1])), currentProgram), vs, Function.FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.ANALYSIS); f.setName(k[0], SourceType.ANALYSIS); }
    for (int round = 0; round < rounds; round++) {
      final File dir = new File(out, "round" + round); dir.mkdirs();
      final Map<Function, List<P>> params = new ConcurrentHashMap<>(); final Map<Function, DataType> rets = new ConcurrentHashMap<>();
      final Map<Address, Map<Integer, Integer>> argc = new ConcurrentHashMap<>(); final Map<String, DataType> passed = new ConcurrentHashMap<>(); final Set<Function> retyped = ConcurrentHashMap.newKeySet(); final Map<Function, Integer> regs = new ConcurrentHashMap<>(); final Map<Address, String> used = new ConcurrentHashMap<>();
      DecompilerCallback<Void> cb = new DecompilerCallback<Void>(currentProgram, d -> { d.toggleCCode(true); d.toggleSyntaxTree(true); }) {
        public Void process(DecompileResults r, ghidra.util.task.TaskMonitor m) throws Exception {
          HighFunction h = r.getHighFunction(); if (h == null || r.getDecompiledFunction() == null) return null;
          Function f = r.getFunction(); List<P> ps = new ArrayList<>(); StringBuilder head = new StringBuilder(); int nreg = 0;
          FunctionPrototype pr = h.getFunctionPrototype(); int purge = 0;
          for (Instruction i : currentProgram.getListing().getInstructions(f.getBody(), true)) if (i.getMnemonicString().equals("RET") && i.getScalar(0) != null) purge = (int) i.getScalar(0).getUnsignedValue();
          head.append("//C " + pr.getModelName() + "\t" + purge + "\n");
          for (Iterator<PcodeOpAST> it = h.getPcodeOps(); it.hasNext();) { PcodeOpAST op = it.next(); if (op.getOpcode() != PcodeOp.CALL) continue;
            argc.computeIfAbsent(op.getInput(0).getAddress(), x -> new ConcurrentHashMap<>()).merge(op.getNumInputs() - 1, 1, Integer::sum);
            for (int k = 1; k < op.getNumInputs(); k++) { HighVariable hv = op.getInput(k).isConstant() ? null : op.getInput(k).getHigh(); DataType t = hv == null ? null : hv.getDataType(); // what callers pass
              if (t != null && !Undefined.isUndefined(t) && t.getLength() == 4 && (t instanceof AbstractFloatDataType || t instanceof Pointer)) passed.merge(op.getInput(0).getAddress() + ":" + (k - 1), t, (a, b) -> a instanceof AbstractFloatDataType ? a : b); }
            if (op.getOutput() == null) continue; // how callers use what a function gives back
            Address o = op.getOutput().getAddress(); Register g = o.isRegisterAddress() ? currentProgram.getRegister(o, op.getOutput().getSize()) : null; if (g != null) used.merge(op.getInput(0).getAddress(), g.getName(), (a, b) -> a.length() > b.length() || a.equals("EAX") ? a : b); }
          for (int i = 0; i < pr.getNumParams(); i++) { HighSymbol s = pr.getParam(i); ps.add(new P(s.getName(), usedAs(s), s.getStorage())); if (Undefined.isUndefined(s.getDataType()) && !Undefined.isUndefined(ps.get(i).type)) retyped.add(f); head.append("//P " + s.getName() + "\t" + s.getStorage() + "\n"); }
          for (Iterator<HighSymbol> it = h.getLocalSymbolMap().getSymbols(); it.hasNext();) { HighSymbol s = it.next();
            if (!s.isParameter() && (s.getName().startsWith("in_") || s.getName().startsWith("unaff_")) && s.getStorage().isRegisterStorage()) {
              String g = s.getStorage().getRegister().getName();
              if (REGS.contains(g) && !savedFirst(f, g)) { ps.add(new P("reg_" + g, s.getDataType(), s.getStorage())); nreg++; head.append("//R " + s.getName() + "\t" + g + "\n"); } } }
          int top = 0; for (Iterator<HighSymbol> it = h.getLocalSymbolMap().getSymbols(); it.hasNext();) { HighSymbol y = it.next(); // read from the caller's stack, but not in Ghidra's own list
            if (!y.isParameter() && y.getName().startsWith("in_stack_0") && y.getStorage().isStackStorage() && y.getStorage().getStackOffset() < 0x40) top = Math.max(top, y.getStorage().getStackOffset()); }
          boolean plain = true; for (P x : ps) if (!x.st.isStackStorage()) plain = false; else if (x.st.size() != 4) plain = false;
          if (top >= 4) for (int o = 4 + (int) ps.stream().filter(x -> x.st.isStackStorage()).count() * 4; o <= top; o += 4) { ps.add(new P("param_s" + Integer.toHexString(o), Undefined4DataType.dataType, new VariableStorage(currentProgram, o, 4))); retyped.add(f); }
          for (Iterator<HighSymbol> it = h.getGlobalSymbolMap().getSymbols(); it.hasNext();) { HighSymbol s = it.next();
            head.append("//G " + s.getName() + "\t" + s.getDataType().getDisplayName() + "\t" + s.getDataType().getLength() + "\t" + s.getStorage() + "\n"); }
          Set<String> seen = new TreeSet<>(); // the type each fixed address is really used with
          for (Iterator<PcodeOpAST> it = h.getPcodeOps(); it.hasNext();) { PcodeOpAST op = it.next(); for (int k = -1; k < op.getNumInputs(); k++) { Varnode v = k < 0 ? op.getOutput() : op.getInput(k);
            if (v == null || !v.getAddress().isMemoryAddress() || v.getAddress().isStackAddress() || op.getOpcode() == PcodeOp.CALL && k == 0 || op.getOpcode() == PcodeOp.INDIRECT || op.getOpcode() == PcodeOp.MULTIEQUAL || v.getHigh() == null) continue;
            seen.add("//V " + v.getAddress() + "\t" + v.getHigh().getDataType().getDisplayName() + "\t" + v.getSize()); } }
          for (String x : seen) head.append(x + "\n");
          params.put(f, ps); if (pr.getReturnType() != null) rets.put(f, pr.getReturnType()); regs.put(f, nreg);
          try (PrintWriter w = new PrintWriter(new File(dir, f.getEntryPoint() + ".c"))) { w.print(head); w.print(r.getDecompiledFunction().getC()); }
          return null;
        }};
      cb.setTimeout(60);
      try { ParallelDecompiler.decompileFunctions(cb, fs, monitor); } finally { cb.dispose(); }
      for (Function f : fs) { List<P> ps = params.get(f); if (ps != null) for (int k = 0; k < ps.size(); k++) { DataType t = passed.get(f.getEntryPoint() + ":" + k); if (t != null && Undefined.isUndefined(ps.get(k).type) && ps.get(k).st.size() == 4) { ps.get(k).type = t; retyped.add(f); } } }
      if (round == 0) for (Function f : fs) { List<P> ps = params.get(f); Map<Integer, Integer> c = argc.get(f.getEntryPoint()); // what most callers give, when that is more than the function itself seems to use
        if (ps == null || c == null || KNOWN.containsKey(f.getEntryPoint().toString()) || ps.stream().anyMatch(x -> !x.st.isStackStorage() || x.st.size() != 4)) continue;
        int all = 0, best = 0, n = 0; for (Map.Entry<Integer, Integer> e : c.entrySet()) { all += e.getValue(); if (e.getValue() > best || e.getValue() == best && e.getKey() > n) { best = e.getValue(); n = e.getKey(); } }
        if (n > ps.size() && n < 10 && best * 10 >= all * 6) for (int k = ps.size(); k < n; k++) ps.add(new P("param_c" + (k + 1), Undefined4DataType.dataType, new VariableStorage(currentProgram, 4 + 4 * k, 4))); }
      int changed = 0, bad = 0;
      if (round < rounds - 1) for (Function f : fs) { List<P> ps = params.get(f); if (ps == null || f.isThunk() || f.hasVarArgs()) continue;
        if (KNOWN.containsKey(f.getEntryPoint().toString())) continue;
        if (round > 0 && regs.get(f) == 0 && (!used.containsKey(f.getEntryPoint()) || !(rets.get(f) instanceof VoidDataType)) && !retyped.contains(f)) continue;
        try { List<Variable> vs = new ArrayList<>(); boolean custom = f.hasCustomVariableStorage();
          for (P p : ps) { DataType t = p.type; if (t == null || t.getLength() != p.st.size()) t = Undefined.getUndefinedDataType(p.st.size()); if (p.st.isRegisterStorage()) custom = true; vs.add(new ParameterImpl(p.name, t, p.st, currentProgram)); }
          DataType rt = rets.get(f); String us = used.get(f.getEntryPoint());
          if (rt == null || rt instanceof VoidDataType || Undefined.isUndefined(rt)) rt = us == null ? DataType.DEFAULT : us.equals("ST0") ? Float10DataType.dataType : us.equals("EAX") ? Undefined4DataType.dataType : us.equals("AX") ? Undefined2DataType.dataType : us.equals("AL") ? Undefined1DataType.dataType : DataType.DEFAULT;
          if (rt instanceof AbstractFloatDataType) custom = true; // the float stack, never a hidden pointer
          if (custom) { VariableStorage rs = VariableStorage.VOID_STORAGE; int n = rt.getLength();
            if (!(rt instanceof VoidDataType)) { if (rt instanceof AbstractFloatDataType) { rs = new VariableStorage(currentProgram, currentProgram.getRegister("ST0")); rt = Float10DataType.dataType; }
              else rs = n == 1 ? new VariableStorage(currentProgram, currentProgram.getRegister("AL")) : n == 2 ? new VariableStorage(currentProgram, currentProgram.getRegister("AX")) : n == 4 ? new VariableStorage(currentProgram, currentProgram.getRegister("EAX")) : new VariableStorage(currentProgram, currentProgram.getRegister("EDX"), currentProgram.getRegister("EAX")); }
            f.updateFunction(conv(f), new ReturnParameterImpl(rt, rs, currentProgram), vs, Function.FunctionUpdateType.CUSTOM_STORAGE, true, SourceType.ANALYSIS); }
          else f.updateFunction(conv(f), new ReturnParameterImpl(rt, currentProgram), vs, Function.FunctionUpdateType.DYNAMIC_STORAGE_ALL_PARAMS, true, SourceType.ANALYSIS);
          changed++;
        } catch (Exception e) { if (bad++ < 5) println("BAD " + f.getEntryPoint() + " " + e); } }
      println("ROUND " + round + " written, parameters stored for " + changed + ", failed " + bad + ", with register parameters " + regs.values().stream().filter(x -> x > 0).count());
    }
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
