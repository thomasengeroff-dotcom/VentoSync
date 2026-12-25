#!/usr/bin/env python3
"""Builds the VentoSync manuals (PDF) from the Markdown chapters in de/kapitel/.

Usage (from any directory):
    python3 -m pip install weasyprint==70.0 markdown==3.11.5
    python3 documentation/manual/build.py

Content lives in de/kapitel/*.md, the shared design in stil/handbuch.css, line drawings in figuren/*.svg.
See README.md for the additional Markdown syntax.
"""

import html
import json
import re
import sys
from pathlib import Path

import markdown
from weasyprint import HTML

ROOT = Path(__file__).resolve().parent
REPO = ROOT.parent.parent
CSS = (ROOT / "stil" / "handbuch.css").read_text(encoding="utf-8")
COLOURS = dict(re.findall(r"--([\w-]+):\s*(#[0-9a-fA-F]{6})\s*;", CSS))
MONTHS = ("Januar Februar März April Mai Juni Juli August September Oktober November Dezember").split()


def render_figure(match: re.Match) -> str:
    """Inline an SVG; {{colour}} tokens take the colours of the stylesheet."""
    name, caption = match.group(1), (match.group(2) or "").strip()
    svg = (ROOT / "figuren" / f"{name}.svg").read_text(encoding="utf-8")
    svg = re.sub(r"\{\{([\w-]+)\}\}", lambda m: COLOURS[m.group(1)], svg)
    svg = svg.replace('href="', f'href="{(ROOT / "figuren").as_uri()}/')
    svg = re.sub(r"\n\s*", " ", svg)
    return f"\n\n<figure>{svg}<figcaption>{caption}</figcaption></figure>\n\n"


def expand_macros(text: str) -> str:
    text = re.sub(r"\{\{figur:([\w-]+)(?:\|(.*?))?\}\}", render_figure, text)
    text = re.sub(r"\{\{foto:(.*?)\}\}", r'<div class="foto-fehlt"><b>Foto folgt</b>\1</div>', text)
    text = re.sub(r"\[\[(\w+)\]\]", r'<span class="nr">\1</span>', text)
    text = re.sub(r"\(\((an|aus|schwach|puls)\)\)", r'<span class="led \1"></span>', text)
    return text.replace("{{raumweit}}", '<span class="raum">RAUMWEIT</span>')


def convert(chapter: str) -> str:
    source = (ROOT / "de" / "kapitel" / f"{chapter}.md").read_text(encoding="utf-8")
    body = markdown.markdown(
        expand_macros(source),
        extensions=["tables", "attr_list", "md_in_html", "admonition", "fenced_code", "sane_lists"],
        output_format="html",
    )
    # A picture that stands alone becomes a figure; its alt text is also the caption.
    body = re.sub(r'<p>(<img alt="([^"]*)"[^>]*>)</p>', r"<figure>\1<figcaption>\2</figcaption></figure>", body)
    return body


def build(document: dict, version: str, date: str) -> Path:
    body = "\n".join(convert(chapter) for chapter in document["kapitel"])
    ids = set(re.findall(r'\bid="([^"]+)"', body))

    # Number the headings and collect the table of contents.
    counters, entries = [0, 0], []

    def number(match: re.Match) -> str:
        level, attributes, title = int(match.group(1)), match.group(2), match.group(3)
        if level == 1:
            counters[:] = [counters[0] + 1, 0]
            label = f"{counters[0]}"
        else:
            counters[1] += 1
            label = f"{counters[0]}.{counters[1]}"
        found = re.search(r'id="([^"]+)"', attributes)
        anchor = found.group(1) if found else f"k{label.replace('.', '-')}"
        if not found:
            attributes += f' id="{anchor}"'
        entries.append(f'<a class="e{level}" href="#{anchor}">{label}&ensp;{title}</a>')
        return f"<h{level}{attributes}>{label}&ensp;{title}</h{level}>"

    body = re.sub(r"<h([12])([^>]*)>(.*?)</h\1>", number, body)

    # Cross references: links to chapters this document does not contain become plain text.
    def reference(match: re.Match) -> str:
        if match.group(1) in ids:
            return f'<a class="seite" href="#{match.group(1)}">{match.group(2)}</a>'
        return f"{match.group(2)} (siehe Benutzerhandbuch)"

    body = re.sub(r'<a href="#([^"]+)">(.*?)</a>', reference, body)

    title = html.escape(document["titel"])
    page = f"""<!DOCTYPE html><html lang="de"><head><meta charset="utf-8"><title>VentoSync {title}</title>
<meta name="author" content="VentoSync"><style>{CSS}</style></head><body>
<section class="titelseite"><div class="oben"><div class="marke">VentoSync</div>
<div class="titel" data-fuss="VentoSync {title} · Firmware {version}">{title}</div>
<div class="unter">{document["untertitel"]}<br><br>Platine PCB v2.0 · Firmware ab {version}</div></div>
<img src="{(ROOT / "figuren" / "platine-v2.png").as_uri()}" alt="VentoSync-Platine v2.0">
<div class="hinweis">VentoSync ist ein unabhängiges Open-Source-Projekt und steht in keiner Verbindung zur VentoMaxx GmbH.
Der Markenname dient nur der Angabe der Kompatibilität.</div>
<div class="unten">{document["fuss"]} · {date}</div></section>
<section class="inhalt"><h1>Inhalt</h1>{"".join(entries)}</section>{body}</body></html>"""

    # Pictures in chapters are addressed relative to the repository root.
    target = ROOT / document["datei"]
    HTML(string=page, base_url=f"{REPO.as_uri()}/", ).write_pdf(
        target, stylesheets=None, optimize_images=True, jpeg_quality=82, dpi=170, pdf_tags=True)
    return target


def main() -> int:
    config = json.loads((ROOT / "de" / "dokumente.json").read_text(encoding="utf-8"))
    version_info = json.loads((REPO / "version.json").read_text(encoding="utf-8"))
    year, month, _ = config["stand"].split("-")
    for document in config["dokumente"]:
        target = build(document, version_info["project_version"], f"{MONTHS[int(month) - 1]} {year}")
        print(f"{target.relative_to(REPO)} ({target.stat().st_size // 1024} KB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
