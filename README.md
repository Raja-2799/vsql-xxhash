# vsql-xxhash

`vsql_xxhash` provides  deterministic, non-cryptographic hash functions
for VillageSQL string values.

## Functions

| Function | Signature | Result |
| --- | --- | --- |
| `xxh32` | `xxh32(value STRING)` | Signed 32-bit hash returned as SQL `BIGINT` |
| `xxh64` | `xxh64(value STRING)` | Signed 64-bit hash returned as SQL `BIGINT` |
| `xxh128_hex` | `xxh128_hex(value STRING)` | 32-character lowercase hexadecimal string |

All functions return SQL `NULL` for `NULL` input. Empty strings are valid
inputs and are hashed normally. Text is hashed as its UTF-8 bytes; binary
strings are hashed byte-for-byte, including embedded zero bytes.

The functions use a fixed seed of zero. `xxh32` calls `XXH32` and `xxh64`
calls `XXH64`. `xxh128_hex` calls the unseeded `XXH3_128bits` API, whose
default seed is zero, then formats the canonical 128-bit representation.

The integer hashes retain all hash bits and interpret them as signed values:
`xxh32` returns a signed 32-bit value (range −2³¹ through 2³¹−1), and `xxh64`
returns a signed 64-bit value (range −2⁶³ through 2⁶³−1). VEF `INT` results
are exposed to SQL as `BIGINT`.

## Installation and use

Build the extension against a VillageSQL build or SDK installation:

```bash
cmake -S . -B build -DVillageSQL_BUILD_DIR="$HOME/build/villagesql"
cmake --build build -j2
```

This creates `build/vsql_xxhash.veb`. If CMake was configured with a VEB
install directory, install the package with:

```bash
cmake --install build
```

Otherwise, copy `build/vsql_xxhash.veb` to the directory reported by
`SHOW VARIABLES LIKE 'veb_dir';`. Then install it in VillageSQL:

```sql
INSTALL EXTENSION vsql_xxhash;
```

Example results, verified against the pinned upstream xxHash implementation:

```sql
SELECT vsql_xxhash.xxh32('abc');
-- 852579327

SELECT vsql_xxhash.xxh64('abc');
-- 4952883123889572249

SELECT vsql_xxhash.xxh128_hex('abc');
-- 06b05ab6733a618578af5f94892f3950

SELECT vsql_xxhash.xxh32('');
-- 46947589

SELECT vsql_xxhash.xxh64('');
-- -1205034819632174695

SELECT vsql_xxhash.xxh128_hex('');
-- 99aa06d3014798d86001c324468d497f

SELECT vsql_xxhash.xxh32(NULL),
       vsql_xxhash.xxh64(NULL),
       vsql_xxhash.xxh128_hex(NULL);
-- NULL, NULL, NULL
```

The 128-bit result is 32 lowercase hexadecimal characters in xxHash's
canonical big-endian byte order. Leading zeroes are preserved.

Uninstall with:

```sql
UNINSTALL EXTENSION vsql_xxhash;
```

## Testing

The MTR tests live in `mysql-test/t/` with expected output in `mysql-test/r/`.
Run them against the VillageSQL build used for this extension:

```bash
cd "$HOME/build/villagesql/mysql-test"
perl mysql-test-run.pl \
  --veb-source-dir=/path/to/vsql-xxhash/build \
  --suite=/path/to/vsql-xxhash/mysql-test
```

The `--veb-source-dir` option lets MTR test the freshly built package without
installing it first. To update a result file after intentionally changing a
test, add `--record`, then review the diff and run the tests again without
`--record`. The checked-in hash expectations are based on upstream xxHash
reference results rather than recorded extension output.

## xxHash dependency

This repository vendors xxHash **v0.8.4** from
[Cyan4973/xxHash](https://github.com/Cyan4973/xxHash). The vendored source is
licensed under the BSD 2-Clause License; see
[`third_party/xxhash/LICENSE`](third_party/xxhash/LICENSE). This is separate
from the extension's GPL-2.0 license.

To update the dependency, take `xxhash.c`, `xxhash.h`, and `LICENSE` from an
upstream release tag, replace the corresponding files in `third_party/xxhash/`,
and verify the version macros in `xxhash.h`. Rebuild the extension and rerun
all MTR tests; review upstream release notes for API or behavior changes.

## Security note

xxHash is a non-cryptographic hash. Do not use these functions for passwords,
signatures, authentication tokens, or other security-sensitive hashing.

## License

The extension is licensed under GPL-2.0. The vendored xxHash library retains
its separate BSD 2-Clause license and attribution.
