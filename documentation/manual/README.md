# VentoSync manuals (PDF)

Source of the two German manuals for PCB v2.0:

| File | Content |
|---|---|
| `VentoSync-Kurzanleitung.pdf` | Quick guide: wiring, installation, commissioning |
| `VentoSync-Benutzerhandbuch.pdf` | Complete user manual |

Both PDFs are generated. Edit the sources, never the PDFs.

## Build

```bash
python3 -m pip install weasyprint==70.0 markdown==3.11.5
python3 documentation/manual/build.py
```

Commit the rebuilt PDFs together with the changed sources. CI does not build them.

## Where to change what

| Change | File |
|---|---|
| Colours, font, font size | variables in `:root` at the top of `stil/handbuch.css` (applies to both PDFs and the drawings) |
| Page layout, boxes, tables | `stil/handbuch.css` |
| Text | `de/kapitel/*.md` (chapters used by both PDFs exist only once) |
| Chapter order, titles, date, draft note, firmware version the texts were checked against (`firmware`) | `de/dokumente.json` |
| Drawings | `figuren/*.svg` (`{{akzent}}` etc. are replaced by the CSS colours) |

## Additional Markdown syntax

| Syntax | Result |
|---|---|
| `!!! gefahr "GEFAHR"`, `vorsicht`, `hinweis` | warning box, content indented by 4 spaces |
| `# Titel {: #anker }` | heading with anchor; add `.neue-seite` to start a new page |
| `[Text](#anker)` | cross reference with page number, or a pointer to the user manual if the chapter is not in the document |
| `{{figur:platine\|Caption}}` | drawing from `figuren/` |
| `{{foto:Description}}` | placeholder for a missing photo |
| `![Caption](path/from/repo/root.jpg)` | picture with caption |
| `[[1]]`, `{{raumweit}}` | number badge, room-wide badge |
| `((an))`, `((schwach))`, `((puls))`, `((aus))` | LED symbols |
| `<div class="zwei" markdown="1">` | two columns |

The texts and drawings are our own. Do not copy text, drawings or logos from the VentoMaxx documentation.
The font Inter is licensed under the SIL Open Font License (`stil/schrift/LICENSE.txt`).
