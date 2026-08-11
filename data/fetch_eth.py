#!/usr/bin/env python3
"""Fetch REAL Ethereum mainnet data (blocks + contract bytecode) for VMC benchmarks.

No simulation: every byte written here came from a mainnet node over public JSON-RPC.
Outputs:
  blocks.jsonl    one JSON block (full transactions) per line
  calldata.bin    concatenated raw tx input bytes  + calldata.idx (u32 lengths)
  code.bin        concatenated contract runtime bytecode + code.idx (u32 lengths)
  MANIFEST.json   provenance (endpoint, block range, sha256, timestamps)
"""
import json, os, time, hashlib, struct, urllib.request

RPC = os.environ.get("ETH_RPC", "https://ethereum-rpc.publicnode.com")
HERE = os.path.dirname(os.path.abspath(__file__))
NBLOCKS = int(os.environ.get("NBLOCKS", "60"))
MAXCODE = int(os.environ.get("MAXCODE", "1200"))


def rpc(method, params, _id=[0]):
    _id[0] += 1
    body = json.dumps({"jsonrpc": "2.0", "id": _id[0], "method": method, "params": params}).encode()
    req = urllib.request.Request(RPC, data=body, headers={
        "content-type": "application/json",
        "accept": "application/json",
        # public gateways reject the default urllib agent
        "user-agent": "curl/8.7.1",
    })
    for attempt in range(5):
        try:
            with urllib.request.urlopen(req, timeout=30) as r:
                out = json.load(r)
            if "error" in out:
                raise RuntimeError(out["error"])
            return out["result"]
        except Exception:
            if attempt == 4:
                raise
            time.sleep(1.5 * (attempt + 1))


def main():
    # Tái lập chính xác: đặt BLOCK_LO/BLOCK_HI để lấy đúng dải block đã dùng trong
    # các benchmark công bố (xem MANIFEST.json). Không đặt thì lấy N block mới nhất,
    # và kết quả sẽ KHÁC — thành phần giao dịch mainnet thay đổi theo thời gian.
    if os.environ.get("BLOCK_LO") and os.environ.get("BLOCK_HI"):
        lo, head = int(os.environ["BLOCK_LO"]), int(os.environ["BLOCK_HI"])
    else:
        head = int(rpc("eth_blockNumber", []), 16)
        lo = head - NBLOCKS + 1
    print(f"endpoint={RPC} head={head} range=[{lo},{head}]", flush=True)

    blocks, calldata, cd_idx, addrs = [], bytearray(), [], {}
    for n in range(lo, head + 1):
        b = rpc("eth_getBlockByNumber", [hex(n), True])
        if b is None:
            continue
        blocks.append(b)
        for tx in b["transactions"]:
            raw = bytes.fromhex(tx["input"][2:])
            calldata += raw
            cd_idx.append(len(raw))
            to = tx.get("to")
            if to:
                addrs[to] = addrs.get(to, 0) + 1
        if (n - lo) % 10 == 0:
            print(f"  block {n}  txs={len(b['transactions'])}  calldata={len(calldata)}B", flush=True)

    # contracts ordered by call frequency = real occupation of the state space
    hot = sorted(addrs.items(), key=lambda kv: -kv[1])[:MAXCODE]
    code, code_idx, code_meta = bytearray(), [], []
    for i, (a, hits) in enumerate(hot):
        raw = bytes.fromhex(rpc("eth_getCode", [a, "latest"])[2:])
        if not raw:
            continue          # EOA, not a contract
        code += raw
        code_idx.append(len(raw))
        code_meta.append({"address": a, "calls": hits, "bytes": len(raw)})
        if i % 100 == 0:
            print(f"  code {i}/{len(hot)}  total={len(code)}B", flush=True)

    def dump(name, blob, idx):
        open(os.path.join(HERE, name + ".bin"), "wb").write(blob)
        with open(os.path.join(HERE, name + ".idx"), "wb") as f:
            f.write(struct.pack("<I", len(idx)))
            for v in idx:
                f.write(struct.pack("<I", v))
        return hashlib.sha256(blob).hexdigest()

    with open(os.path.join(HERE, "blocks.jsonl"), "w") as f:
        for b in blocks:
            f.write(json.dumps(b) + "\n")

    manifest = {
        "source": "Ethereum mainnet via public JSON-RPC (REAL data, not synthetic)",
        "endpoint": RPC,
        "fetched_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "block_range": [lo, head],
        "n_blocks": len(blocks),
        "n_txs": len(cd_idx),
        "calldata_bytes": len(calldata), "calldata_sha256": dump("calldata", calldata, cd_idx),
        "n_contracts": len(code_idx),
        "code_bytes": len(code), "code_sha256": dump("code", code, code_idx),
        "contracts": code_meta,
    }
    json.dump(manifest, open(os.path.join(HERE, "MANIFEST.json"), "w"), indent=1)
    print(json.dumps({k: v for k, v in manifest.items() if k != "contracts"}, indent=1))


if __name__ == "__main__":
    main()
