# BWT Self-Index PRD

## Problem Statement

The experiment requires a high-quality C++ implementation that builds a self-index representation for the E. coli genome sequence in `NC_008253.fna`. The implementation must demonstrate direct suffix sorting, build a suffix array, construct the BWT, create Occ and SA samples, search exact DNA queries through the BWT index, and provide enough verification that the results are correct.

The current repository has the input FASTA and experiment requirements but no implementation. The user needs a focused feature that delivers the working algorithm system, a concise README with build and usage instructions, and tests that make correctness and performance credible without expanding into a full formal experiment report.

## Solution

Build a modular C++ command-line program for a single-record FASTA genome sequence. The program will support index build, exact index search, direct verification against a simple scan, index summary dumping, and BWT reconstruction checks.

The default build path will use high-performance suffix array construction suitable for the full E. coli-scale input. A direct suffix sorting path will also exist for experiment demonstration and small-scale verification. Index search will use FM-index-style backward search over the BWT, Occ counts, and SA samples, and will report genome positions in ascending order.

## Functional Requirements

1. As a student, I want to build a self-index from `NC_008253.fna`, so that the E. coli genome sequence can be queried efficiently.

2. As a student, I want the program to parse a single FASTA record, so that the genome sequence excludes the header and line wrapping.

3. As a student, I want the program to reject multi-record FASTA input, so that the index semantics remain limited to one genome sequence.

4. As a student, I want all accepted DNA symbols normalized to uppercase, so that queries and genome symbols use one consistent alphabet.

5. As a student, I want IUPAC DNA symbols to be treated by exact character equality, so that `N` matches only `N` rather than acting as a wildcard.

6. As a student, I want invalid non-DNA input characters to produce a clear error, so that malformed FASTA files are not silently indexed.

7. As a student, I want the indexed text to append a unique sentinel after the genome sequence, so that suffix ordering and BWT construction have a strict terminal boundary.

8. As a student, I want suffixes represented by start positions rather than copied strings, so that suffix sorting does not waste memory.

9. As a reviewer, I want a direct suffix sorting construction path, so that the experiment requirement to sort all suffixes directly is demonstrably covered.

10. As a user, I want a default high-performance suffix array construction path, so that the full E. coli genome can be indexed in a practical amount of time.

11. As a student, I want the suffix array constructed over the indexed text, so that the sentinel suffix participates in BWT construction.

12. As a student, I want the BWT string produced from the suffix array, so that the core Burrows-Wheeler representation is available.

13. As a student, I want a C table for the indexed alphabet, so that backward search can find symbol ranges.

14. As a student, I want Occ counts defined over half-open BWT prefixes, so that interval updates are consistent and testable.

15. As a student, I want Occ sampling stored in the index, so that Occ queries can be answered without storing every prefix count.

16. As a student, I want SA samples stored in the index, so that search can recover genome positions without depending on a complete suffix array.

17. As a user, I want configurable Occ and SA sample intervals with sensible defaults, so that I can trade memory for query speed when building the index.

18. As a user, I want default sample intervals of 32, so that the index has balanced memory and search performance for the E. coli genome.

19. As a user, I want a binary reusable index artifact, so that search does not rebuild the BWT for every query.

20. As a user, I want the binary index artifact to carry version and parameter metadata, so that stale or incompatible index files are detected.

21. As a user, I want an index build command, so that I can produce an index from a FASTA file.

22. As a user, I want an index search command, so that I can query a DNA pattern against a previously built index.

23. As a user, I want search to report zero-based genome positions, so that output coordinates match the suffix array and cleaned genome sequence.

24. As a user, I want search results sorted by genome position, so that output is easy to inspect and compare with direct scans.

25. As a user, I want search not to report the sentinel position, so that all reported matches refer to real genome positions.

26. As a user, I want exact pattern matching, so that every reported position is a complete occurrence of the query sequence.

27. As a user, I want an empty or invalid query to fail clearly, so that ambiguous search behavior is avoided.

28. As a user, I want a verification command comparing index search to direct scanning, so that search correctness can be demonstrated independently.

29. As a student, I want BWT reconstruction from the BWT representation, so that the self-index property can be verified.

30. As a user, I want an index dump command, so that index metadata and summary statistics can be inspected without reading the binary format manually.

31. As a reviewer, I want the dump command to optionally check BWT reconstruction, so that the index can prove it reconstructs the indexed text.

32. As a student, I want Chinese comments explaining core algorithm steps, so that the implementation is readable for the experiment review.

33. As a maintainer, I want the implementation separated into focused modules, so that FASTA parsing, suffix array construction, BWT construction, FM-index search, index I/O, and CLI behavior can be tested independently.

34. As a maintainer, I want module boundaries that do not introduce avoidable runtime overhead, so that code organization does not compromise performance.

35. As a user, I want a concise README with project overview, build commands, CLI usage, and requirement coverage, so that I can run and evaluate the feature quickly.

## Non-Functional Requirements

1. The implementation must be written in C++.

2. The default build path must be practical for the E. coli genome scale represented by `NC_008253.fna`, targeting minutes rather than hours on a normal development machine.

3. The default build path should prefer memory usage below 1 GB where feasible and remain within an explainable upper bound for this dataset.

