// Export Ghidra's mechanical C drafts for the game-owned entries selected by
// `qmajik-recomp census`.  These files are inputs to source recovery; they are
// deliberately not described as compiling or verified Turbo C.
// @category QMajik

import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

import com.google.gson.Gson;
import com.google.gson.GsonBuilder;
import com.google.gson.JsonArray;
import com.google.gson.JsonElement;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;

import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.FunctionManager;
import ghidra.program.model.listing.Program;

public class ExportTurboCDrafts extends GhidraScript {
    private static final int CALLGRAPH_TO_GHIDRA_SEGMENT_DELTA = 0x7f0;
    private static final int DECOMPILE_TIMEOUT_SECONDS = 60;

    private static final class Candidate {
        String entry;
        long imageOffset;
        Address address;
        Function function;
        String status;
        String message;
        String output;
    }

    private static String clean(String value) {
        return value == null ? "" : value.replace('\t', ' ').replace('\n', ' ');
    }

    private Address translateAddress(String entry) {
        String[] parts = entry.split(":", 2);
        if (parts.length != 2) {
            return null;
        }
        try {
            int segment = Integer.parseUnsignedInt(parts[0], 16);
            int offset = Integer.parseUnsignedInt(parts[1], 16);
            String ghidra = String.format("%04X:%04X",
                segment + CALLGRAPH_TO_GHIDRA_SEGMENT_DELTA, offset);
            return currentProgram.getAddressFactory().getAddress(ghidra);
        }
        catch (NumberFormatException error) {
            return null;
        }
    }

    private List<Candidate> loadCandidates(Path censusPath) throws IOException {
        JsonObject root;
        try (BufferedReader reader = Files.newBufferedReader(censusPath, StandardCharsets.UTF_8)) {
            root = JsonParser.parseReader(reader).getAsJsonObject();
        }
        List<Candidate> candidates = new ArrayList<>();
        JsonArray functions = root.getAsJsonArray("functions");
        for (JsonElement element : functions) {
            JsonObject object = element.getAsJsonObject();
            if (!"source_recovery_required".equals(object.get("owner").getAsString())) {
                continue;
            }
            Candidate candidate = new Candidate();
            candidate.entry = object.get("entry").getAsString();
            candidate.imageOffset = object.get("image_offset").getAsLong();
            candidate.address = translateAddress(candidate.entry);
            candidates.add(candidate);
        }
        candidates.sort(Comparator.comparingLong(candidate -> candidate.imageOffset));
        return candidates;
    }

    private void resolveFunctions(List<Candidate> candidates) throws Exception {
        FunctionManager functions = currentProgram.getFunctionManager();
        for (Candidate candidate : candidates) {
            if (candidate.address == null || !currentProgram.getMemory().contains(candidate.address)) {
                candidate.status = "unresolved_address";
                candidate.message = "translated address is not in the loaded executable";
                continue;
            }

            Function function = functions.getFunctionAt(candidate.address);
            if (function != null) {
                candidate.function = function;
                candidate.status = "function_entry";
                continue;
            }

            function = functions.getFunctionContaining(candidate.address);
            if (function != null) {
                candidate.function = function;
                candidate.status = "inside_function";
                candidate.message = "call-graph candidate is covered by an existing function";
                continue;
            }

            if (currentProgram.getListing().getInstructionAt(candidate.address) == null) {
                disassemble(candidate.address);
            }
            try {
                function = createFunction(candidate.address,
                    String.format("qma_%05x", candidate.imageOffset));
            }
            catch (Exception error) {
                candidate.status = "unresolved_function";
                candidate.message = clean(error.getMessage());
                continue;
            }
            if (function == null) {
                candidate.status = "unresolved_function";
                candidate.message = "Ghidra could not create a function at this candidate";
                continue;
            }
            candidate.function = function;
            candidate.status = "created_function";
        }
    }

    private Map<Function, List<Candidate>> groupByFunction(List<Candidate> candidates) {
        Map<Function, List<Candidate>> grouped = new LinkedHashMap<>();
        for (Candidate candidate : candidates) {
            if (candidate.function != null) {
                grouped.computeIfAbsent(candidate.function, ignored -> new ArrayList<>())
                    .add(candidate);
            }
        }
        return grouped;
    }

    private void clearInferredNoReturnFlags() {
        FunctionIterator functions = currentProgram.getFunctionManager().getFunctions(true);
        while (functions.hasNext()) {
            Function function = functions.next();
            if (function.hasNoReturn()) {
                function.setNoReturn(false);
            }
        }
    }

