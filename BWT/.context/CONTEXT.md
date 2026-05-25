# BWT Experiment Context

This context records the domain language for the genome self-index experiment. It is a glossary only, not an implementation specification.

## Language

**Genome Sequence**:
The single reference DNA sequence loaded from the FASTA input after removing the FASTA header and line wrapping.
_Avoid_: File text, raw FASTA body, multi-contig collection

**FASTA Record**:
The one header-and-sequence entry accepted by this experiment as the source of the genome sequence.
_Avoid_: Multiple records in one index, contig collection

**DNA Symbol**:
An uppercase IUPAC DNA character retained in the **Genome Sequence** and compared by exact character equality.
_Avoid_: Treating N as a wildcard, silently accepting non-DNA input

**Sentinel**:
The unique terminal symbol appended after the **Genome Sequence** for suffix ordering and BWT construction.
_Avoid_: Real nucleotide, reported search position

**Indexed Text**:
The **Genome Sequence** followed by the **Sentinel**; suffix ordering and BWT construction are defined over this text.
_Avoid_: Raw FASTA, genome sequence without sentinel when discussing BWT rows

**Suffix**:
A substring of the **Genome Sequence** identified by its start position and continuing to the sequence end.
_Avoid_: Copied suffix string

**Genome Position**:
A zero-based coordinate in the cleaned **Genome Sequence**, where the first nucleotide has position 0.
_Avoid_: FASTA file offset, FASTA line number, one-based coordinate unless explicitly requested

**Direct Suffix Sorting**:
The experiment-facing construction path that orders all suffixes by lexicographic comparison of suffix positions.
_Avoid_: Naive copied-string sorting, only sorting a sample of suffixes

**High-Performance SA Construction**:
The production construction path for the full E. coli-scale input when direct suffix sorting is too slow for routine runs.
_Avoid_: Replacement for direct suffix sorting, unrelated shortcut

**Index Build**:
The command-line operation that reads a genome FASTA input and produces a reusable self-index artifact.
_Avoid_: One-off in-memory preprocessing

**Index Search**:
The command-line operation that reads a self-index artifact and reports all positions where a query DNA sequence occurs in the genome sequence.
_Avoid_: Approximate search, alignment

**Search Result**:
The complete set of genome positions where a query DNA sequence occurs, reported in ascending genome-position order.
_Avoid_: BWT interval order, file-offset order

**Index Verification**:
The command-line operation that compares index search results with an independent direct scan for the same query sequence.
_Avoid_: Trusting the index output without an oracle

**BWT Position**:
A zero-based coordinate in the BWT string of the **Indexed Text**.
_Avoid_: Genome position, suffix-array value

**Occ Count**:
The number of times a symbol appears in the half-open BWT prefix before a given **BWT Position**.
_Avoid_: Inclusive count at the position, count over the genome sequence

**SA Sample**:
A stored suffix-array value for selected BWT rows, used to recover genome positions without depending on the complete suffix array during index search.
_Avoid_: Debug-only suffix array copy, query result cache

**LF Mapping**:
The relationship that moves from a BWT row to the BWT row representing the preceding symbol in the indexed text.
_Avoid_: Alignment step, approximate matching

**BWT Reconstruction**:
The recovery of the indexed text from the BWT representation, including the sentinel.
_Avoid_: Approximate reconstruction, recovering only query matches

## Example Dialogue

Developer: "For the full genome, should we copy every suffix string before sorting?"
Domain expert: "No. A suffix is identified by its start position in the genome sequence. Direct suffix sorting must sort all suffix positions, but it does not require storing copied suffix strings."

Developer: "If a FASTA file has several records, should the index join them?"
Domain expert: "No. This experiment defines one index over one FASTA record."

Developer: "How should a reviewer test the final program?"
Domain expert: "They should build an index once, search query DNA sequences against that index, and run verification when they want direct evidence that search positions match a simple scan."

Developer: "When search reports position 10, does that include the FASTA header or newlines?"
Domain expert: "No. It is position 10 in the cleaned genome sequence, using zero-based coordinates."

Developer: "If the query contains N, should it match any nucleotide?"
Domain expert: "No. N is a DNA symbol in the sequence, and index search treats it as an exact character."

Developer: "Can search return the sentinel position?"
Domain expert: "No. The sentinel belongs to the indexed text for construction, but reported matches are genome positions only."

Developer: "Does Occ(A, 10) include BWT[10]?"
Domain expert: "No. Occ counts the half-open prefix before position 10, so it covers BWT positions 0 through 9."

Developer: "Should search need the complete suffix array to report positions?"
Domain expert: "No. Search should recover positions from SA samples by following LF mapping."

Developer: "If a query occurs at positions 90 and 12, which is printed first?"
Domain expert: "Position 12 is printed first because search results are ordered by genome position."

Developer: "Is reconstructing the text from BWT optional?"
Domain expert: "No. BWT reconstruction is one of the important self-index properties to verify."
