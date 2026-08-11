# LOGOS-Σ

**A blockchain whose unit of state is an occupation cell, not an account.**

Every chain in production uses the account (or UTXO) as its unit of state. This project argues that
is a granularity error, and that three problems still treated as separate — state bloat, hot shards,
and expensive state-root updates — are three consequences of that single choice.

Every number below was measured on **real Ethereum mainnet data**, with C11 benchmarks. The negative
results are published as measured, including one that refutes a hypothesis of ours and one that
corrects a number we had already published.

> **Status: devnet.** No mainnet, no circulating coin, no token sale, no audit, no legal opinion.
> This repository is a technical artefact and an invitation to review — not an investment offer.

---

## Headline results

| | Measured |
|---|---|
| State-root update vs a 20-level Merkle SHA-256 path | **68.6×** faster, byte-exact over 20 000 updates |
| Shard makespan, cell granularity + Gibbs routing | **20.36× → 1.047×** of ideal (**19.45×**) |
| Cell dedup on real calldata @16 B | **61.33 %** saved (cause: 62.49 % of bytes are ABI `0x00`) |
| Control: 4 MiB random data | **0.00 %** saved — the pigeonhole bound holds |

The 19.45× decomposes honestly: **16.2× from the granularity change, 1.20× from Gibbs routing.**
Anyone selling this on "smarter routing" is selling the wrong part — our own specification forbids
attributing it that way.

## Two negative results we kept

**Routing cannot fix account granularity.** Gibbs routing at account level bought **1.03×**, i.e.
nothing. The hottest single contract carries 30.9 % of load, 19.8× the average per-shard load, and no
algorithm subdivides an indivisible key. Theorem 1 in the proofs shows Gibbs actually *attains* that
lower bound — it is optimal and still useless. Only changing the unit escapes.

**Content-defined chunking does not rescue bytecode dedup.** We hypothesised that weak bytecode dedup
was frame misalignment and that Rabin/CDC would fix it. A control test confirms our CDC works — on a
deliberately shifted copy, fixed blocks recover 0.38 % while CDC recovers 52.17 % — but on real
bytecode CDC moves 6.05 % only to 7.07 %. The hypothesis is wrong: the hottest mainnet contracts are
simply distinct. A surprise came with it: on calldata, **fixed chunking beats CDC by 1.65×**, because
calldata has a genuine 32-byte ABI frame that CDC deliberately breaks.

**And a correction.** An earlier draft reported 0.57 % for bytecode dedup at 64 B. That was an
artefact of our own benchmark chunking across a concatenated buffer. The correct figure, chunked per
object, is **6.05 %**. The correction makes our number look better, which is why it is stated rather
than quietly applied.

---

## Layout

```
docs/    ARCH_LOGOS_SIGMA_CHAIN.md      architecture
         PROOF_LOGOS_SIGMA_CALCULUS.md  six theorems, each with a measurement
         SPEC_LOGOS_SIGMA_INDUSTRY.md   normative specification (RFC 2119), conformance tests
         ARCH_LOGOS_SIGMA_DA.md         data-availability layer, built on LeanDA
bench/   bench_sigma_chain.c            dedup · homomorphic root · Gibbs sharding
         bench_cdc.c                    content-defined vs fixed chunking
         bench_da.c                     LOGOS-Σ × LeanDA intersection
node/    sigma-core.mjs                 f_A commitment · cell store · router · ΣVM
         sigma-node.mjs                 OG-BFT validator
         devnet.mjs                     4-validator devnet + 4 conformance tests
web/     index.html                     project site (self-contained, no external assets)
data/    fetch_eth.py                   fetches the mainnet dataset
         MANIFEST.json                  block range + SHA-256 of every input
```

## Reproducing the measurements

```bash
# 1. Fetch the exact dataset the published numbers used (block range from MANIFEST.json)
cd data && BLOCK_LO=25730163 BLOCK_HI=25730222 python3 fetch_eth.py

# 2. Verify you got byte-identical inputs
shasum -a 256 calldata.bin code.bin      # compare against MANIFEST.json

# 3. Run the benchmarks
cd ../bench
clang -O2 -std=c11 -o bench_sigma_chain bench_sigma_chain.c -lm && ./bench_sigma_chain ../data
clang -O2 -std=c11 -o bench_cdc          bench_cdc.c          -lm && ./bench_cdc ../data
clang -O2 -std=c11 -o bench_da           bench_da.c           -lm && ./bench_da ../data

# 4. Run the devnet (4 validators, 4 conformance tests)
cd ../node && node devnet.mjs
```

Expect `4/4 PASS`: consensus on a common state root, incremental root byte-identical to a full
recompute, duplicate writes allocating no new cells, and the chain continuing to commit after one of
four validators is killed.

Raw outputs from our runs are committed as `bench/*_output.txt` and `node/devnet_output.txt`.
The dataset itself is not committed — `MANIFEST.json` carries the block range and SHA-256 so you can
verify you reproduced it exactly. Reference papers are not redistributed; run `refs/fetch_refs.sh`.

## What does not exist yet

- Content-defined chunking measured; hypothesis refuted — nothing further to claim there
- OG-BFT across `n` real machines. **19.45× is routing makespan, not a TPS figure**
- `f_A` parameters (q=3⁸, m=100, n=1024) through an official lattice-estimator run — **required
  before any production use**; the birthday bound is *not* the security level for a SIS construction
- Independent cryptographic audit; incentivised testnet
- Legal opinion on token issuance per jurisdiction
- The reference node routes on locally observed load, which its own specification (§7.3) forbids

## What we want

Reviewers, not investors. In particular: break the granularity argument, attack the `f_A` parameters,
or send a counter-measurement of the claim that fixed chunking beats CDC on ABI-framed data — that
clause is normative in the spec, so we would rather find it wrong here than after others build on it.

## Licence

Code under Apache-2.0 (`LICENSE`). Documents under `docs/` are © 2026 Hua Van Anh Khoa; the analytic
results and measurements are free to cite with attribution.

Built on the VMC architecture family (occupation / SIGMA-MR) and the LOGOS-Σ3 one-way function
reducing to SIS–SVP.
