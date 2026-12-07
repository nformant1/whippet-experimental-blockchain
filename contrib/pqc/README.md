# PQC Phase 1 for Whippet (experimental)

This branch ports post-quantum signature **commitments and carriers** (Phase 1 of
[issue #9](https://github.com/chromatic/whippet-experimental-blockchain/issues/9))
to Whippet **v1.4.0**.

**Status:** experimental and for testing only. There is **no consensus change**.
Coins stay protected by ECDSA. Phase 1 publishes a verifiable, timestamped link
between a post-quantum key and the spender. Real protection needs Phase 2
(`OP_CHECKSIGPQVERIFY`).

## What is in the branch

| Commit | Content |
| --- | --- |
| `ci, build, depends, doc, qa, src: add liboqs PQC carrier support` | Dogecoin Foundation PR #7 (`39098eb`, author Ed Tubbs), cherry-picked onto v1.4.0 with conflicts resolved for Whippet |
| `pqc phase 1: adapt liboqs carrier support to Whippet` | Whippet naming (`WHTCOIN_REQUIRE_EXPERIMENTAL`, target names); Qt 5.7.1 depends fixes for mingw-w64 ≥ 8 / GCC 13; `getblocktemplate` works without peers / during IBD **on regtest only** |
| `depends: liboqs: let CMake derive the mingw toolchain …` | Cross-compiling liboqs 0.15.0 with the depends toolchain |
| `contrib: add pqcverify …` | This README and an independent verifier |

The consensus-critical files (`pow`, `chainparams`, `consensus/`, `whippet.cpp`,
`script/`, `primitives/`) are unchanged from v1.4.0, and so are P2P and relay
policy. The node only adds log lines in `AcceptToMemoryPool` when it sees a
commitment/carrier. It does not reject anything.

Algorithms: **Falcon-512** (`FLC1`) and **Dilithium2 / ML-DSA-44** (`DIL2`) via liboqs.
Raccoon-G (Dogecoin PR #8) is not included.

## Features

**Wallet RPCs:**
- `generatepqccommitment`
- `sendpqccommitment`
- `sendpqcreveal`

**GUI:**
- File → *Manage PQC Keys…*: generate, import and export keys. Keys are stored passphrase-encrypted as wallet `destdata`.
- *PQC Commitment* section in the send dialog, with optional *carrier mode*: TX_C plus an automatic TX_R.
- PQC transaction icons.
- The transaction details view runs the `OQS_SIG_verify()` cryptographic check.

## Build

Native (Linux), with liboqs 0.15.0 installed:

```
./autogen.sh
./configure --enable-experimental --with-liboqs
make
```

Windows (cross-compiled from Linux, mingw-w64 posix threads):

```
cd depends && make HOST=x86_64-w64-mingw32 && cd ..
./autogen.sh
CONFIG_SITE=$PWD/depends/x86_64-w64-mingw32/share/config.site \
  ./configure --prefix=/ --enable-experimental --with-liboqs LIBS=-lbcrypt
make
```

The liboqs source tarball is fetched from GitHub's archive URL. If that host is
unreachable, create it from the `0.15.0` tag with
`git archive --format=tar --prefix=liboqs-0.15.0/ 0.15.0 | gzip -n > depends/sources/0.15.0.tar.gz`.
The result matches the recipe's SHA256.

## Tests

```
qa/rpc-tests/pqc_send_rpc.py
qa/rpc-tests/pqc_carrier_validation.py
qa/rpc-tests/pqc_rpc_generate_commitment_test.py
qa/rpc-tests/pqc_verify_commitment_test.py
```

All four pass on this branch (regtest).

## pqcverify

`pqcverify.cpp` checks a TX_C / TX_R pair without trusting the wallet:

1. extracts the OP_RETURN commitment from TX_C;
2. extracts the PQ public key and signature from TX_R's carrier scriptSig;
3. checks `SHA256(pk || sig)` against the commitment;
4. rebuilds TX_BASE from TX_C and computes `sighash32` (SIGHASH_ALL, input 0, P2PKH);
5. runs `OQS_SIG_verify` over `sighash32`, plus a tampered-message negative control.

Build it after a native `make`:

```
S=src
g++ -std=c++11 -DHAVE_CONFIG_H -I$S -I$S/config -I$S/univalue/include contrib/pqc/pqcverify.cpp -o pqcverify \
  $S/libwhippet_common.a $S/libwhippet_util.a $S/libwhippet_consensus.a $S/crypto/libwhippet_crypto.a \
  $S/univalue/.libs/libunivalue.a $S/secp256k1/.libs/libsecp256k1.a $S/secp256k1/.libs/libsecp256k1_precomputed.a \
  -loqs -lboost_system -lboost_filesystem -lboost_thread -lboost_chrono -lboost_program_options -lssl -lcrypto -lpthread
```

## Known issues / open questions

- **The carrier is anyone-can-spend.** The redeemScript is `OP_DROP ×5 OP_TRUE`, so every carrier uses the same public P2SH address. Anyone can spend a carrier before the wallet's TX_R confirms.
- **Relay of TX_R is unproven.** Whether stock v1.4.0 nodes relay the ~1.6 kB TX_R has not been confirmed with an independent miner.
- **Misleading `pqcSigningMessage`.** If *Generate for transaction* is used but *Include commitment in this transaction* is unchecked, the wallet still stores a `pqcSigningMessage` on a plain ECDSA transaction.
- **Byte order in the GUI.** The GUI shows commitments in `uint256::GetHex()` (reversed) byte order. On-chain they are in natural SHA256 order.
- **Do not run 1.5.0-dev on mainnet.** A first port onto `fix/lwma-weights` (1.5.0-dev) rejects current mainnet headers with `bad-diffbits`.
