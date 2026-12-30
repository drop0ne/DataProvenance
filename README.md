# DataProvenance 0.1.0

**Copyright © 2026 Jacob Dougherty. All rights reserved.**

This code is public for researchers and testers. For licensing and permissions,
contact [drop0ne@outlook.com](mailto:drop0ne@outlook.com). I’m open to fair,
good-faith proposals. [Read the full notice](LICENSE).

Stamp an input byte stream with a dataset label, transformation name, optional
parent SHA-256, size, LF record count and the SHA-256 of the raw bytes.
Use stable labels and save the stamp next to the data. No network is needed.

## Quick check

Use a POSIX shell with Make, C11, C++17 and Python 3.9+. Native builds link
the installed OpenSSL libcrypto using EVP. Install its development headers
through your usual toolchain if needed. This package includes no OpenSSL
source or binaries. Tested with OpenSSL 3.5.10. Python uses hashlib alone.

~~~sh
make
printf 'alpha\nbeta\n' | ./build/stamp-c demo raw > raw.dp1
printf 'alpha\nbeta\n' | python3 python/stamp_cli.py demo raw | cmp - raw.dp1
parent=$(cut -f7 raw.dp1)
printf 'alpha\n' | ./build/stamp-cpp demo select-1 "$parent"
make test
~~~

## Format and interpretation

DP1 is one ASCII line with seven TAB-separated fields in this order.

1. The literal version DP1
2. Dataset identifier
3. Operation or step identifier
4. Parent content digest, or a single hyphen when there is no parent
5. Input byte count in decimal
6. LF count plus one for a nonempty unterminated tail
7. Lowercase SHA-256 hexadecimal digest of the complete unchanged stream

The line ends with LF. Labels contain 1 through 64 ASCII letters, digits,
dots, underscores or hyphens. Digests are 64 lowercase hexadecimal digits.
An empty stream has zero rows. CR, LF and NUL are all significant bytes.
The row count is useful for line-oriented data, independent of encoding.
It is not a CSV or multiline document parser.

For verification, recompute the stamp with the same labels against the data
and compare all bytes with a trusted saved record. For each transformation,
also check that its parent digest equals the preceding stamp's final field.
An unverified parent string can be supplied. The tool makes no determination
of authorship, permission, origin or authenticity. Keep source, rights,
operator approvals, code versions and transformation parameters separately.
One record has one parent. Record multiple inputs externally for joins.

## Embedding

- C11 uses c/provenance.h and c/provenance.c. Call
  dp_stamp(source, dataset, step, parent, out) with a borrowed binary FILE
  and a separate char out[DP_CAP]. Expect DP_OK. Other codes distinguish
  invalid parameters, length, I/O and digest errors.
- C++17 uses cpp/provenance.hpp. Call provenance::stamp with the same first
  three arguments and an optional parent. Return type is std::string. Handle
  invalid_argument, length_error, runtime_error and bad_alloc.
- Python uses python/provenance.py. Call stamp on a blocking binary reader
  and the labels. The optional parent defaults to a hyphen. Handle type,
  value, runtime, I/O and allocation errors.

All implementations read once from the current position through EOF using
32 KiB blocks and leave the stream open. Enforced maximum is 2^61 minus one
bytes. CLIs return 0 on success, 2 for invalid inputs and 1 on processing
failure. Accept output only after a successful exit. Capture reports to
fresh paths. In a pipeline always check the producer's exit code separately.

## Verification and version

0.1.0 · December 30, 2026 · Initial DP1 release. Make test checks
fixtures, read errors, malformed labels and parent fields, binary boundaries,
changed data, parent linkage and 16 MiB timings including process startup.
For GCC native instrumentation run make clean then the following.

~~~sh
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
make test FLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie'
~~~
