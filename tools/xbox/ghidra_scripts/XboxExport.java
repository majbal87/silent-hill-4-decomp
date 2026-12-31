// Writes out what Ghidra has of the Xbox program: functions.tsv (every function), blocks.tsv (the memory, for the check against the program
// file), problems.tsv (the places Ghidra marked as errors), outside.tsv (what stands in the game's range outside every function and is
// neither filler nor a table Ghidra knows) and c/<address>.c, Ghidra's C text of each function of the game's range.
// Arguments: output folder, ranges.tsv.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.app.decompiler.parallel.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.*;
public class XboxExport extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs(); File out = new File(a[0]); File c = new File(out, "c"); c.mkdirs();
    List<long[]> rg = new ArrayList<>(); List<String> kind = new ArrayList<>();
    for (String l : Files.readAllLines(Paths.get(a[1]))) { String[] p = l.split("\t"); if (p[0].equals("first")) continue; rg.add(new long[] {Long.decode(p[0]), Long.decode(p[1])}); kind.add(p[2]); }
    try (PrintWriter w = new PrintWriter(new File(out, "blocks.tsv"))) {
      w.println("name\tfirst\tlast\tin_the_file\trights\tsha1");
      for (MemoryBlock b : currentProgram.getMemory().getBlocks()) {
        String h = "";
        if (b.isInitialized()) { byte[] d = new byte[(int) b.getSize()]; b.getBytes(b.getStart(), d); StringBuilder s = new StringBuilder(); for (byte x : MessageDigest.getInstance("SHA-1").digest(d)) s.append(String.format("%02x", x)); h = s.toString(); }
        w.println(b.getName() + "\t0x" + b.getStart() + "\t0x" + b.getEnd() + "\t" + b.isInitialized() + "\t" + (b.isRead() ? "r" : "") + (b.isWrite() ? "w" : "") + (b.isExecute() ? "x" : "") + "\t" + h);
      }
    }
    try (PrintWriter w = new PrintWriter(new File(out, "problems.tsv"))) {   // what Ghidra could not read: its own notes of errors
      w.println("address\tkind\tnote");
      for (Iterator<Bookmark> it = currentProgram.getBookmarkManager().getBookmarksIterator(BookmarkType.ERROR); it.hasNext();) { Bookmark b = it.next(); w.println("0x" + b.getAddress() + "\t" + b.getCategory() + "\t" + b.getComment().replaceAll("\\s", " ")); }
    }
    // outside.tsv: what stands in the game's range outside every function and is neither filler nor data Ghidra knows (a table, say)
    try (PrintWriter w = new PrintWriter(new File(out, "outside.tsv"))) {
      w.println("first\tbytes\tkind\tbegins_with\tbehind_function\treferred_to_from");
      Listing L = currentProgram.getListing();
      for (int i = 0; i < rg.size(); i++) {
        if (!kind.get(i).equals("game")) continue;
        Address at = toAddr(rg.get(i)[0]), end = toAddr(rg.get(i)[1]);
        while (at.compareTo(end) <= 0) {
          CodeUnit u = L.getCodeUnitContaining(at); boolean code = u instanceof Instruction, unread = u instanceof Data && !((Data) u).isDefined();
          if (getFunctionContaining(at) != null || !(code || unread) || (unread && getByte(at) == (byte) 0xcc)) { at = u.getMaxAddress().next(); continue; }
          Address s = at; int len = 0; StringBuilder hex = new StringBuilder();
          while (at.compareTo(end) <= 0 && getFunctionContaining(at) == null) {   // the run goes on while the kind stays the same
            u = L.getCodeUnitContaining(at); boolean c2 = u instanceof Instruction, u2 = u instanceof Data && !((Data) u).isDefined() && getByte(at) != (byte) 0xcc;
            if (code ? !c2 : !u2) break;
            for (Address q = at; q.compareTo(u.getMaxAddress()) <= 0 && hex.length() < 24; q = q.next()) hex.append(String.format("%02x", getByte(q)));
            len += u.getLength(); at = u.getMaxAddress().next();
          }
          StringBuilder refs = new StringBuilder(); for (Reference r : getReferencesTo(s)) if (refs.length() < 60) refs.append((refs.length() == 0 ? "" : " ") + r.getFromAddress());
          Function fb = getFunctionBefore(s);
          w.println("0x" + s + "\t" + len + "\t" + (code ? "instructions" : "not read") + "\t" + hex + "\t" + (fb == null ? "" : fb.getEntryPoint() + " " + fb.getName(true)) + "\t" + refs);
        }
      }
    }
    List<Function> all = new ArrayList<>(), game = new ArrayList<>();
    try (PrintWriter w = new PrintWriter(new File(out, "functions.tsv"))) {
      w.println("address\tname\tsize\tkind\tnamed_by\tthunk\tcallers\tcallees\tcaller_list\tcallee_list");
      for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
        long at = f.getEntryPoint().getOffset(); String k = "other";
        for (int i = 0; i < rg.size(); i++) if (rg.get(i)[0] <= at && at <= rg.get(i)[1]) k = kind.get(i);
        all.add(f); if (k.equals("game")) game.add(f);
        Set<String> in = new TreeSet<>(), to = new TreeSet<>();
        for (Function g : f.getCallingFunctions(monitor)) in.add(g.getEntryPoint().toString());
        for (Function g : f.getCalledFunctions(monitor)) to.add(g.isExternal() ? "XBOXKRNL:" + g.getName() : g.getEntryPoint().toString());
        w.println(f.getEntryPoint() + "\t" + f.getName(true) + "\t" + f.getBody().getNumAddresses() + "\t" + k + "\t" + f.getSymbol().getSource() + "\t" + f.isThunk()
          + "\t" + in.size() + "\t" + to.size() + "\t" + String.join(" ", in) + "\t" + String.join(" ", to));
      }
    }
    final int[] n = new int[2];
    DecompilerCallback<Void> cb = new DecompilerCallback<Void>(currentProgram, d -> { d.toggleCCode(true); d.setOptions(new DecompileOptions()); }) {
      public Void process(DecompileResults r, ghidra.util.task.TaskMonitor m) throws Exception {
        boolean ok = r.decompileCompleted() && r.getDecompiledFunction() != null;
        synchronized (n) { n[ok ? 0 : 1]++; }
        if (ok) try (PrintWriter w = new PrintWriter(new File(c, r.getFunction().getEntryPoint() + ".c"))) { w.print(r.getDecompiledFunction().getC()); }
        else println("FAILED " + r.getFunction().getEntryPoint() + " " + r.getErrorMessage());
        return null;
      }};
    cb.setTimeout(60);
    try { ParallelDecompiler.decompileFunctions(cb, game, monitor); } finally { cb.dispose(); }
    println("EXPORT functions=" + all.size() + " game=" + game.size() + " decompiled=" + n[0] + " failed=" + n[1]);
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
