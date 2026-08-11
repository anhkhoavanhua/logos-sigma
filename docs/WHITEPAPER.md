# LOGOS-Σ: A Blockchain Whose Unit of State Is an Occupation Cell

**Hua Van Anh Khoa**
`logossigma.com` · `github.com/anhkhoavanhua/logos-sigma`
Version 0.1 — August 2026

---

## Abstract

Every blockchain in production uses the account (or the UTXO) as its unit of state. We argue this is a
granularity error, and that three problems commonly treated as separate and unsolved — state bloat, hot
shards, and the cost of updating the state root — are three consequences of that single choice.

LOGOS-Σ replaces the account with a content-addressed **occupation cell** as the unit of state, of fees,
and of sharding. We give six theorems relating the design to a single partition function, and we measure
each of them on **real Ethereum mainnet data** (blocks 25 730 163–25 730 222; 16 396 transactions;
383 contracts). Three results are load-bearing:

1. **A lower bound that kills routing.** For indivisible keys, makespan is bounded below by `V·p_max`
   independent of algorithm. On real mainnet load `p_max = 0.3091`, giving `19.78×`. Gibbs routing
   *attains* that bound — it is optimal and still buys only `1.03×` over uniform hashing. Only changing
   the unit escapes. At cell granularity the same algorithm reaches `1.047×` of ideal, a `19.45×`
   makespan improvement that decomposes as **16.2× from granularity and 1.20× from routing**.
2. **A state root that can be added to.** The commitment `f_A(x) = A·x mod q` is a module homomorphism,
   so a single-cell change costs `Θ(m)` independent of state size: measured `75.4×` faster than
   recomputation and `68.6×` faster than a twenty-level Merkle SHA-256 path, byte-exact over 20 000
   consecutive updates. Its one-wayness reduces to worst-case SVP (Ajtai 1996). We prove SHA-family
   hashes *cannot* have this property: a compressing homomorphism on a full group has collisions
   obtainable by Gaussian elimination.
3. **Redundancy that is real and bounded.** Cell dedup saves `61.33 %` on real calldata at 16 B blocks,
   with a measured cause (62.49 % of calldata bytes are ABI padding `0x00`). On 4 MiB of random data the
   same mechanism saves exactly `0.00 %`.

We also publish two negative results that contradict our own earlier claims, and one correction to a
number we had already released. A four-validator devnet passes four conformance tests including fault
tolerance at `f = 1`.

**This is not a mainnet.** There is no circulating coin, no sale, no audit, and no legal opinion. The
paper asks for reviewers, not investors.

---

## 1. Introduction

### 1.1 Three symptoms

State bloat is the observation that chain state grows without bound; Ethereum has deferred state expiry
for years. Hot shards is the observation that every sharding proposal splits by address, so a single
popular contract saturates one shard. Expensive root updates is the observation that each write rehashes
roughly twenty Merkle levels.

These are treated as three research programmes. We claim they are one.

### 1.2 The granularity thesis

If the account is the unit of storage, then redundancy *between* accounts can never be merged: two
byte-identical contracts occupy space twice by construction. If the account is the unit of sharding, then
a hot contract is an indivisible key and no scheduler can split it. If the commitment is a Merkle tree
over accounts, then the hash must be nonlinear to resist collisions, and a nonlinear hash cannot be
updated incrementally.

Change the unit and all three constraints move at once. That is the whole argument, and the rest of this
paper is an attempt to falsify it with measurement.

### 1.3 What is new and what is not

Almost every component here is borrowed. Three-phase BFT is HotStuff and Tendermint. Content addressing
is Merkle, Venti and ZFS. Homomorphic hashing from lattices is Ajtai and SWIFFT. Capability-as-operand is
Dennis–Van Horn, 1966. The curated menu is i-mode, 1999; carrier revenue sharing is Monternet, 2000.

What is new is the choice to make the occupation cell the unit of state in a chain, the replacement of
the Merkle root with an additive lattice commitment, and the placement of the two distribution models in
the protocol layer. The measurements are new. So is the decomposition in §4.4, which tells you that most
of the advantage comes from the boring half of the design.

---

## 2. Preliminaries: one partition function

Let states `i` carry a cost `E_i` — load, code length, access frequency. Define

