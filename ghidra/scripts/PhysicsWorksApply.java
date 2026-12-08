// Applies the PhysicsWorks Ghidra config to the current program:
//   * ghidra/types/*.h  -> parsed as C into the program's data types (category /PhysicsWorks)
//   * ghidra/symbols.txt -> function names (Class::method creates namespaces), function
//                           signatures, data/labels and plate comments
// Safe to re-run; it only sets names, signatures, comments and types. It refuses to run on a
// different stormworks64.exe build (SHA-256 mismatch) unless given the "force" argument.
//
// Headless (fresh import, then apply):
//   analyzeHeadless /path/to/proj stormworks -import stormworks64.exe \
//     -scriptPath <PhysicsWorks>/ghidra/scripts -postScript PhysicsWorksApply.java <PhysicsWorks>/ghidra
// GUI: Script Manager > PhysicsWorks > PhysicsWorksApply.java, then pick the ghidra/ folder.
//@category PhysicsWorks
//@author PhysicsWorks

import java.io.ByteArrayInputStream;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Arrays;
import java.util.List;
import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import ghidra.app.cmd.function.ApplyFunctionSignatureCmd;
import ghidra.app.cmd.function.FunctionRenameOption;
import ghidra.app.script.GhidraScript;
import ghidra.app.services.DataTypeManagerService;
import ghidra.app.util.NamespaceUtils;
import ghidra.app.util.cparser.C.CParser;
import ghidra.app.util.cparser.C.CParserUtils;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.FunctionDefinitionDataType;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Namespace;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;

public class PhysicsWorksApply extends GhidraScript {

	private static final Pattern SHA_LINE = Pattern.compile("^#\\s*sha256:\\s*([0-9a-fA-F]{64})");
	/** Prefix of the comment lines this script writes; PhysicsWorksExport skips them. */
	static final String MARK = "PhysicsWorks: ";
	private static final Pattern NAME_BEFORE_PAREN =
		Pattern.compile("[A-Za-z_~][A-Za-z0-9_]*(?:::[A-Za-z_~][A-Za-z0-9_]*)*\\s*\\(");
	private static final Pattern CALLING_CONVENTION =
		Pattern.compile("\\b__(?:fastcall|thiscall|stdcall|cdecl|vectorcall)\\b");

	private int created, renamed, sigOk, sigFailed, labels, comments, skipped;

	@Override
	protected void run() throws Exception {
		String[] args = getScriptArgs();
		File dir = args.length > 0 ? new File(args[0])
				: askDirectory("PhysicsWorks ghidra/ folder", "Apply");
		boolean force = Arrays.asList(args).contains("force");

		File symbols = new File(dir, "symbols.txt");
		if (!symbols.isFile()) {
			printerr("PhysicsWorksApply: missing " + symbols.getAbsolutePath());
			return;
		}
		List<String> lines = Files.readAllLines(symbols.toPath(), StandardCharsets.UTF_8);
		if (!checkHash(lines, force)) {
			return;
		}
		applyTypes(new File(dir, "types"));
		for (String line : lines) {
			monitor.checkCancelled();
			applyLine(line);
		}
		println(String.format(
			"PhysicsWorksApply: functions created %d, renamed %d; signatures applied %d, failed %d; " +
				"labels %d; comments %d; skipped %d",
			created, renamed, sigOk, sigFailed, labels, comments, skipped));
	}

	private boolean checkHash(List<String> lines, boolean force) {
		String want = null;
		for (String line : lines) {
			Matcher m = SHA_LINE.matcher(line);
			if (m.find()) {
				want = m.group(1).toLowerCase(Locale.ROOT);
				break;
			}
		}
		String have = currentProgram.getExecutableSHA256();
		if (want == null || have == null || want.equalsIgnoreCase(have)) {
			return true;
		}
		printerr("PhysicsWorksApply: this program's SHA-256 is " + have.toLowerCase(Locale.ROOT) +
			" but symbols.txt was written for " + want + ". Addresses would be wrong on a different " +
			"game build. Re-run with the 'force' argument to apply anyway.");
		return force;
	}

	private void applyTypes(File typesDir) throws Exception {
		File[] headers = typesDir.listFiles((d, n) -> n.endsWith(".h"));
		if (headers == null || headers.length == 0) {
			return;
		}
		Arrays.sort(headers);
		StringBuilder src = new StringBuilder();
		for (File h : headers) {
			src.append("\n/* ---- ").append(h.getName()).append(" ---- */\n");
			src.append(Files.readString(h.toPath(), StandardCharsets.UTF_8)).append('\n');
		}
		CParser parser = new CParser(currentProgram.getDataTypeManager(), true, null);
		parser.setParseFileName("PhysicsWorks");
		try {
			parser.parse(new ByteArrayInputStream(src.toString().getBytes(StandardCharsets.UTF_8)));
			println("PhysicsWorksApply: parsed " + headers.length + " type header(s)");
		}
		catch (Exception e) {
			printerr("PhysicsWorksApply: type headers failed to parse: " + e.getMessage());
		}
		String msgs = parser.getParseMessages();
		if (msgs != null && !msgs.isBlank()) {
			println("PhysicsWorksApply: C parser messages:\n" + msgs.strip());
		}
	}

