// Apply a symbol table, symbols/EMONKEY/ or symbols/CMONKEY/, to a fresh Ghidra import of that EXE.
//
// Reads functions.csv (entry,name) and data.csv (address,length,label) from the chosen directory. Every
// function entry is disassembled and made a function if it is not one yet, then named; every data
// address gets its label. A name "Unit.Name" (the Turbo Pascal runtime's, e.g. System.SCopy) goes in
// a namespace "Unit". Names are applied as SourceType.IMPORTED and replace whatever name is there.
//
// The addresses assume Ghidra's default MZ load at segment 1000 (DGROUP is then 1a0e, or 19cb in CMONKEY), which is what
// a plain import with default options gives.
//
// Usage: copy this file into a Ghidra script directory (e.g. ~/ghidra_scripts), open EMONKEY.EXE (or CMONKEY.EXE),
// run ImportSymbols and pick the repository's symbols/EMONKEY/ (or symbols/CMONKEY/) directory. Run auto-analysis first or after;
// either order works. Headless:
//   analyzeHeadless PROJDIR PROJ -import EMONKEY.EXE -scriptPath DIR -postScript ImportSymbols.java SYMBOLS_DIR
//
// The script fails (and changes nothing) if an address is outside the program's memory or a row is
// malformed, which is what happens when the program was loaded at another base.
//@category Super Kof

import java.io.File;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.List;

import ghidra.app.cmd.disassemble.DisassembleCommand;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Namespace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolTable;

public class ImportSymbols extends GhidraScript {

    private record Row(Address addr, String name, int line) {}

    @Override
    protected void run() throws Exception {
        File dir;
        String[] args = getScriptArgs();
        if (args.length > 0) {
            dir = new File(args[0]);
        }
        else {
            dir = askDirectory("The repository's symbols/EMONKEY/ or symbols/CMONKEY/ directory", "Use");
        }

        List<Row> functions = read(new File(dir, "functions.csv"), "entry,name");
        List<Row> data = read(new File(dir, "data.csv"), "address,length,label");

        // Check everything before changing anything.
        List<String> bad = new ArrayList<>();
        for (Row r : concat(functions, data)) {
            if (!currentProgram.getMemory().contains(r.addr())) {
                bad.add("line " + r.line() + ": " + r.addr() + " " + r.name() + " is outside the program's memory");
            }
        }
        if (!bad.isEmpty()) {
            bad.forEach(this::printerr);
            throw new IllegalStateException(bad.size() + " address(es) outside memory: is this EMONKEY.EXE "
                + "loaded at segment 1000?");
        }

        SymbolTable st = currentProgram.getSymbolTable();
        int created = 0;
        for (Row r : functions) {
            Function f = getFunctionAt(r.addr());
            if (f == null) {
                if (getInstructionAt(r.addr()) == null) {
                    new DisassembleCommand(r.addr(), null, true).applyTo(currentProgram, monitor);
                }
                f = createFunction(r.addr(), null);
                if (f == null) {
                    throw new IllegalStateException("line " + r.line() + ": could not create a function at "
                        + r.addr());
                }
                created++;
            }
            f.setParentNamespace(namespaceOf(r.name()));
            f.setName(baseName(r.name()), SourceType.IMPORTED);
        }

        for (Row r : data) {
            Namespace ns = namespaceOf(r.name());
            Symbol s = st.createLabel(r.addr(), baseName(r.name()), ns, SourceType.IMPORTED);
            s.setPrimary();
        }

        println(String.format("ImportSymbols: %d functions named (%d created), %d data labels",
            functions.size(), created, data.size()));
    }

    private List<Row> read(File f, String header) throws Exception {
        List<String> lines = Files.readAllLines(f.toPath());
        if (lines.isEmpty() || !lines.get(0).strip().equals(header)) {
            throw new IllegalStateException(f + ": expected the header " + header);
        }
        List<Row> rows = new ArrayList<>();
        for (int i = 1; i < lines.size(); i++) {
            String line = lines.get(i).strip();
            if (line.isEmpty()) {
                continue;
            }
            String[] cols = line.split(",", -1);
            if (cols.length != header.split(",").length || line.contains("\"")) {
                throw new IllegalStateException(f + " line " + (i + 1) + ": malformed row: " + line);
            }
            Address a = currentProgram.getAddressFactory().getAddress(cols[0]);
            if (a == null) {
                throw new IllegalStateException(f + " line " + (i + 1) + ": bad address " + cols[0]);
            }
            rows.add(new Row(a, cols[cols.length - 1], i + 1));
        }
        return rows;
    }

    private Namespace namespaceOf(String name) throws Exception {
        int dot = name.indexOf('.');
        if (dot < 0) {
            return currentProgram.getGlobalNamespace();
        }
        String ns = name.substring(0, dot);
        Namespace existing = currentProgram.getSymbolTable().getNamespace(ns, currentProgram.getGlobalNamespace());
        if (existing != null) {
            return existing;
        }
        return currentProgram.getSymbolTable().createNameSpace(null, ns, SourceType.IMPORTED);
    }

    private static String baseName(String name) {
        int dot = name.indexOf('.');
        if (dot < 0) {
            return name;
        }
        return name.substring(dot + 1);
    }

    private static List<Row> concat(List<Row> a, List<Row> b) {
        List<Row> all = new ArrayList<>(a);
        all.addAll(b);
        return all;
    }
}