```
  Z(β) = Σ_i e^{−βE_i}          p_i = e^{−βE_i}/Z
  ⟨E⟩  = −∂ln Z/∂β              V = ∂²ln Z/∂β²
```

Layers of the chain are derivatives or limits of this single object:

| Layer | Quantity | As a property of `ln Z` |
|---|---|---|
| State size (L2) | `H = −Σ p log p` | `−∂ln Z/∂β` at `β=1`, `E_i = −log p_i` |
| Dedup (L3) | `D = 1/Σ p_i²` | `Z(2)/Z(1)²` — the order-2 escort |
| Block sizing | `R(n,ε) = H + √(V/n)·Q⁻¹(ε)` | `V = ∂²ln Z/∂β²` |
| Shard routing | `p(v) ∝ e^{−β·load_v}` | occupation with `E_v = load_v` |
| Makespan | `max_v load_v` | `lim_{β→∞}(1/β)·ln Z` |

*Proof of the last line.* With `E_v = load_v`,
`(1/β)·ln Σ_v e^{β·load_v} = max_v load_v + (1/β)·ln Σ_v e^{−β(max−load_v)}`, and the second term lies in
`[0, (ln V)/β] → 0`. ∎

**One honest exception.** The commitment `f_A` of §3 does *not* come from this calculus. It comes from
lattice theory. We include it because it serves the same architecture, not because it is a derivative of
`ln Z`. Forcing every component into one frame is the fastest way to turn a correct theory into an empty
one.

---

## 3. The state commitment

### 3.1 Definition

Fix a public matrix `A ∈ Z_q^{m×n}`, generated deterministically from a genesis constant by SHAKE-256
with rejection sampling, so every node derives it byte-identically and no parameter is hand-picked. For a
ternary state vector `x ∈ {0,1,2}^n`,

```
  root = f_A(x) = A · x  mod q,       q = 3⁸ = 6561,  m = 100,  n = 1024
```

Each cell signature maps deterministically to 32 coordinate/trit pairs; adding a cell adds those columns
to the root, removing a cell subtracts them.

### 3.2 Incremental update

Because `f_A` is a `Z_q`-module homomorphism,

```
  f_A(x + Δ·e_j) = f_A(x) + Δ·A[:,j]  (mod q)
```

so a one-cell change costs `Θ(m)` regardless of `n`. Measured (clang 16, `-O2`, Intel i5-1038NG7):

| | ns per update |
|---|---|
| Full recomputation of the root | 63 813.2 |
| **Incremental, Θ(m)** | **846.4** — 75.4× |
| SHA-256, one 64 B block | 2 904.5 |
| Merkle path, 20 levels | ≈ 58 090 — **68.6×** |

The incremental root was compared against a full recomputation after 20 000 consecutive updates and was
**byte-identical**.

An immediate corollary for layer 2: since `f_A(x) + f_A(x') = f_A(x + x')`, aggregating the commitments
of `N` rollups is one vector addition, with no recursive proving.

### 3.3 Why SHA cannot do this

**Theorem (homomorphism–collision tension).** Let `H : (𝒟,+) → (𝒦,⊕)` be a group homomorphism with `𝒟` a
group and `|𝒦| < |𝒟|`. Then collisions are computable in polynomial time.

*Proof.* `ker H` is a subgroup of `𝒟`. By the first isomorphism theorem
`|Im H| = |𝒟|/|ker H| ≤ |𝒦| < |𝒟|`, so `|ker H| > 1` and there is `k ≠ 0` with `H(k) = 0`. Then
`H(x+k) = H(x) ⊕ H(k) = H(x)` for every `x`. Finding `k` means solving the linear system `H(k) = 0` —
Gaussian elimination. ∎

SHA's domain is all bit strings, a full group under XOR. Were SHA homomorphic it would fall to linear
algebra. Since it must resist collisions on that domain, it *must* be nonlinear — and therefore cannot
support incremental update at the bit level. This is a theorem, not a design preference.

### 3.4 How `f_A` escapes

`f_A` is a homomorphism on the full module `Z_q^n`, whose kernel is easy to find. But the *hash domain* is
not `Z_q^n`; it is the short set `𝒳 = {0,1,2}^n`, which is **not closed under addition** (`1+2=3 ∉ 𝒳`) and
therefore not a subgroup. A valid collision requires `x, x' ∈ 𝒳` with `A(x−x') = 0`, i.e. a **short**
nonzero kernel vector — an instance of `SIS_{n,m,q,β=2}`.