	private void applyLine(String raw) throws Exception {
		String line = raw.strip();
		if (line.isEmpty() || line.startsWith("#")) {
			return;
		}
		String[] f = line.split("\\|", 5);
		String[] p = new String[5];
		for (int i = 0; i < 5; i++) {
			p[i] = i < f.length ? f[i].strip() : "";
		}
		Address addr;
		try {
			addr = toAddr(p[0]);
		}
		catch (Exception e) {
			addr = null;
		}
		if (addr == null || p[2].isEmpty()) {
			skip(line, "bad address or empty name");
			return;
		}
		String kind = p[1].toLowerCase(Locale.ROOT);
		if (kind.equals("function")) {
			applyFunction(addr, p[2], p[3], p[4], line);
		}
		else if (kind.equals("data") || kind.equals("label")) {
			applyLabel(addr, p[2], p[4], line);
		}
		else {
			skip(line, "unknown kind '" + p[1] + "'");
		}
	}

	private Namespace namespaceFor(String qualified) throws Exception {
		int i = qualified.lastIndexOf("::");
		if (i <= 0) {
			return currentProgram.getGlobalNamespace();
		}
		return NamespaceUtils.createNamespaceHierarchy(qualified.substring(0, i), null, currentProgram,
			SourceType.USER_DEFINED);
	}

	private static String baseName(String qualified) {
		int i = qualified.lastIndexOf("::");
		return i < 0 ? qualified : qualified.substring(i + 2);
	}

	private void applyFunction(Address addr, String name, String sig, String comment, String line)
			throws Exception {
		Function fn = getFunctionAt(addr);
		if (fn == null) {
			Function outer = getFunctionContaining(addr);
			if (outer != null) {
				skip(line, "inside existing function " + outer.getName(true));
				return;
			}
			fn = createFunction(addr, null);
			if (fn == null) {
				skip(line, "could not create a function here");
				return;
			}
			created++;
		}
		Namespace ns = namespaceFor(name);
		String base = baseName(name);
		Symbol s = fn.getSymbol();
		if (!s.getName().equals(base) || !s.getParentNamespace().equals(ns) ||
			s.getSource() != SourceType.USER_DEFINED) {
			try {
				s.setNameAndNamespace(base, ns, SourceType.USER_DEFINED);
				renamed++;
			}
			catch (Exception e) {
				skip(line, "rename failed: " + e.getMessage());
				return;
			}
		}
		if (!sig.isEmpty()) {
			applySignature(addr, sig, line);
		}
		String oldPlate = getPlateComment(addr);
		String plate = mergeComment(oldPlate, comment);
		if (!plate.equals(oldPlate == null ? "" : oldPlate)) {
			setPlateComment(addr, plate.isEmpty() ? null : plate);
			comments++;
		}
	}

	/**
	 * Keeps every comment line that isn't ours and replaces our line (the one starting with
	 * MARK), so re-running after the evidence changed doesn't pile up old versions and never
	 * drops a comment somebody wrote by hand.
	 */
	static String mergeComment(String existing, String ours) {
		StringBuilder sb = new StringBuilder();
		if (existing != null) {
			for (String l : existing.split("\\R")) {
				if (!l.startsWith(MARK)) {
					if (sb.length() > 0) {
						sb.append('\n');
					}
					sb.append(l);
				}
			}
		}
		if (!ours.isEmpty()) {
			if (sb.length() > 0) {
				sb.append('\n');
			}
			sb.append(MARK).append(ours);
		}
		return sb.toString();
	}

	private void applySignature(Address addr, String sig, String line) {
		// The name column is authoritative; parse the prototype under a temporary name.
		Matcher m = NAME_BEFORE_PAREN.matcher(sig);
		String text = m.find() ? sig.substring(0, m.start()) + "pw_sig_tmp(" + sig.substring(m.end())
				: sig;
		try {
			FunctionDefinitionDataType fdt =
				CParserUtils.parseSignature((DataTypeManagerService) null, currentProgram, text, false);
			if (fdt == null) {
				throw new IllegalArgumentException("not a function prototype");
			}
			boolean keepConvention = !CALLING_CONVENTION.matcher(sig).find();
			ApplyFunctionSignatureCmd cmd = new ApplyFunctionSignatureCmd(addr, fdt,
				SourceType.USER_DEFINED, keepConvention, FunctionRenameOption.NO_CHANGE);
			if (cmd.applyTo(currentProgram, monitor)) {
				sigOk++;
			}
			else {
				sigFailed++;
				printerr("PhysicsWorksApply: signature not applied (" + cmd.getStatusMsg() + "): " + line);
			}
		}
		catch (Exception e) {
			sigFailed++;
			printerr("PhysicsWorksApply: signature did not parse (" + e.getMessage() + "): " + line);
		}
	}

	private void applyLabel(Address addr, String name, String comment, String line) throws Exception {
		Namespace ns = namespaceFor(name);
		String base = baseName(name);
		for (Symbol s : currentProgram.getSymbolTable().getSymbols(addr)) {
			if (s.getName().equals(base) && s.getParentNamespace().equals(ns)) {
				if (!s.isPrimary()) {
					s.setPrimary();
				}
				setComment(addr, comment);
				return;
			}
		}
		try {
			createLabel(addr, base, ns, true, SourceType.USER_DEFINED);
			labels++;
			setComment(addr, comment);
		}
		catch (Exception e) {
			skip(line, "label failed: " + e.getMessage());
		}
	}

	private void setComment(Address addr, String comment) {
		String old = getEOLComment(addr);
		String eol = mergeComment(old, comment);
		if (!eol.equals(old == null ? "" : old)) {
			setEOLComment(addr, eol.isEmpty() ? null : eol);
			comments++;
		}
	}

	private void skip(String line, String why) {
		skipped++;
		printerr("PhysicsWorksApply: skipped (" + why + "): " + line);
	}
}
