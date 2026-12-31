// Makes the functions of the Xbox program that the lists name, and finds beginnings that no list has. Arguments: before|after, starts.tsv,
// ranges.tsv (written by tools/xbox/ghidra.py, which says what stands in them), the report to write, and for `after` the report of `before`.
//   before  runs before Ghidra's analysis.
//           1a. The places of the rule `first` (the game's places that the map, xbox-only.tsv or symbols.tsv name) are read as instructions,
//               lowest address first, and made functions. Why before: left to itself Ghidra missed some 1,450 of these beginnings (nothing
//               calls them, a table holds their address), and in bytes it had not yet read as code it took numbers for addresses and made
//               data and instructions that start in the middle of true instructions; the true function could then not be read where they
//               stood. A place that lies inside an instruction already read is not made: the list is wrong there, the report says so.
//           1b. Beginnings no list has, named by a table of functions: a number in .rdata or .data that is an address on a 16-byte line of
//               the game's range, where nothing is read yet and a function can be read (see likely()), and at least two of the four numbers
//               around it (two before, two behind) are beginnings of 1a. Without that last condition 17 of 58 places were chance numbers
//               (sizes, counts) that pointed into code not yet read. starts.py wants filler, ret or nop before a place that a table names,
//               and the map wants filler or the end of a function; a function that follows the jump table of the function before it has
//               neither, so both lists miss it.
//   after   runs after the analysis.
//           2a. Rule `sure` (a call leads there): made, also inside another function. Rule `free` (only filler or a table shows it): made
//               where Ghidra has no function and no data. Rule `no`: never made by this step, the report says what stands there.
//           2b. A function Ghidra made by itself in the game's range at a place no list has, not on a 16-byte line, is taken away.
//           2d. Beginnings no list has, again: a 16-byte line of the game's range outside every function, behind a table, the end of a
//               function or filler, which a table in the data names or which follows a table of the function before it (nothing need
//               refer to it then), and where a function can be read.
//           2c. Ghidra's note of which bytes belong to each function is made anew.
// A function of 1b or 2d keeps Ghidra's name FUN_..., gets a tag that begins "no list has it", and the report says why it was made.
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.script.GhidraScript;
import ghidra.app.util.PseudoDisassembler;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.nio.file.*;
import java.util.*;
public class XboxStarts extends GhidraScript {
  static final String FOUND = "no list has it", BY_TABLE = FOUND + ": the data holds its address", BEHIND = FOUND + ": it follows a table of the function before it, nothing refers to it";
  // can a function begin at c? Ghidra's trial reader must get from there to a return without meeting bytes that are no instruction or
  // data; and the first byte is not a small number: the tables behind a switch are full of small numbers, and those too read as instructions
  boolean likely(Address c) throws Exception {
    int b = getByte(c) & 0xff; if (b == 0xcc || (b < 0x20 && b != 0x0f)) return false;
    return new PseudoDisassembler(currentProgram).isValidSubroutine(c, true);
  }
  String found(Function f) { for (FunctionTag g : f.getTags()) if (g.getName().startsWith(FOUND)) return g.getName(); return null; }
  String dataRefs(Address c) {
    String refs = ""; for (Reference r : getReferencesTo(c)) { MemoryBlock b = currentProgram.getMemory().getBlock(r.getFromAddress()); if (b != null && !b.isExecute() && refs.length() < 80) refs += (refs.isEmpty() ? "" : " ") + r.getFromAddress(); }
    return refs;
  }
  public void run() throws Exception {
    String[] a = getScriptArgs(); boolean before = a[0].equals("before"); FunctionManager fm = currentProgram.getFunctionManager();
    List<String[]> rows = new ArrayList<>();
    for (String l : Files.readAllLines(Paths.get(a[1]))) { String[] p = l.split("\t"); if (!p[0].equals("address")) rows.add(p); }
    Map<String, String> early = new HashMap<>();   // what `before` said
    if (!before && a.length > 4 && new File(a[4]).exists()) for (String l : Files.readAllLines(Paths.get(a[4]))) { String[] p = l.split("\t", -1); early.put(p[0], p[3] + "\t" + p[4]); }
    int had = 0, made = 0, bad = 0, skipped = 0, joined = 0, refit = 0, found = 0; boolean any = false; Set<Long> asked = new HashSet<>();
    try (PrintWriter w = new PrintWriter(new File(a[3]))) {
      w.println("address\tseen_by\trule\tresult\tdetail");
      if (before) {
        List<Address> ok = new ArrayList<>();
        for (String[] p : rows) {
          if (!p[2].equals("first")) continue;
          Address at = toAddr(Long.decode(p[0])); Instruction in = getInstructionContaining(at);
          if (in != null && !in.getAddress().equals(at)) { w.println(p[0] + "\t" + p[1] + "\t" + p[2] + "\tNOT MADE\tthe place is inside the instruction at " + in.getAddress() + ", read from a lower place of the list"); bad++; continue; }
          if (in == null) disassemble(at);
          if (getInstructionAt(at) == null) { w.println(p[0] + "\t" + p[1] + "\t" + p[2] + "\tNOT MADE\tno instruction can be read there"); bad++; continue; }
          ok.add(at); w.println(p[0] + "\t" + p[1] + "\t" + p[2] + "\tmade before the analysis\t");
        }
        for (Address at : ok) if (getFunctionAt(at) == null && createFunction(at, null) != null) made++;
        // 1b
        long g0 = 0, g1 = 0;
        for (String l : Files.readAllLines(Paths.get(a[2]))) { String[] p = l.split("\t"); if (p[2].equals("game")) { g0 = Long.decode(p[0]); g1 = Long.decode(p[1]); } }
        TreeMap<Long, String> named = new TreeMap<>(); Set<Long> firsts = new HashSet<>(); for (Address at : ok) firsts.add(at.getOffset());
        for (MemoryBlock b : currentProgram.getMemory().getBlocks()) {
          if (!b.isInitialized() || !(b.getName().equals(".rdata") || b.getName().equals(".data"))) continue;
          byte[] d = new byte[(int) b.getSize()]; b.getBytes(b.getStart(), d);
          for (int o = 0; o + 4 <= d.length; o += 4) {
            long v = (d[o] & 0xffL) | (d[o + 1] & 0xffL) << 8 | (d[o + 2] & 0xffL) << 16 | (d[o + 3] & 0xffL) << 24;
            if (v < g0 || v > g1 || (v & 15) != 0 || firsts.contains(v)) continue;
            int near = 0;
            for (int k : new int[] {-8, -4, 4, 8}) if (o + k >= 0 && o + k + 4 <= d.length && firsts.contains((d[o + k] & 0xffL) | (d[o + k + 1] & 0xffL) << 8 | (d[o + k + 2] & 0xffL) << 16 | (d[o + k + 3] & 0xffL) << 24)) near++;
            if (near >= 2) named.merge(v, b.getStart().add(o).toString(), (x, y) -> x.length() < 60 ? x + " " + y : x);
          }
        }
        for (Map.Entry<Long, String> q : named.entrySet()) {
          Address c = toAddr(q.getKey()); if (getInstructionContaining(c) != null || !likely(c)) continue;
          disassemble(c); Function f = getInstructionAt(c) == null ? null : createFunction(c, null); if (f == null) continue;
          f.addTag(BY_TABLE); found++;
        }
        println("STARTS before the analysis: made=" + made + " notmade=" + bad + " found_that_no_list_has=" + found);
        return;
      }
      // 2a. after the analysis: every place of the list
      for (String[] p : rows) {
        Address at = toAddr(Long.decode(p[0])); String res, det = "", rule = p[2]; asked.add(at.getOffset());
        Instruction in = getInstructionContaining(at); Function over = getFunctionContaining(at); Data d = in == null ? getDataContaining(at) : null;
        String there = in != null && !in.getAddress().equals(at) ? "inside the instruction at " + in.getAddress() : in != null ? "an instruction" : d != null && d.isDefined() ? "data (" + d.getDataType().getName() + " at " + d.getAddress() + ")" : "bytes Ghidra did not read";
        if (over != null) there += ", inside function " + over.getEntryPoint();
        String e = early.get(p[0]);
        if (getFunctionAt(at) != null && found(getFunctionAt(at)) != null) { res = "made"; det = found(getFunctionAt(at)).substring(FOUND.length() + 2) + " (" + dataRefs(at) + ")"; made++; }
        else if (getFunctionAt(at) != null) { if (e != null && e.startsWith("made")) { res = "made before the analysis"; made++; } else { res = "Ghidra had it"; had++; } }
        else if (e != null && e.startsWith("made")) { res = "LOST"; det = "made before the analysis, gone after it; now: " + there; bad++; }
        else if (rule.equals("no")) { res = "not asked for"; det = there; skipped++; }
        else if (in != null && !in.getAddress().equals(at)) { res = "NOT MADE"; det = there; bad++; }
        else if (rule.equals("free") && (over != null || (d != null && d.isDefined()))) { res = "NOT MADE"; det = there + "; no call leads here and the map does not name it"; bad++; }
        else {
          if (in == null) { if (d != null && d.isDefined()) clearListing(d.getAddress(), d.getMaxAddress()); disassemble(at); }
          Function f = getInstructionAt(at) == null ? null : createFunction(at, null);
          if (f == null) { res = "NOT MADE"; det = there + "; " + (getInstructionAt(at) == null ? "no instruction can be read there" : "Ghidra refused the function"); bad++; }
          else { res = "made after the analysis"; det = "was " + there; made++; any = true; }
        }
        w.println(p[0] + "\t" + p[1] + "\t" + rule + "\t" + res + "\t" + det);
      }
      // 2b. functions Ghidra made by itself in the game's range at places no list has. Two kinds were seen: the second half of a function whose
      // beginning Ghidra had missed (the first half jumps there), and a number in the data that Ghidra took for an address (it then read
      // instructions from the middle of one and cut the true function short). Both are taken away and the true function is read again
      long g0 = 0, g1 = 0;
      for (String l : Files.readAllLines(Paths.get(a[2]))) { String[] p = l.split("\t"); if (p[2].equals("game")) { g0 = Long.decode(p[0]); g1 = Long.decode(p[1]); } }
      List<Function> extra = new ArrayList<>();
      for (Function f : fm.getFunctions(new AddressSet(toAddr(g0), toAddr(g1)), true)) if (!asked.contains(f.getEntryPoint().getOffset())) extra.add(f);
      for (Function f : extra) {
        Address e = f.getEntryPoint(); Function from = null; boolean called = false, line = (e.getOffset() & 15) == 0; String res = "left as it is", det;
        if (found(f) != null) { String rf = dataRefs(e); w.println("0x" + Long.toHexString(e.getOffset()) + "\tno list\t-\tmade\t" + found(f).substring(FOUND.length() + 2) + (rf.isEmpty() ? "" : " (" + rf + ")")); continue; }
        for (Reference r : getReferencesTo(e)) {
          RefType rt = r.getReferenceType(); Function g = getFunctionContaining(r.getFromAddress());
          if (rt.isCall() && !rt.isComputed()) called = true;
          else if ((rt.isJump() || rt.isFallthrough()) && g != null && !g.equals(f)) from = g;
        }
        if (called) det = "a call leads there";
        else if (line) det = "it stands on a 16-byte line as the game's functions do";
        else if (from != null) { removeFunction(f); CreateFunctionCmd.fixupFunctionBody(currentProgram, from, monitor); res = "joined"; det = "it is part of the function at " + from.getEntryPoint() + ", which jumps there"; joined++; any = true; }
        else if (getInstructionContaining(e.previous()) == null && getByte(e.previous()) != (byte) 0xcc) {
          AddressSetView body = new AddressSet(f.getBody()); removeFunction(f); clearListing(body);
          Address s = e; for (int k = 0; k < 15 && getInstructionContaining(s.previous()) == null && getByte(s.previous()) != (byte) 0xcc; k++) s = s.previous();
          disassemble(s); Function prev = getFunctionContaining(s.previous());
          if (prev != null) CreateFunctionCmd.fixupFunctionBody(currentProgram, prev, monitor);
          res = "taken away"; det = "no function begins there: the instructions were read from the middle of one; read again from " + s + (prev == null ? "" : " as part of the function at " + prev.getEntryPoint()); joined++; any = true;
        }
        else det = "nothing jumps or calls there";
        w.println("0x" + Long.toHexString(e.getOffset()) + "\tGhidra alone\t-\t" + res + "\t" + det);
      }
      // 2d. beginnings no list has, behind a table
      Listing L = currentProgram.getListing();
      for (long o = (g0 + 15) & ~15L; o <= g1; o += 16) {
        Address c = toAddr(o); if (getFunctionContaining(c) != null || getByte(c) == (byte) 0xcc) continue;
        CodeUnit u = L.getCodeUnitContaining(c); boolean unread = u instanceof Data && !((Data) u).isDefined();
        if (!u.getMinAddress().equals(c) || !(u instanceof Instruction || unread)) continue;
        CodeUnit pv = L.getCodeUnitContaining(c.previous()); boolean table = pv instanceof Data && ((Data) pv).isDefined();
        boolean end = pv instanceof Instruction && (((Instruction) pv).getFlowType().isTerminal() || ((Instruction) pv).getFlowType().isUnConditional() && ((Instruction) pv).getFlowType().isJump());
        if (!table && !end && getByte(c.previous()) != (byte) 0xcc) continue;
        String refs = dataRefs(c); if (refs.isEmpty() && !table) continue;
        String why = refs.isEmpty() ? BEHIND : BY_TABLE;
        if (!likely(c)) { w.println("0x" + Long.toHexString(o) + "\tno list\t-\tNOT MADE\t" + why.substring(FOUND.length() + 2) + (refs.isEmpty() ? "" : " (" + refs + ")") + "; but no function can be read there"); continue; }
        if (unread) disassemble(c);
        Function f = getInstructionAt(c) == null ? null : createFunction(c, null); if (f == null) continue;
        f.addTag(why); found++; any = true;
        w.println("0x" + Long.toHexString(o) + "\tno list\t-\tmade\t" + why.substring(FOUND.length() + 2) + (refs.isEmpty() ? "" : " (" + refs + ")"));
      }
    }
    // 2c. Ghidra's note of which bytes belong to a function can be stale (made before all the code was read): follow each function again
    for (Function f : fm.getFunctions(true)) {
      if (f.isThunk()) continue;
      long n = f.getBody().getNumAddresses();
      try { CreateFunctionCmd.fixupFunctionBody(currentProgram, f, monitor); } catch (Exception x) { println("BODY " + f.getEntryPoint() + " " + x); }
      if (f.getBody().getNumAddresses() != n) refit++;
    }
    println("STARTS after the analysis: made_or_had=" + (had + made) + " notmade=" + bad + " notasked=" + skipped + " extra_functions_removed=" + joined + " found_that_no_list_has=" + found + " bodies_changed=" + refit);
    if (any) analyzeChanges(currentProgram);   // let the analysis follow the code that is new
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