The theorem's hypothesis fails at exactly one point, and its conclusion fails with it. Empirically: the
Gaussian kernel of a sample `A mod 97` is `[38,92,23,64,1,0,0,0]`, which satisfies `A·k = 0` but has
entries spread over `[0,97)` — not a valid collision.

Hardness is inherited, not invented: Ajtai (1996) and Micciancio–Regev reduce average-case SIS to
worst-case approximate SVP/SIVP. No polynomial quantum algorithm is known for SVP; Shor breaks factoring
and ECDLP, not lattices; Grover gives only a square-root speedup.

### 3.5 Honest trade-offs

Raw hashing with `f_A` is **1.4× slower** than SHA-256, and the matrix is large. The gain is incremental
update, aggregation by addition, a formal reduction, and post-quantum standing — not throughput.

`f_A` provides **no succinct membership proof**. Applications that need one must use a separate mechanism;
§6 describes ours. We do not claim `f_A` replaces Merkle trees at that function.

The parameters `(q, m, n) = (3⁸, 100, 1024)` are **provisional**. For a SIS construction the birthday
bound is *not* the security level — lattice attacks are far cheaper when compression is aggressive. An
earlier illustrative parameter set in this line of work had a birthday bound of `2²⁰³` while lattice
attacks put it at `~2¹⁷`, i.e. broken. Before any production use these parameters require an official
lattice-estimator run and independent cryptanalysis.

---

## 4. Sharding

### 4.1 A lower bound that no algorithm escapes

**Theorem 1.** Assign `n` keys with loads `w_1..w_n ≥ 0` to `V` shards, each key wholly on one shard. For
every assignment `σ`,

```
  M(σ) = max_v Σ_{i:σ(i)=v} w_i  ≥  max( max_i w_i , (Σ_i w_i)/V )
```

*Proof.* The shard holding the heaviest key has load at least `max_i w_i`. By pigeonhole some shard holds
at least `W/V`. Take the maximum. ∎

**Corollary.** `M/(W/V) ≥ V·p_max`, where `p_max` is the load fraction of the hottest key. This quantity
is independent of the algorithm.

### 4.2 Measured on real mainnet load

Routing 8 131 real contract calls (383 contracts; the top 10 % carry 70.66 % of load) onto 64 shards:

| Unit | Routing | Hottest shard | vs ideal |
|---|---|---|---|
| account | uniform hash — the status quo | 2 587 | 20.36× |
| account | Gibbs occupation | 2 513 | 19.78× |
| cell | uniform hash | 160 | 1.26× |
| **cell** | **Gibbs occupation** | **133** | **1.047×** |

Here `p_max = 2 513/8 131 = 0.3091`, so the bound is `64 × 0.3091 = 19.78×` — and Gibbs routing lands
exactly on it. The routing is optimal and the improvement over hashing is `1.03×`, which is nothing.

We publish this because it is the most useful result in the paper: it explains, rather than merely
reports, why better routing does not help. It also bounds every "smarter sharding" claim made by an
account-based chain, including any we might have made.

### 4.3 Granularity is the escape

**Theorem 2.** If each key is split into `⌈w_i/q⌉` cells of load at most `q`, the bound becomes
`max(q, W/V)`, and LPT achieves `M ≤ (4/3 − 1/(3V))·OPT` (Graham, 1969). When `q ≤ W/V` this gives
`M/(W/V) ≤ 4/3` **independent of the skew of the original load**.

Measured, sweeping the quantum (`W/V = 127`):

| `q` | cells | hash max | Gibbs max | bound `max(q, W/V)` | Gibbs/ideal |
|---|---|---|---|---|---|
| 512 | 389 | 611 | 503 | 512 | 3.956× |
| 128 | 414 | 397 | 146 | 128 | 1.146× |
| 32 | 549 | 256 | 147 | 127 | 1.157× |
| 8 | 1 206 | 204 | 140 | 127 | 1.101× |
| 1 | 8 131 | 160 | **133** | 127 | **1.047×** |

The `q = 512` row lands on the predicted bound (503 ≈ 512); below `q = 128` the bound is `W/V` and the
measurements track it.

### 4.4 The decomposition that matters

