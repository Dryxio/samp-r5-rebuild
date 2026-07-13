# Ghidra bootstrap scripts

`DumpBootstrap.java` decompiles a curated default set of original-client
startup functions. Additional virtual addresses can be supplied as script
arguments.

Example after importing the private reference binary into a Ghidra project:

```sh
analyzeHeadless private/ghidra samp_r5 \
  -process samp-0.3.7-r5.dll \
  -noanalysis \
  -scriptPath tools/ghidra \
  -postScript DumpBootstrap.java 100c50c0 100c3a80
```

The private binary and Ghidra project are excluded from version control.
