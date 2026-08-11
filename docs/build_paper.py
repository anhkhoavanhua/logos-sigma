#!/usr/bin/env python3
"""build_paper.py — dựng bản in (HTML → PDF qua trình duyệt) từ WHITEPAPER.md.

Máy không có pandoc/LaTeX, nên thay vì bắt cài cả một toolchain, script này sinh một
file HTML tự chứa với CSS in ấn: mở bằng trình duyệt rồi Cmd+P → Save as PDF là ra
file nộp arXiv/IACR được.

Markdown là NGUỒN DUY NHẤT. Không chép tay bản thứ hai — sửa .md rồi chạy lại script.

    python3 build_paper.py            # → WHITEPAPER.print.html
"""
import html
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "WHITEPAPER.md")
OUT = os.path.join(HERE, "WHITEPAPER.print.html")

CSS = """
@page { size: A4; margin: 22mm 20mm 20mm 20mm; }
:root{
  --ink:#16181c; --muted:#585f6b; --rule:#d6dae1; --accent:#8a5000; --sunk:#f4f6f8;
  --serif: "Iowan Old Style","Palatino Linotype",Palatino,Georgia,serif;
  --mono: ui-monospace,"SF Mono",Menlo,Consolas,monospace;
}
*{box-sizing:border-box}
body{
  margin:0 auto; max-width:47em; padding:28px 24px 60px;
  font-family:var(--serif); font-size:10.6pt; line-height:1.55; color:var(--ink);
  background:#fff; font-variant-numeric:tabular-nums;
  -webkit-font-smoothing:antialiased;
}
.title{font-size:20pt; line-height:1.2; margin:0 0 6px; font-weight:600; text-wrap:balance}
.byline{color:var(--muted); font-size:10pt; margin:0 0 4px}
.byline a{color:var(--muted)}
.ver{color:var(--muted); font-size:9.5pt; margin:0 0 26px}
h2{font-size:13pt; margin:26px 0 8px; font-weight:600; break-after:avoid; text-wrap:balance}
h3{font-size:11pt; margin:18px 0 6px; font-weight:600; break-after:avoid}
h2+p,h3+p{margin-top:0}
p{margin:0 0 9px; text-align:justify; hyphens:auto}
a{color:var(--ink); text-decoration-color:var(--rule); text-underline-offset:2px}
strong{font-weight:650}
code{font-family:var(--mono); font-size:.87em; background:var(--sunk); padding:.5px 3px; border-radius:2px}
pre{
  font-family:var(--mono); font-size:8.6pt; line-height:1.5; background:var(--sunk);
  border:1px solid var(--rule); border-radius:3px; padding:9px 11px; margin:0 0 11px;
  overflow-x:auto; break-inside:avoid;
}
pre code{background:none; padding:0; font-size:inherit}
blockquote{
  margin:0 0 11px; padding:2px 0 2px 13px; border-left:2px solid var(--accent);
  color:var(--muted); font-size:9.8pt;
}
blockquote p{margin:0 0 5px}
ul,ol{margin:0 0 10px; padding-left:20px}
li{margin:0 0 3px}
hr{border:0; border-top:1px solid var(--rule); margin:20px 0}
table{width:100%; border-collapse:collapse; font-size:9pt; margin:0 0 12px; break-inside:avoid;
      font-family:var(--mono)}
th,td{border-bottom:1px solid var(--rule); padding:4.5px 7px; text-align:left; vertical-align:top}
th{background:var(--sunk); font-weight:600; font-size:8.2pt; letter-spacing:.02em;
   text-transform:uppercase; color:var(--muted)}
tbody tr:last-child td{border-bottom:1px solid var(--rule)}
.abstract{background:var(--sunk); border:1px solid var(--rule); border-radius:3px;
          padding:13px 15px; margin:0 0 20px; font-size:9.9pt}
.abstract h2{margin-top:0; font-size:10.5pt}
.footer{margin-top:26px; padding-top:11px; border-top:1px solid var(--rule);
        color:var(--muted); font-size:8.8pt}
@media print{
  body{padding:0; max-width:none}
  a{text-decoration:none}
  .noprint{display:none}
}
.noprint{background:#fffbe9; border:1px solid #e6d9a8; border-radius:4px;
         padding:9px 12px; margin:0 0 22px; font-size:9pt; color:#6b5a20;
         font-family:-apple-system,system-ui,sans-serif}
"""

INLINE = [
    (re.compile(r"`([^`]+)`"), lambda m: f"<code>{m.group(1)}</code>"),
    (re.compile(r"\*\*([^*]+)\*\*"), lambda m: f"<strong>{m.group(1)}</strong>"),
    (re.compile(r"(?<![\w*])\*([^*\n]+)\*(?![\w*])"), lambda m: f"<em>{m.group(1)}</em>"),
    (re.compile(r"\[([^\]]+)\]\(([^)]+)\)"), lambda m: f'<a href="{m.group(2)}">{m.group(1)}</a>'),
]


