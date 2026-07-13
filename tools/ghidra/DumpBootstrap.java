// Dump selected startup functions from the analyzed original SA-MP R5 client.
// @category SA-MP R5

import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.symbol.Reference;

public class DumpBootstrap extends GhidraScript {
    private static final String[] TARGETS = {
        "100cbc90", // PE entry / CRT wrapper
        "100c50c0", // user DllMain
        "100c45b0", // first DllMain initializer
        "10065350", // large root-object constructor
        "10062ca0", // attach initializer A
        "10062970", // attach initializer B
        "1009ff80", // secondary root-object constructor
        "100c7b8e", // thread wrapper
        "100c3a80", // startup thread entry passed from DllMain
        "100a0890", // pre-GTA-ready secondary-object method
        "1009dd50", // post-GTA-ready global initializer
        "100a08e0"  // post-GTA-ready secondary-object method
    };

    @Override
    public void run() throws Exception {
        DecompInterface decompiler = new DecompInterface();
        decompiler.toggleCCode(true);
        decompiler.toggleSyntaxTree(true);
        if (!decompiler.openProgram(currentProgram)) {
            throw new IllegalStateException("Unable to initialize Ghidra decompiler");
        }

        try {
            String[] requested = getScriptArgs();
            String[] targets = requested.length == 0 ? TARGETS : requested;
            for (String value : targets) {
                dumpFunction(decompiler, toAddr(value));
            }
        }
        finally {
            decompiler.dispose();
        }
    }

    private void dumpFunction(DecompInterface decompiler, Address address) {
        Function function = getFunctionAt(address);
        if (function == null) {
            function = getFunctionContaining(address);
        }
        if (function == null && address.equals(toAddr("100c3a80"))) {
            function = createFunction(address, "samp_startup_thread");
        }

        println("\n================================================================");
        println("TARGET " + address);
        if (function == null) {
            println("NO_FUNCTION");
            return;
        }

        println("FUNCTION " + function.getName() + " @ " + function.getEntryPoint());
        println("BODY " + function.getBody());
        println("CALL_REFERENCES_BEGIN");
        InstructionIterator instructions =
            currentProgram.getListing().getInstructions(function.getBody(), true);
        while (instructions.hasNext()) {
            Instruction instruction = instructions.next();
            for (Reference reference : instruction.getReferencesFrom()) {
                if (reference.getReferenceType().isCall()) {
                    Function target = getFunctionAt(reference.getToAddress());
                    String targetName = target == null ? "<unresolved>" : target.getName();
                    println(reference.getFromAddress() + " -> " +
                        reference.getToAddress() + " " + targetName);
                }
            }
        }
        println("CALL_REFERENCES_END");

        DecompileResults result = decompiler.decompileFunction(function, 120, monitor);
        if (!result.decompileCompleted() || result.getDecompiledFunction() == null) {
            println("DECOMPILE_FAILED " + result.getErrorMessage());
            return;
        }

        println("DECOMPILE_BEGIN");
        println(result.getDecompiledFunction().getC());
        println("DECOMPILE_END");
    }
}