```
  account + hash (status quo)  2 587  = 20.36× ideal
  cell + Gibbs   (LOGOS-Σ)       133  =  1.047× ideal        ⟹ 19.45×
      of which granularity       2 587 → 160   =  16.2×
      of which routing             160 → 133   =   1.20×
```

**16.2× comes from changing the unit; 1.20× from the algorithm.** Our own specification forbids
attributing the improvement to Gibbs routing in any marketing material. It is also why an account-based
chain cannot copy this without replacing its state model.

---

## 5. State: cells, dedup, and a hard ceiling

### 5.1 Model

Global state is a map `sig → (value, refcount)`. Accounts hold balances, nonces and pointers; they own no
bytes. Writing a value that already exists increments a refcount, allocates no cell, and **does not change
the state root** — duplicate writes are idempotent with respect to the commitment. Fees are charged per
cell touched, with fresh cells priced an order of magnitude above duplicates, because their marginal cost
differs by that much.

### 5.2 Measured redundancy

| Source (real mainnet) | Block | N cells | D cells | N/D | Saved |
|---|---|---|---|---|---|
| transaction calldata | 16 B | 507 737 | 196 367 | 2.59× | **61.33 %** |
| transaction calldata | 32 B | 253 868 | 140 545 | 1.81× | 44.64 % |
| contract bytecode (per object, byte metric) | 16 B | — | — | — | 21.70 % |
| contract bytecode (per object, byte metric) | 64 B | — | — | — | 6.05 % |

The calldata result has a measurable cause rather than an assumption: **62.49 % of calldata bytes are
`0x00`**, the padding of 32-byte ABI words. Order-0 byte entropy is 3.9303 bit/byte, so the entropy floor
alone is 2.035×.

### 5.3 The ceiling, verified

**Theorem 5.** `Σ p_i²` is the probability that two independent samples collide, so `D = 1/Σ p_i²` is the
effective number of distinct cells. Any lossless dedup scheme is bounded below by Shannon's source coding
theorem, and for uniform `p` the gain is exactly 1×.

Verified directly: 4 MiB of random data, 32 B blocks gives `N = 131 072 → D = 131 072`, a saving of
**0.00 %**; content-defined chunking on the same input also gives 0.00 %. Nothing here creates bytes from
nothing.

A subtlety worth stating because it invites a wrong objection: dedup (3 652 KiB) goes *below* the order-0
entropy floor (3 897 KiB). This is not a violation of Shannon. `H₀` sees only single-byte statistics and
is blind to repeated 32-byte blocks; the true floor is the entropy rate `H∞ ≤ H₀`, and dedup harvests
exactly the gap.

---

## 6. Consensus and data availability

### 6.1 OG-BFT

The safety core is unmodified three-phase BFT in the Tendermint/HotStuff style, safe for `f < n/3` under
partial synchrony. Two things change, both from occupation:

- **Leader selection** draws `p(v) ∝ e^{−β·load_v}` rather than uniformly, because an overloaded leader
  is where the p99 tail originates.
- **Block sizing** uses the operational rate `R(n,ε) = H + √(V/n)·Q⁻¹(ε)` with `H`, `V` measured online,
  rather than the asymptotic floor `n·H` — which in prior work overflowed 42 % of the time.

### 6.2 Data availability

`f_A` gives no succinct openings (§3.5), so DA needs a separate scheme. We adopt a LeanDA-style design:
Reed-Solomon at rate ½, Merkle/Poseidon commitments over a cell grid, and a STARK proving the committed
object is a valid codeword, with *repairability* so recovered symbols verify against the commitment.

The threat model must be consistent: pairing a lattice state root with a KZG-based DA layer would leave
the weaker door open to a quantum adversary. Our specification therefore forbids KZG-based DA.

**Our contribution here is an ordering constraint, derived from Theorem 6.** Deduplication must run at the
payload layer, on the data's natural frame, *before* the cell grid and the erasure code:

| Dedup granularity on real calldata | Bytes remaining | Gain |
|---|---|---|
| **32 B — the real ABI frame** | 3 652.6 KiB | **2.172×** |
| 64 B | 4 895.0 KiB | 1.621× |
| 256 B — a LeanDA-style cell grid | 6 972.7 KiB | 1.138× |

