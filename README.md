# PLNG

C++17 reference implementation of **PLNG, a Per-Label Graph Index for Filtered Approximate Nearest Neighbor Search on Multi-Label Data**.

| Method | Construction |
| --- | --- |
| FV-Ours (PLNG) | Search the current graph for candidates sharing a label, prune outgoing edges, insert reverse edges and prune overflowing lists. |
| SV-Ours | Build a Vamana graph per label, merge the lists by point ID and apply the same per-label pruning to overflowing lists. |

[Pruning](src/prune.cpp) tracks occlusion and relay coverage separately for each shared label. Different selected neighbors may supply different labels. A fully relayed candidate becomes a virtual witness. It can occlude later candidates but cannot start another relay. [Search](src/index.cpp) starts from a label entry and the global entry when eligible, then expands direct neighbors matching the query label.

## Build and test

Use CMake 3.16 or newer and a C++17 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cd build
ctest -C Release --output-on-failure
```

## Example

Save these four vectors as `data.txt`. Each row contains finite coordinates followed by a vertical bar and one or more distinct unsigned 32-bit label IDs. Row IDs start at zero.

```text
0 0 | 1 2
1 0 | 1
0 1 | 2
3 1 | 1 2
```

Save these two queries as `queries.txt`. Each query has one label.

```text
1 0 | 1
0 1 | 2
```

Run from the directory containing the executable and both files.

```sh
./plng_search fv data.txt queries.txt 2 4
./plng_search sv data.txt queries.txt 2 4
```

Both commands print the nearest eligible row IDs in increasing squared Euclidean distance.

```text
1 0
2 0
```

The arguments are `fv|sv data queries k Ls [R Lc]`. Use `1 <= k <= Ls` and `1 <= R <= Lc <= 750`. Defaults are R = 64 and Lc = 200. Each query returns up to k IDs. Unknown labels yield blank lines. For cosine ranking, normalize nonzero vectors and queries to unit length before use.

## Scope

The [library](src/plng.hpp) builds a static in-memory graph. Keep the input points unchanged and labels sorted and unique when calling it directly. The CLI sorts labels and builds once per invocation. No index files are written.

This compact port uses serial construction, centroid-nearest entries and an in-memory visited set. It retains the experimental pruning thresholds 1.0 and 1.2 and caps each SV component at min(32, R). The paper presents the first pass. Equal source distances follow the strict lune definition. Per-label slots support more than 64 labels. Build order, candidate generation and runtime differ from the parallel experimental system. The repository does not reproduce its benchmark timings or include datasets.

## Attribution

The implementation adapts the per-label pruning extension of FilterDiskANN and the filtered and stitched construction procedures of [Microsoft DiskANN](https://github.com/microsoft/DiskANN). See the [MIT license](LICENSE) and [NSG notice](NOTICE.txt).
