# C07b — Wine SM3 compiler and bytecode ABI receipt

Parent cbf7eeedbfb1a5b94221fe37803e9af8c44566a3. User supplied wine-11.23-amd64-wow64.tar.xz, SHA256 9f5cda8a0f5f8ca0e08337fd133952ae49f0eddf9f63a6879ccec47cdfcc294d. Extracted and launched Wine 11.23. Bundled x86_64 d3dcompiler_47.dll SHA256 579dca8693f213209b9a2a4a39c24c241ac04d3730b27320eac5822c6e12c156. The separately referenced wine-runtime.zip was absent at its specified mount path. Winegcc executable crashed at startup; a Zig x86 PE harness failed to launch in this prefix (syswow64 core DLL files absent). A plain x86_64 Windows PE built with Zig 0.15.2 worked, loading Wine's built-in D3DCompile with flags 0,0, same shader profiles as the candidate path. This is not the Microsoft compiler and not a 32-bit game-process execution.

## Results

All 35 unique entry points in four C06 source files compiled to genuine SM3 bytecode: 16 PS and 19 VS, 38016 bytes total including metadata. Zero compile failures. Exact source Git blobs hash-matched after local transfer: passes 607f7804e545bee9d8f1c4ebf0e77c93b0c7d474, scene material c9a08bdd1cacdd786048569299cc5de05115afaf, scene vertex 431879ec85b43abdad7856871d2ac2ad0479cda3, caster vertex 739413c02b3fcacb6e0fae24d146c209e0e87495. No source changes needed for Wine's compiler.

The expected table was derived independently from the existing PC-reference ga_shader.xml assembly and four shared manifests, all 49 stages checked for identical contracts within shared aliases. Expected table blob eb13b98d98389a783bdcf9cbf610bd82ca8cbd00 equals the local tested expectations file. The decoder checked profile and END, CTAB register sets, actual external float source registers excluding local DEF literals (no overlaps), sampler declarations AND operand register sets, input semantic names, output register write masks and VS declared output masks. All 35 pass. Receipt CSV is exact local blob 993753ac7a8cb351af96367c6a5d919ad7051c48. Bytecode files not committed. Input masks recorded but not claimed to equal unused original input components; the archive PS declaration can be wider than the new shader's active input. No proof of individual lane-level external value use, compiler floating-point equivalence, or hardware driver validation from this test.

## Reproduction

Build graphics/tools/compile_sm3_probe.c using zig cc -target x86_64-windows-gnu -O2 (no import library needed; resolves d3dcompiler_47.dll dynamically). Run the executable with Wine, arguments source path, entry name, profile (vs_3_0 or ps_3_0), output path. Use the four native manifests to enumerate unique entry/profile per source. Save each bytecode as ENTRY.bin. Run:

    python graphics/tools/verify_sm3_abi.py OUTPUT_DIRECTORY graphics/research/native-shared-abi.txt OUTPUT_DIRECTORY/receipt.csv

Exact locally executed harness blob 88f3b57ad4199deb002039c0b25d1b85ef7ee19c, verifier blob 68034ee9756f29638a5101d092453a1c7efdd84d. Bytecode hashes include compiler metadata and are evidence for this compiler execution, not mandatory cross-compiler equality. The compiler harness is for local trusted shader sources.

PC authoritative archive is ga_shader.nbl, not Xbox 360 CSB; the original PC runtime token and constant-reaching-value gates remain. Next: compile candidate and existing reference pair on actual PC compiler, runtime device creation/visual parity, geometry and AO shared equations reconciliation. No runtime or build changes here, no full DLL compilation, no CI, no GPU test. Candidate remains opt-in. 