Doing it at cell-grid granularity costs 1.9× of the gain; doing it *after* erasure coding costs all of it,
since coded data is near-random and Theorem 5 then returns exactly 1×.

Projected against LeanDA's *published* 907.38 KiB/s proving throughput, 2.172× fewer bytes to prove is
about 4.72 s of proving saved over our 60-block window. **This is a projection, not a measurement**: we
have not run LeanVM, and it assumes throughput linear in payload, which their own report contradicts by
noting proving-time cliffs at powers of two. Real rollups also compress blobs before posting, so a figure
measured on raw L1 calldata is an upper bound.

---

## 7. Distribution

The first problem of a new L1 after mainnet is not throughput. It is that nobody uses it. The standard
answer — grants and airdrops — is a positive acquisition cost that stops working when the money stops.

Exactly two systems in history reached hundreds of millions of users at near-zero acquisition cost:
**i-mode** (NTT DoCoMo, 1999), a curated menu with a 9 % gateway fee, and **Monternet** (China Mobile,
2000), carrier billing with an 85:15 revenue split. LOGOS-Σ places both in the protocol layer:

- **ΣMenu** (pull): an on-chain dApp registry ranked by occupation, with a 9 % protocol fee on dApp
  revenue replacing volatile gas as the primary economic signal. On 250 839 real human comments, the top
  **10.42 %** of channels cover 80 % of engagement — close to DoCoMo's 10.71 % curated menu ratio in 1999.
- **ΣPush** (push): messaging rights issued through a token bucket, with quota allocated by occupation
  rather than equally. Measured: equal allocation drops 68.70 % of the hottest provider's traffic;
  occupation-weighted allocation cuts total drop by 1.95×.

The honest caveat: when occupation is **uniform**, all three quota schemes tie at ≈1×. ΣPush pays off only
under genuine skew — the pigeonhole bound asserting itself again, as it does at every layer here.

---

## 8. Implementation

A reference implementation accompanies this paper: the commitment, cell store, Gibbs router and execution
layer in `sigma-core`, an OG-BFT validator in `sigma-node`, and a devnet harness. Four validator processes
communicate over real HTTP with Ed25519-signed transactions.

| Test | Criterion | Result |
|---|---|---|
| T1 consensus | all nodes at one height with the same state root | PASS |
| T2 commitment | incremental root byte-identical to recomputation | PASS |
| T3 dedup | 1 200 cell writes → 302 physical cells (3.97×) | PASS |
| T4 fault tolerance | kill 1 of 4 (`f=1 < n/3`), chain keeps committing | PASS |

T3 traffic is devnet load we generated with the shape of real calldata; it demonstrates the mechanism,
while §5 is the measurement on mainnet data.

Signatures currently use Ed25519. ML-DSA (FIPS 204) is the target before mainnet; we will not hand-roll a
signature scheme.

---

## 9. Reproducibility

Every figure derives from one dataset: Ethereum mainnet blocks 25 730 163–25 730 222, fetched over public
JSON-RPC — 16 396 transactions, 8 123 805 bytes of calldata, 383 contracts, 2 734 757 bytes of bytecode.
The manifest records the block range and the SHA-256 of every input, and the fetch script accepts an
explicit block range so a reader obtains byte-identical inputs rather than a fresh window that would
produce different numbers. Benchmarks are C11 compiled at `-O2`. Raw outputs are committed alongside the
sources.

---

## 10. Limitations, negative results, and one correction

We list these in the body rather than an appendix.

**Negative result 1.** Gibbs routing at account granularity buys 1.03×. Theorem 1 shows this is a lower
bound, not an implementation defect (§4.2).

**Negative result 2.** We hypothesised that weak bytecode dedup was frame misalignment and that
content-defined chunking would fix it. A control confirms the CDC implementation works — on a
deliberately 1-byte-shifted copy, fixed blocks recover 0.38 % while CDC recovers 52.17 % — but on real
bytecode CDC moves 6.05 % only to 7.07 %. The hypothesis is wrong: the hottest mainnet contracts are
genuinely distinct, and EIP-1167 proxies are 45 bytes and rarely in the hot-call set. A surprise came with
it: on calldata, **fixed chunking beats CDC by 1.65×**, because ABI framing is real and CDC deliberately
breaks it.