4. Search for a short pattern should be near-instant apart from the cost of printing many matches.

5. Direct suffix sorting is not required to be practical for the full 5 Mbp input; it is required for small-scale demonstration and verification.

6. Core data structures should use contiguous storage and value-oriented APIs in hot paths.

7. The implementation should avoid copying suffix strings during suffix sorting.

8. The implementation should avoid virtual dispatch, excessive heap allocation, and per-symbol dynamic objects in core search and construction loops.

9. Error messages should identify the failing input or operation clearly enough for a user to correct it.

10. The code should use Chinese comments at the algorithm and invariant level rather than low-value line-by-line narration.

11. The README must be concise and practical; a detailed experiment report is out of scope for this feature.

## Implementation Designs

1. Provide one command-line executable with subcommands for build, search, verify, and dump.

2. Use a FASTA parsing module that accepts exactly one FASTA record, strips header and line wrapping, normalizes DNA symbols to uppercase, and rejects invalid input.

3. Use an indexed text model consisting of the genome sequence followed by one sentinel that sorts before DNA symbols.

4. Use a suffix array module with two construction paths: direct suffix sorting for small-scale experiment coverage and high-performance construction for routine full-genome indexing.

5. Use suffix start positions as the representation of suffixes; do not store copied suffix strings.

6. Use a doubling-based suffix array algorithm for the default high-performance build path.

7. Use a BWT module that constructs the BWT from the suffix array and supports reconstruction of the indexed text.

8. Use an FM-index module that owns C table semantics, Occ sampling, SA sampling, backward search, LF mapping, and position recovery.

9. Define Occ counts as the number of matching symbols in BWT prefix `[0, i)`.

10. Define search intervals as half-open BWT ranges, matching the Occ definition.

11. Recover search result positions through SA samples and LF mapping rather than requiring a complete suffix array at query time.

12. Sort recovered genome positions before printing search results.

13. Use default Occ and SA sample intervals of 32, with build-time options to override them.

14. Use a binary index I/O module with format magic, version, genome length, alphabet metadata, sampling parameters, BWT data, C table data, Occ samples, and SA samples.

15. Do not store the original genome sequence in the default binary index unless later implementation proves it is necessary for a verified workflow.

16. Make verification read the original FASTA when direct scanning or reconstruction comparison requires the original genome sequence.

17. Keep CLI parsing minimal and explicit; the tool should be easy to run in a terminal and easy to describe in the README.

18. Keep the README as a usage and overview document, not a full experiment report.

19. Organize implementation into deep modules with simple public interfaces: FASTA loading, suffix array construction, BWT construction/reconstruction, FM-index querying, binary index serialization, and CLI orchestration.

20. Use Chinese comments for module responsibilities, function contracts, complexity notes, algorithm steps, and critical invariants.

## Testing Decisions

1. Tests should verify external behavior and algorithmic invariants rather than private implementation details.

2. Deterministic small-string tests must cover known examples such as repeated symbols, `banana`-style suffix ordering, `GATTACA`, and sequences containing `N`.

3. Suffix array tests must verify that the produced order is lexicographic over the indexed text.

4. BWT tests must verify that BWT construction from known suffix arrays produces expected BWT strings.

5. Occ tests must verify half-open prefix semantics, including boundary positions 0 and BWT length.

6. FM-index tests must compare search results with direct scanning on fixed small examples.

7. Random small-sequence property tests must generate genome sequences and patterns, then compare index search with direct scanning.

8. BWT reconstruction tests must verify that reconstruction returns the indexed text including the sentinel.

9. Index I/O tests must verify that saving and loading an index preserves search behavior and metadata.

10. CLI smoke tests must cover build, search, verify, and dump behavior on small local FASTA fixtures.

11. A real FASTA smoke test must build an index for `NC_008253.fna`, query selected existing and non-existing patterns, and compare against direct scanning where practical.

12. Performance checks should record whether the default high-performance build path completes the real FASTA workload in a practical time; they should not require the direct suffix sorting path to handle the full genome.

13. Tests should be runnable from the documented build system without requiring external services or network access.

14. There is no prior test suite in the repository, so the feature should introduce the first test structure alongside the implementation.

## Out of Scope

1. Multi-record FASTA indexing.

2. Contig-aware coordinates.

3. Approximate matching, alignment, edit distance, mismatch tolerance, or wildcard search.

4. Treating `N` or other IUPAC symbols as degenerate matching classes.

5. A full formal experiment report.

6. SA-IS as a required construction algorithm.

7. Guaranteeing direct suffix sorting performance on the full E. coli genome.

8. GUI, web interface, or visualization.

9. Compressed bitvector/rank-select engineering beyond sampled Occ arrays.

10. Parallel or distributed construction.

11. Reverse-complement search.

12. One-based coordinate output as the default behavior.

## Further Notes

The feature should stay aligned with the glossary in `.context/CONTEXT.md`. The most important semantic boundaries are single-record FASTA input, zero-based genome positions, exact DNA symbol matching, sentinel-backed indexed text, half-open Occ semantics, SA-sample-based position recovery, ascending search result order, and BWT reconstruction as a required self-index verification capability.

No ADR is required yet. The confirmed decisions are important for implementation, but they are either conventional for this algorithm family or reversible without high migration cost.