def inline(text, escape=True):
    if escape:
        text = html.escape(text, quote=False)
    # bảo vệ nội dung trong <code> khỏi các luật sau (đặc biệt là *)
    holes, out = [], []
    pos = 0
    for m in INLINE[0][0].finditer(text):
        out.append(text[pos:m.start()])
        holes.append(m.group(1))
        out.append(f"\x00{len(holes)-1}\x00")
        pos = m.end()
    out.append(text[pos:])
    text = "".join(out)
    for rx, fn in INLINE[1:]:
        text = rx.sub(fn, text)
    for i, h in enumerate(holes):
        text = text.replace(f"\x00{i}\x00", f"<code>{h}</code>")
    return text


def cells(row):
    return [c.strip() for c in row.strip().strip("|").split("|")]


def convert(md):
    lines = md.split("\n")
    out, i, n = [], 0, len(lines)
    while i < n:
        ln = lines[i]

        if ln.startswith("```"):                                   # khối mã
            i += 1
            buf = []
            while i < n and not lines[i].startswith("```"):
                buf.append(lines[i]); i += 1
            i += 1
            out.append("<pre><code>" + html.escape("\n".join(buf), quote=False) + "</code></pre>")
            continue

        if re.match(r"^\|.*\|\s*$", ln) and i + 1 < n and re.match(r"^\|[\s:\-|]+\|\s*$", lines[i+1]):
            head = cells(ln); i += 2
            body = []
            while i < n and re.match(r"^\|.*\|\s*$", lines[i]):
                body.append(cells(lines[i])); i += 1
            t = ["<table><thead><tr>"] + [f"<th>{inline(h)}</th>" for h in head] + ["</tr></thead><tbody>"]
            for r in body:
                t.append("<tr>" + "".join(f"<td>{inline(c)}</td>" for c in r) + "</tr>")
            t.append("</tbody></table>")
            out.append("".join(t))
            continue

        if ln.startswith("> "):                                     # trích dẫn
            buf = []
            while i < n and (lines[i].startswith("> ") or lines[i].strip() == ">"):
                buf.append(lines[i][2:] if len(lines[i]) > 2 else "")
                i += 1
            paras = "\n".join(buf).split("\n\n")
            out.append("<blockquote>" + "".join(f"<p>{inline(p.strip())}</p>" for p in paras if p.strip()) + "</blockquote>")
            continue

        m = re.match(r"^(#{1,6})\s+(.*)$", ln)
        if m:
            lvl = min(len(m.group(1)), 4)
            txt = inline(m.group(2))
            out.append(f'<h1 class="title">{txt}</h1>' if lvl == 1 else f"<h{lvl}>{txt}</h{lvl}>")
            i += 1
            continue

        if re.match(r"^(-{3,}|\*{3,})\s*$", ln):
            out.append("<hr>"); i += 1; continue

        if re.match(r"^\s*(\d+\.|[-*])\s+", ln):                    # danh sách
            ordered = bool(re.match(r"^\s*\d+\.", ln))
            items = []
            while i < n and re.match(r"^\s*(\d+\.|[-*])\s+", lines[i]):
                items.append(re.sub(r"^\s*(\d+\.|[-*])\s+", "", lines[i])); i += 1
            tag = "ol" if ordered else "ul"
            out.append(f"<{tag}>" + "".join(f"<li>{inline(x)}</li>" for x in items) + f"</{tag}>")
            continue

        if ln.strip() == "":
            i += 1; continue

        buf = []                                                    # đoạn văn
        while i < n and lines[i].strip() and not re.match(r"^(#{1,6}\s|```|\||>\s|-{3,}|\s*(\d+\.|[-*])\s)", lines[i]):
            buf.append(lines[i]); i += 1
        out.append(f"<p>{inline(' '.join(buf))}</p>")

    return "\n".join(out)


def main():
    md = open(SRC, encoding="utf-8").read()
    body = convert(md)

    # bọc phần Abstract cho nổi bật
    body = body.replace("<h2>Abstract</h2>", '<div class="abstract"><h2>Abstract</h2>', 1)
    body = body.replace("<hr>\n<h2>1. Introduction</h2>", '</div><h2>1. Introduction</h2>', 1)

    banner = ('<div class="noprint">Bản dựng để in. Mở file này trong trình duyệt rồi '
              '<strong>⌘P → Save as PDF</strong> (bật “Print backgrounds”). Khối này không xuất hiện trong PDF.</div>')

    doc = f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LOGOS-Σ — Whitepaper v0.1</title>
<style>{CSS}</style></head>
<body>{banner}
{body}
<div class="footer">Built from <code>docs/WHITEPAPER.md</code> by <code>docs/build_paper.py</code> —
the Markdown is the single source of truth. © 2026 Hua Van Anh Khoa.</div>
</body></html>"""

    open(OUT, "w", encoding="utf-8").write(doc)
    words = len(re.findall(r"\S+", re.sub(r"`[^`]*`", "", md)))
    print(f"✓ {OUT}")
    print(f"  {len(doc):,} byte · nguồn {words:,} từ")
    for tag in ("<h2", "<table", "<pre", "<blockquote"):
        print(f"  {tag+'>':<14} {doc.count(tag)}")


if __name__ == "__main__":
    main()
