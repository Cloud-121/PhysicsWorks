// Exports the hand-made parts of a Ghidra program (user-defined function names, signatures,
// labels and plate comments) to the PhysicsWorks symbols format, so names given in a worker's
// Ghidra/REA session can be merged into ghidra/symbols.txt.
//
// Output lines:  address | kind | name | signature | comment
//
// Headless:
//   analyzeHeadless /tmp/proj export -import <checkpoint.gzf> -noanalysis \
//     -scriptPath <PhysicsWorks>/ghidra/scripts -postScript PhysicsWorksExport.java <out.txt> \
//     -deleteProject
// GUI: Script Manager > PhysicsWorks > PhysicsWorksExport.java (asks for the output file).
//@category PhysicsWorks
//@author PhysicsWorks

import java.io.File;
import java.io.PrintWriter;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolType;

public class PhysicsWorksExport extends GhidraScript {

	private static final class Row implements Comparable<Row> {
		final long offset;
		final String line;

		Row(long offset, String line) {
			this.offset = offset;
			this.line = line;
		}

		@Override
		public int compareTo(Row o) {
			int c = Long.compareUnsigned(offset, o.offset);
			return c != 0 ? c : line.compareTo(o.line);
		}
	}

	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		File out = args.length > 0 ? new File(args[0])
				: askFile("PhysicsWorks symbols output", "Export");

		List<Row> rows = new ArrayList<>();
		int functions = 0;
		int labels = 0;

		for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
			monitor.checkCancelled();
			if (f.isExternal() || f.isThunk()) {
				continue;
			}
			Symbol s = f.getSymbol();
			if (s.getSource() != SourceType.USER_DEFINED) {
				// DEFAULT (FUN_...), ANALYSIS (FunctionID, demangler) and IMPORTED (PE loader:
				// entry, _guard_*) names all come back by themselves on a fresh import.
				continue;
			}
			String sig = f.getSignatureSource() == SourceType.USER_DEFINED
					? f.getSignature().getPrototypeString()
					: "";
			String comment = f.getComment();
			if (comment == null) {
				comment = getPlateComment(f.getEntryPoint());
			}
			rows.add(row(f.getEntryPoint(), "function", s.getName(true), sig, comment));
			functions++;
		}

		for (Symbol s : currentProgram.getSymbolTable().getAllSymbols(true)) {
			monitor.checkCancelled();
			if (s.getSymbolType() != SymbolType.LABEL || s.getSource() != SourceType.USER_DEFINED ||
				s.isExternal() || !s.getAddress().isMemoryAddress()) {
				continue;
			}
			Data d = getDataAt(s.getAddress());
			String kind = (d != null && d.isDefined()) ? "data" : "label";
			rows.add(row(s.getAddress(), kind, s.getName(true), "", getEOLComment(s.getAddress())));
			labels++;
		}

		rows.sort(null);
		try (PrintWriter w = new PrintWriter(out, StandardCharsets.UTF_8)) {
			w.println("# PhysicsWorks symbols exported from Ghidra program: " + currentProgram.getName());
			String sha = currentProgram.getExecutableSHA256();
			w.println("# sha256: " + (sha == null ? "unknown" : sha.toLowerCase()));
			w.println("# address | kind | name | signature | comment");
			for (Row r : rows) {
				w.println(r.line);
			}
		}
		println(String.format("PhysicsWorksExport: %d functions, %d labels -> %s", functions, labels,
			out.getAbsolutePath()));
	}

	private Row row(Address a, String kind, String name, String sig, String comment) {
		String line = String.format("0x%x | %s | %s | %s | %s", a.getOffset(), kind, clean(name),
			clean(sig), clean(ownComment(comment)));
		return new Row(a.getOffset(), line.stripTrailing());
	}

	/** Drops the lines PhysicsWorksApply wrote, so applied notes don't come back as new input. */
	private static String ownComment(String c) {
		if (c == null) {
			return "";
		}
		for (String l : c.split("\\R")) {
			if (!l.startsWith("PhysicsWorks: ") && !l.isBlank()) {
				return l;
			}
		}
		return "";
	}

	private static String clean(String s) {
		if (s == null) {
			return "";
		}
		String first = s.strip().split("\\R", 2)[0];
		first = first.replace('|', '/').strip();
		return first.length() > 300 ? first.substring(0, 300) : first;
	}
}