    private void exportFunctions(Path outputDirectory, Map<Function, List<Candidate>> grouped)
            throws Exception {
        DecompileOptions options = new DecompileOptions();
        DecompInterface decompiler = new DecompInterface();
        decompiler.setOptions(options);
        decompiler.toggleCCode(true);
        decompiler.toggleSyntaxTree(true);
        decompiler.setSimplificationStyle("decompile");
        if (!decompiler.openProgram(currentProgram)) {
            throw new IOException("cannot initialize decompiler: " + decompiler.getLastMessage());
        }

        try {
            for (Map.Entry<Function, List<Candidate>> item : grouped.entrySet()) {
                monitor.checkCancelled();
                Function function = item.getKey();
                List<Candidate> candidates = item.getValue();
                long representativeOffset = candidates.stream()
                    .mapToLong(candidate -> candidate.imageOffset).min().orElseThrow();
                String filename = String.format("qma_%05x.c", representativeOffset);
                Path output = outputDirectory.resolve(filename);
                DecompileResults result;
                try {
                    result = decompiler.decompileFunction(
                        function, DECOMPILE_TIMEOUT_SECONDS, monitor);
                }
                catch (Throwable error) {
                    String message = clean(error.toString());
                    for (Candidate candidate : candidates) {
                        candidate.status = "decompile_failed";
                        candidate.message = message;
                    }
                    decompiler.resetDecompiler();
                    continue;
                }

                if (!result.decompileCompleted() || result.getDecompiledFunction() == null) {
                    String message = clean(result.getErrorMessage());
                    for (Candidate candidate : candidates) {
                        candidate.status = "decompile_failed";
                        candidate.message = message;
                    }
                    continue;
                }

                StringBuilder source = new StringBuilder();
                source.append("/*\n");
                source.append(" * MECHANICAL GHIDRA DRAFT - NOT YET TURBO C SOURCE.\n");
                source.append(" * Ghidra function: ").append(function.getName()).append(" at ")
                    .append(function.getEntryPoint()).append("\n");
                source.append(" * Simplification style: decompile\n");
                source.append(" * Census entries:");
                for (Candidate candidate : candidates) {
                    source.append(' ').append(candidate.entry);
                }
                source.append("\n */\n\n");
                source.append(result.getDecompiledFunction().getC());
                Files.writeString(output, source.toString(), StandardCharsets.UTF_8);
                for (Candidate candidate : candidates) {
                    candidate.output = filename;
                }
            }
        }
        finally {
            decompiler.dispose();
        }
    }

    private void writeIndex(Path outputDirectory, List<Candidate> candidates) throws IOException {
        Path tsv = outputDirectory.resolve("index.tsv");
        try (BufferedWriter writer = Files.newBufferedWriter(tsv, StandardCharsets.UTF_8)) {
            writer.write("entry\timage_offset\tghidra_address\tstatus\tfunction\tfunction_entry\toutput\tmessage\n");
            for (Candidate candidate : candidates) {
                writer.write(clean(candidate.entry));
                writer.write(String.format("\t0x%05x\t", candidate.imageOffset));
                writer.write(candidate.address == null ? "" : clean(candidate.address.toString()));
                writer.write("\t" + clean(candidate.status));
                writer.write("\t" + (candidate.function == null ? "" : clean(candidate.function.getName())));
                writer.write("\t" + (candidate.function == null ? "" :
                    clean(candidate.function.getEntryPoint().toString())));
                writer.write("\t" + clean(candidate.output));
                writer.write("\t" + clean(candidate.message));
                writer.newLine();
            }
        }

        Map<String, Integer> statuses = new LinkedHashMap<>();
        for (Candidate candidate : candidates) {
            statuses.merge(candidate.status, 1, Integer::sum);
        }
        JsonObject summary = new JsonObject();
        summary.addProperty("scope", "mechanical Ghidra drafts; not compiling or verified Turbo C");
        summary.addProperty("census_entries", candidates.size());
        summary.addProperty("unique_functions", groupByFunction(candidates).size());
        summary.addProperty("draft_files", candidates.stream()
            .filter(candidate -> candidate.output != null).map(candidate -> candidate.output)
            .distinct().count());
        JsonObject statusObject = new JsonObject();
        for (Map.Entry<String, Integer> status : statuses.entrySet()) {
            statusObject.addProperty(status.getKey(), status.getValue());
        }
        summary.add("statuses", statusObject);
        Gson gson = new GsonBuilder().setPrettyPrinting().create();
        Files.writeString(outputDirectory.resolve("summary.json"), gson.toJson(summary) + "\n",
            StandardCharsets.UTF_8);
    }

    @Override
    protected void run() throws Exception {
        String[] arguments = getScriptArgs();
        if (arguments.length != 2) {
            throw new IllegalArgumentException(
                "usage: ExportTurboCDrafts.java CENSUS.json OUTPUT_DIRECTORY");
        }
        Path censusPath = Paths.get(arguments[0]).toAbsolutePath().normalize();
        Path outputDirectory = Paths.get(arguments[1]).toAbsolutePath().normalize();
        Files.createDirectories(outputDirectory);

        // The discovered-no-return analyzer can mistake ordinary message and
        // UI helpers for terminators.  Once that happens, the initial function
        // bodies omit their fall-through blocks and merely clearing the flags
        // after analysis is too late.  Disable that analyzer before the first
        // analysis pass so the mechanical drafts retain every reachable path.
        currentProgram.getOptions(Program.ANALYSIS_PROPERTIES)
            .setBoolean("Non-Returning Functions - Discovered", false);
        analyzeAll(currentProgram);
        clearInferredNoReturnFlags();

        List<Candidate> candidates = loadCandidates(censusPath);
        resolveFunctions(candidates);
        Map<Function, List<Candidate>> grouped = groupByFunction(candidates);
        exportFunctions(outputDirectory, grouped);
        writeIndex(outputDirectory, candidates);
        println("Exported Turbo C recovery drafts to " + outputDirectory);
    }
}
