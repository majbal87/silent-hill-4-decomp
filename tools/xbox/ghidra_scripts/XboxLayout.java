// Runs before Ghidra's analysis of the Xbox program: makes Ghidra's memory equal to the program's sections, puts the Xbox header at 0x10000
// and names the kernel imports; it also switches off one guess of the analysis (see the end). Arguments: pe|raw, default.xbe, sections.tsv, kernel.tsv (both written by tools/xbox/ghidra.py).
//   pe   the program came in as a Windows program file that ghidra.py wrote: the sections are there; they get their Xbox names and rights
//   raw  the program came in as plain bytes: every block is laid out here from the file
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.*;
import ghidra.program.model.data.PointerDataType;
import ghidra.program.model.mem.*;
import ghidra.program.model.symbol.*;
import java.io.ByteArrayInputStream;
import java.nio.file.*;
import java.util.*;
public class XboxLayout extends GhidraScript {
  public void run() throws Exception {
    String[] a = getScriptArgs(); boolean raw = a[0].equals("raw"); byte[] xbe = Files.readAllBytes(Paths.get(a[1]));
    Memory mem = currentProgram.getMemory(); int hdr = 0, entry = 0;
    if (raw) for (MemoryBlock b : mem.getBlocks()) mem.removeBlock(b, monitor);
    for (String l : Files.readAllLines(Paths.get(a[2]))) {
      String[] p = l.split("\t", -1); if (p[0].equals("name")) continue;
      long va = Long.decode(p[1]), vs = Long.decode(p[2]); int ra = Integer.decode(p[3]), rs = Integer.decode(p[4]); String rights = p[5];
      if (p[0].equals("(header)")) { hdr = rs; continue; }
      if (p[0].equals("(entry)")) { entry = (int) va; continue; }
      if (raw) {
        if (rs > 0) mem.createInitializedBlock(p[0], toAddr(va), new ByteArrayInputStream(xbe, ra, rs), rs, monitor, false);
        if (vs > rs) mem.createUninitializedBlock(p[0], toAddr(va + rs), vs - rs, false);
      }
      else {   // the Windows loader fills a section up to the next one with zeros that are in no file: cut the block to the section's true sizes
        MemoryBlock b = mem.getBlock(toAddr(va)); if (b == null || b.getStart().getOffset() != va) throw new RuntimeException("no block begins at " + Long.toHexString(va) + " for " + p[0]);
        if (b.getEnd().getOffset() > va + vs - 1) { mem.split(b, toAddr(va + vs)); mem.removeBlock(mem.getBlock(toAddr(va + vs)), monitor); b = mem.getBlock(toAddr(va)); }
        if (vs > rs) { mem.split(b, toAddr(va + rs)); mem.convertToUninitialized(mem.getBlock(toAddr(va + rs))); }
      }
      for (long at : new long[] {va, va + rs}) {   // the part that is in the file, and the part that is only in memory
        if (at == va + rs && vs <= rs) continue;
        MemoryBlock b = mem.getBlock(toAddr(at)); if (b == null) throw new RuntimeException("no memory at " + Long.toHexString(at) + " for " + p[0]);
        b.setName(p[0]); b.setPermissions(rights.contains("r"), rights.contains("w"), rights.contains("x"));
      }
    }
    // the first page: the Windows loader put the work file's own header there; the Xbox has its header at this place
    MemoryBlock h = mem.getBlock(toAddr(0x10000)); if (h != null) mem.removeBlock(h, monitor);
    h = mem.createInitializedBlock("XBEH", toAddr(0x10000), new ByteArrayInputStream(xbe, 0, hdr), hdr, monitor, false); h.setPermissions(true, false, false);
    h.setComment("the Xbox program's header");
    SymbolTable st = currentProgram.getSymbolTable(); Address e = toAddr(Integer.toUnsignedLong(entry));
    if (!st.isExternalEntryPoint(e)) st.addExternalEntryPoint(e);
    if (getSymbolAt(e) == null || getSymbolAt(e).getSource() == SourceType.DEFAULT) createLabel(e, "entry", true, SourceType.IMPORTED);
    // kernel imports: each slot of the table holds a number in the file; the kernel puts the address there when the program is loaded
    ExternalManager xm = currentProgram.getExternalManager(); ReferenceManager rm = currentProgram.getReferenceManager(); int n = 0;
    for (String l : Files.readAllLines(Paths.get(a[3]))) {
      String[] p = l.split("\t"); if (p[0].equals("slot")) continue;
      Address s = toAddr(Long.decode(p[0])); String name = p[2];
      clearListing(s, s.add(3)); createData(s, PointerDataType.dataType); rm.removeAllReferencesFrom(s);
      if (p[3].equals("function")) xm.addExtFunction("XBOXKRNL", name, null, SourceType.IMPORTED); else xm.addExtLocation("XBOXKRNL", name, null, SourceType.IMPORTED);
      rm.addExternalReference(s, "XBOXKRNL", name, null, SourceType.IMPORTED, 0, RefType.DATA);
      createLabel(s, "__imp_" + name, true, SourceType.IMPORTED);
      setEOLComment(s, "kernel import number " + p[1] + (p[3].equals("function") ? "" : " (a variable of the kernel)") + "; the name is not in the file, it is from the public list of numbers");
      n++;
    }
    // Ghidra's guess "this function never returns" is switched off: where it guessed wrong, it took the code behind every call of such a
    // function for dead and threw whole functions away (six functions the map has were lost that way in a trial run)
    setAnalysisOption(currentProgram, "Non-Returning Functions - Discovered", "false");
    println("LAYOUT " + a[0] + " blocks=" + mem.getBlocks().length + " kernel=" + n);
  }
}
/* Silent Hill 4 PC and Xbox decompilation by Majbal87. For Majbal87's contributions only, see COPYRIGHT.md (GPLv3, section 7(b)). */