**A correction.** An earlier draft reported 0.57 % for bytecode dedup at 64 B. That was an artefact of our
own benchmark, which chunked across a concatenated buffer of 383 contracts and so manufactured
misalignment at every contract boundary. Chunked per object, the correct figure is **6.05 %**. The
correction improves our number, which is why it is stated rather than quietly applied.

**Remaining gaps.** No mainnet, no circulating coin, no sale. `19.45×` is routing makespan, not throughput;
OG-BFT has not been measured across `n` real machines. `f_A` parameters await an official lattice-estimator
run. No independent cryptographic audit. No legal opinion on token issuance, which is a regulated activity
in many jurisdictions. The reference node routes on locally observed load, which its own specification
forbids — it must read load from committed state so that nodes cannot disagree.

---

## 11. Related work

Nakamoto (2008) and the Ethereum Yellow Paper establish the account and UTXO models this paper argues
against. Tendermint (Buchman–Kwon–Milosevic) and HotStuff (Yin et al.) supply the consensus core we do not
modify. Casper FFG addresses finality; Verkle trees address proof size within the Merkle paradigm rather
than replacing it. Ajtai (1996), Micciancio–Regev and SWIFFT establish lattice hashing and its worst-case
reduction. Graham (1969) supplies the LPT bound of Theorem 2. LeanDA supplies the post-quantum DAS design
of §6.2. The distribution models are i-mode (Natsuno, 1999) and Monternet (2000), neither of which has to
our knowledge been proposed as a protocol-layer mechanism before.

---

## 12. Conclusion

The unit of state is not an implementation detail. It determines whether redundancy can be merged, whether
load can be balanced, and whether the commitment can be updated in constant time. Choosing the occupation
cell instead of the account moves all three at once, and the measurements say the larger share of the gain
comes from that choice rather than from any algorithm layered on top.

What we are asking for is adversarial reading: break the granularity argument, attack the `f_A`
parameters, or produce a counter-measurement to the claim that fixed chunking beats content-defined
chunking on ABI-framed data — that clause is normative in our specification, and we would rather find it
wrong here than after others build on it.

---

## References

1. S. Nakamoto. *Bitcoin: A Peer-to-Peer Electronic Cash System*. 2008.
2. G. Wood. *Ethereum: A Secure Decentralised Generalised Transaction Ledger* (Yellow Paper).
3. E. Buchman, J. Kwon, Z. Milosevic. *The Latest Gossip on BFT Consensus*. arXiv:1807.04938.
4. M. Yin et al. *HotStuff: BFT Consensus in the Lens of Blockchain*. arXiv:1803.05069.
5. Y. Gilad et al. *Algorand: Scaling Byzantine Agreements for Cryptocurrencies*. arXiv:1607.01341.
6. V. Buterin, V. Griffith. *Casper the Friendly Finality Gadget*. arXiv:1710.09437.
7. J. Kuszmaul. *Verkle Trees*. arXiv:2010.06378.
8. M. Ajtai. *Generating Hard Instances of Lattice Problems*. STOC 1996.
9. D. Micciancio, O. Regev. *Worst-case to Average-case Reductions Based on Gaussian Measures*.
10. V. Lyubashevsky et al. *SWIFFT: A Modest Proposal for FFT Hashing*. arXiv:cs/0703143.
11. R. L. Graham. *Bounds on Multiprocessing Timing Anomalies*. SIAM J. Appl. Math., 1969.
12. C. Dwork, N. Lynch, L. Stockmeyer. *Consensus in the Presence of Partial Synchrony*. JACM, 1988.
13. *LeanDA: Design and Benchmark*. ethresear.ch/t/leanda-design-and-benchmark/25642, 2026.
14. NIST FIPS 203/204/205. Post-quantum cryptography standards.
15. T. Natsuno. *The i-mode Wireless Ecosystem*. 2003.

---

*Companion documents: `ARCH_LOGOS_SIGMA_CHAIN.md` (architecture), `PROOF_LOGOS_SIGMA_CALCULUS.md`
(six theorems with measurements), `SPEC_LOGOS_SIGMA_INDUSTRY.md` (normative specification and conformance
tests), `ARCH_LOGOS_SIGMA_DA.md` (data availability). Source, benchmarks and raw outputs:
`github.com/anhkhoavanhua/logos-sigma`.*

© 2026 Hua Van Anh Khoa. This is a technical document. It is not an offer, solicitation, or investment
advice.
