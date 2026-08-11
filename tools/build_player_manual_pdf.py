#!/usr/bin/env python3
"""Build the illustrated PDF manual from the checked-in Markdown sources.

The PDF is intentionally a presentation artifact, not a second source of
rules. Prose comes from ``docs/PLAYER_GUIDE.md`` and the appendices come from
the generated reference Markdown. Original TIFF title art and decoded SVG map
art provide the illustrations. Run this script after regenerating the catalog
references so both editions always describe the same game data.
"""

from __future__ import annotations

import html
import io
import re
from dataclasses import dataclass
from pathlib import Path

from PIL import Image as PillowImage
from reportlab import rl_config
from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER, TA_JUSTIFY, TA_LEFT
from reportlab.lib.pagesizes import LETTER, landscape
from reportlab.lib.styles import ParagraphStyle, getSampleStyleSheet
from reportlab.lib.units import inch
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import (
    BaseDocTemplate,
    Frame,
    Image,
    KeepTogether,
    NextPageTemplate,
    PageBreak,
    PageTemplate,
    Paragraph,
    Preformatted,
    Spacer,
    Table,
    TableStyle,
)
from reportlab.platypus.tableofcontents import TableOfContents
from svglib.svglib import svg2rlg


# Keep the checked-in publication reproducible: ReportLab otherwise embeds the
# wall-clock build time and a random document identifier on every invocation.
rl_config.invariant = True


ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "output/pdf/qmajik-player-manual.pdf"
GUIDE = ROOT / "docs/PLAYER_GUIDE.md"
REFERENCES = [
    ROOT / "docs/reference/map-symbols.md",
    ROOT / "docs/reference/spells.md",
    ROOT / "docs/reference/items.md",
    ROOT / "docs/reference/monsters.md",
]

PARCHMENT = colors.HexColor("#F1E3BB")
PARCHMENT_DARK = colors.HexColor("#DDC993")
INK = colors.HexColor("#2D2116")
RED_INK = colors.HexColor("#742B21")
BLUE_INK = colors.HexColor("#243E55")
RULE = colors.HexColor("#7A5A32")
LIGHT_RULE = colors.HexColor("#B99A63")


def register_fonts() -> None:
    """Register stable host fonts, falling back to ReportLab's base fonts."""

    font_dir = Path.home() / ".local/share/fonts/liberation"
    candidates = {
        "ManualSerif": font_dir / "LiberationSerif-Regular.ttf",
        "ManualSerif-Bold": font_dir / "LiberationSerif-Bold.ttf",
        "ManualSerif-Italic": font_dir / "LiberationSerif-Italic.ttf",
        "ManualSerif-BoldItalic": font_dir / "LiberationSerif-BoldItalic.ttf",
    }
    if all(path.exists() for path in candidates.values()):
        for name, path in candidates.items():
            pdfmetrics.registerFont(TTFont(name, str(path)))
        pdfmetrics.registerFontFamily(
            "ManualSerif",
            normal="ManualSerif",
            bold="ManualSerif-Bold",
            italic="ManualSerif-Italic",
            boldItalic="ManualSerif-BoldItalic",
        )


register_fonts()
SERIF = "ManualSerif" if "ManualSerif" in pdfmetrics.getRegisteredFontNames() else "Times-Roman"
SERIF_BOLD = (
    "ManualSerif-Bold" if "ManualSerif-Bold" in pdfmetrics.getRegisteredFontNames() else "Times-Bold"
)
SERIF_ITALIC = (
    "ManualSerif-Italic"
    if "ManualSerif-Italic" in pdfmetrics.getRegisteredFontNames()
    else "Times-Italic"
)


def ascii_punctuation(text: str) -> str:
    """Replace typographic punctuation unsupported by base PDF encodings."""

    replacements = {
        "\u2010": "-",
        "\u2011": "-",
        "\u2012": "-",
        "\u2013": "-",
        "\u2014": "-",
        "\u2018": "'",
        "\u2019": "'",
        "\u201c": '"',
        "\u201d": '"',
        "\u2026": "...",
        "\u00d7": "x",
        "\u2264": "<=",
        "\u2265": ">=",
        "\u00a0": " ",
    }
    return "".join(replacements.get(character, character) for character in text)


def inline_markup(text: str) -> str:
    """Translate the small inline-Markdown subset used by the manual."""

    text = ascii_punctuation(text.strip())
    # Preserve only text from Markdown links. Relative links refer to sections
    # already included in this single PDF; external URLs remain clickable.
    links: dict[str, str] = {}
    code_spans: dict[str, str] = {}

    def save_link(match: re.Match[str]) -> str:
        key = f"@@LINK{len(links)}@@"
        label, target = match.group(1), match.group(2)
        if target.startswith(("https://", "http://")):
            links[key] = f'<link href="{html.escape(target)}" color="#243E55">{html.escape(label)}</link>'
        else:
            links[key] = f'<font color="#243E55">{html.escape(label)}</font>'
        return key

    text = re.sub(r"\[([^]]+)]\(([^)]+)\)", save_link, text)

    # Protect code before interpreting asterisks as emphasis. Mathematical
    # expressions such as `depth * 2 + 8` are ordinary Markdown code spans,
    # not an italic delimiter pair that should cross the Courier font tag.
    def save_code_span(match: re.Match[str]) -> str:
        key = f"@@CODE{len(code_spans)}@@"
        code_spans[key] = f'<font name="Courier">{html.escape(match.group(1))}</font>'
        return key

    text = re.sub(r"`([^`]+)`", save_code_span, text)
    text = html.escape(text)
    text = re.sub(r"\*\*([^*]+)\*\*", r"<b>\1</b>", text)
    text = re.sub(r"(?<!\*)\*([^*]+)\*(?!\*)", r"<i>\1</i>", text)
    for key, replacement in links.items():
        text = text.replace(key, replacement)
    for key, replacement in code_spans.items():
        text = text.replace(key, replacement)
    return text


def ink_flowable(source: PillowImage.Image, maximum_width: float, maximum_height: float) -> Image:
    """Turn a monochrome Pillow image into dark ink on transparency."""

    source = source.convert("L")
    rgba = PillowImage.new("RGBA", source.size)
    ink_rgb = (45, 33, 22)
    # Pillow 14 renamed ``getdata``. Prefer the new spelling while retaining
    # compatibility with the older Pillow packaged by some distributions.
    source_pixels = (
        source.get_flattened_data()
        if hasattr(source, "get_flattened_data")
        else source.getdata()
    )
    rgba.putdata([(*ink_rgb, value) for value in source_pixels])
    buffer = io.BytesIO()
    rgba.save(buffer, format="PNG")
    buffer.seek(0)
    image = Image(buffer)
    scale = min(maximum_width / image.imageWidth, maximum_height / image.imageHeight)
    image.drawWidth = image.imageWidth * scale
    image.drawHeight = image.imageHeight * scale
    return image


def ink_image(path: Path, maximum_width: float, maximum_height: float) -> Image:
    """Load one original monochrome TIFF as a scalable ink illustration."""

    return ink_flowable(PillowImage.open(path), maximum_width, maximum_height)


def complete_dragon(maximum_width: float, maximum_height: float) -> Image:
    """Reassemble the two title-screen dragon TIFFs at their VGA coordinates.

    `DRAG1.TIF` is only the left 240-pixel slice. The original renderer places
    `DRAG2.TIF` one pixel over its right edge and ten pixels higher, completing
    the wing, second head, and right foreleg. Treating DRAG1 as a standalone
    illustration visibly clips the creature.
    """

    left = PillowImage.open(ROOT / "original/game/qmajik/DRAG1.TIF").convert("L")
    right = PillowImage.open(ROOT / "original/game/qmajik/DRAG2.TIF").convert("L")
    source = PillowImage.new("L", (348, 279), 0)
    source.paste(left, (0, 10), left)
    source.paste(right, (239, 0), right)
    return ink_flowable(source, maximum_width, maximum_height)


def svg_flowable(path: Path, maximum_width: float, maximum_height: float):
    """Load a lossless game-art SVG and constrain it without smoothing."""

    drawing = svg2rlg(str(path))
    if drawing is None:
        return Paragraph("[image unavailable]", STYLES["TableCell"])
    scale = min(maximum_width / drawing.width, maximum_height / drawing.height)
    drawing.scale(scale, scale)
    drawing.width *= scale
    drawing.height *= scale
    return drawing


BASE_STYLES = getSampleStyleSheet()
STYLES = {
    "Body": ParagraphStyle(
        "Body",
        parent=BASE_STYLES["BodyText"],
        fontName=SERIF,
        fontSize=9.3,
        leading=12.4,
        textColor=INK,
        alignment=TA_JUSTIFY,
        spaceAfter=7,
        allowWidows=0,
        allowOrphans=0,
    ),
    "Heading1": ParagraphStyle(
        "Heading1",
        parent=BASE_STYLES["Heading1"],
        fontName=SERIF_BOLD,
        fontSize=21,
        leading=24,
        textColor=RED_INK,
        alignment=TA_CENTER,
        spaceBefore=12,
        spaceAfter=13,
        keepWithNext=True,
    ),
    "Heading2": ParagraphStyle(
        "Heading2",
        parent=BASE_STYLES["Heading2"],
        fontName=SERIF_BOLD,
        fontSize=14,
        leading=17,
        textColor=BLUE_INK,
        spaceBefore=13,
        spaceAfter=7,
        keepWithNext=True,
    ),
    "ReferenceHeading2": ParagraphStyle(
        "ReferenceHeading2",
        parent=BASE_STYLES["Heading2"],
        fontName=SERIF_BOLD,
        fontSize=11,
        leading=13,
        textColor=BLUE_INK,
        spaceBefore=8,
        spaceAfter=4,
        keepWithNext=True,
    ),
    "Heading3": ParagraphStyle(
        "Heading3",
        parent=BASE_STYLES["Heading3"],
        fontName=SERIF_BOLD,
        fontSize=11,
        leading=14,
        textColor=RED_INK,
        spaceBefore=9,
        spaceAfter=5,
        keepWithNext=True,
    ),
    "Heading4": ParagraphStyle(
        "Heading4",
        parent=BASE_STYLES["Heading3"],
        fontName=SERIF_BOLD,
        fontSize=9.8,
        leading=12,
        textColor=BLUE_INK,
        spaceBefore=7,
        spaceAfter=4,
        keepWithNext=True,
    ),
    "Bullet": ParagraphStyle(
        "Bullet",
        parent=BASE_STYLES["BodyText"],
        fontName=SERIF,
        fontSize=9.1,
        leading=12,
        leftIndent=16,
        firstLineIndent=-8,
        bulletIndent=4,
        textColor=INK,
        spaceAfter=3,
    ),
    "Quote": ParagraphStyle(
        "Quote",
        parent=BASE_STYLES["BodyText"],
        fontName=SERIF_ITALIC,
        fontSize=10,
        leading=13,
        leftIndent=22,
        rightIndent=22,
        textColor=RED_INK,
        spaceBefore=6,
        spaceAfter=9,
    ),
    "Code": ParagraphStyle(
        "Code",
        parent=BASE_STYLES["Code"],
        fontName="Courier",
        fontSize=7.5,
        leading=9.5,
        textColor=INK,
        backColor=PARCHMENT_DARK,
        borderColor=LIGHT_RULE,
        borderWidth=0.5,
        borderPadding=6,
        spaceBefore=5,
        spaceAfter=8,
    ),
    "TableCell": ParagraphStyle(
        "TableCell",
        parent=BASE_STYLES["BodyText"],
        fontName=SERIF,
        fontSize=6.4,
        leading=7.4,
        textColor=INK,
    ),
    "TableHeader": ParagraphStyle(
        "TableHeader",
        parent=BASE_STYLES["BodyText"],
        fontName=SERIF_BOLD,
        fontSize=6.4,
        leading=7.4,
        textColor=colors.white,
        alignment=TA_CENTER,
    ),
    "ContentsTitle": ParagraphStyle(
        "ContentsTitle",
        parent=BASE_STYLES["Heading1"],
        fontName=SERIF_BOLD,
        fontSize=20,
        textColor=RED_INK,
        alignment=TA_CENTER,
        spaceAfter=16,
    ),
}


class ManualDocument(BaseDocTemplate):
    """Page-template document that also records heading destinations."""

    def __init__(self, output: Path):
        super().__init__(
            str(output),
            pagesize=LETTER,
            title="Quik Majik Adventure Player's Manual",
            author="Quik Majik Adventure reconstruction project",
            subject="Complete illustrated player guide and game-data reference",
        )
        portrait_frame = Frame(0.65 * inch, 0.62 * inch, 7.2 * inch, 9.65 * inch, id="portrait")
        wide = landscape(LETTER)
        landscape_frame = Frame(0.43 * inch, 0.48 * inch, wide[0] - 0.86 * inch, wide[1] - 0.93 * inch, id="landscape")
        cover_frame = Frame(0.75 * inch, 0.55 * inch, 7 * inch, 9.9 * inch, id="cover")
        self.addPageTemplates(
            [
                PageTemplate(id="Cover", frames=[cover_frame], pagesize=LETTER, onPage=draw_cover_page),
                PageTemplate(id="Body", frames=[portrait_frame], pagesize=LETTER, onPage=draw_body_page),
                PageTemplate(id="Landscape", frames=[landscape_frame], pagesize=wide, onPage=draw_body_page),
            ]
        )
        self._heading_counter = 0

    def beforeDocument(self) -> None:  # noqa: N802 - ReportLab callback name
        """Reset stable bookmark identifiers at the start of every TOC pass."""

        self._heading_counter = 0

    def afterFlowable(self, flowable) -> None:  # noqa: N802 - ReportLab callback name
        if not isinstance(flowable, Paragraph):
            return
        if flowable.style.name not in {"Heading1", "Heading2"}:
            return
        level = 0 if flowable.style.name == "Heading1" else 1
        text = flowable.getPlainText()
        key = f"heading-{self._heading_counter}"
        self._heading_counter += 1
        self.canv.bookmarkPage(key)
        self.canv.addOutlineEntry(text, key, level=level, closed=level == 0)
        self.notify("TOCEntry", (level, text, self.page, key))


def draw_corner_ornament(canvas, x: float, y: float, horizontal: int, vertical: int) -> None:
    """Draw a small original knot-like corner mark using simple ink strokes."""

    canvas.saveState()
    canvas.setStrokeColor(RULE)
    canvas.setLineWidth(0.8)
    canvas.line(x, y, x + horizontal * 18, y)
    canvas.line(x, y, x, y + vertical * 18)
    canvas.circle(x + horizontal * 5, y + vertical * 5, 2.2, stroke=1, fill=0)
    canvas.line(x + horizontal * 3, y + vertical * 8, x + horizontal * 8, y + vertical * 3)
    canvas.restoreState()


def draw_frame(canvas, page_size) -> None:
    """Paint parchment, double rules, and four corner ornaments."""

    width, height = page_size
    canvas.saveState()
    canvas.setFillColor(PARCHMENT)
    canvas.rect(0, 0, width, height, fill=1, stroke=0)
    canvas.setStrokeColor(RULE)
    canvas.setLineWidth(1.2)
    canvas.rect(18, 18, width - 36, height - 36, fill=0, stroke=1)
    canvas.setLineWidth(0.35)
    canvas.rect(22, 22, width - 44, height - 44, fill=0, stroke=1)
    draw_corner_ornament(canvas, 25, 25, 1, 1)
    draw_corner_ornament(canvas, width - 25, 25, -1, 1)
    draw_corner_ornament(canvas, 25, height - 25, 1, -1)
    draw_corner_ornament(canvas, width - 25, height - 25, -1, -1)
    canvas.restoreState()


def draw_cover_page(canvas, document) -> None:
    """Draw the unnumbered cover parchment and border."""

    draw_frame(canvas, canvas._pagesize)


def draw_body_page(canvas, document) -> None:
    """Draw running title, folio, parchment, and border on content pages."""

    # ``BaseDocTemplate.pagesize`` retains its initial portrait value even
    # while a landscape PageTemplate is active. The canvas carries the actual
    # size of the current page, which keeps the parchment and folio aligned
    # with both orientations.
    draw_frame(canvas, canvas._pagesize)
    width, height = canvas._pagesize
    canvas.saveState()
    canvas.setFont(SERIF_ITALIC, 7.5)
    canvas.setFillColor(RULE)
    canvas.drawCentredString(width / 2, height - 32, "QUIK MAJIK ADVENTURE - PLAYER'S MANUAL")
    canvas.setFont(SERIF_BOLD, 8)
    canvas.drawCentredString(width / 2, 29, str(document.page - 1))
    canvas.restoreState()


@dataclass
class MarkdownTable:
    """One parsed pipe table plus the source directory for image resolution."""

    rows: list[list[str]]
    source_directory: Path
    source_name: str


def parse_pipe_row(line: str) -> list[str]:
    """Split a generated Markdown row while respecting escaped pipe marks."""

    content = line.strip().strip("|")
    cells = re.split(r"(?<!\\)\|", content)
    return [cell.strip().replace("\\|", "|") for cell in cells]


def table_widths(source_name: str, columns: int, available: float) -> list[float]:
    """Choose readable column proportions for each generated appendix."""

    profiles = {
        "items.md": [0.055, 0.09, 0.18, 0.045, 0.045, 0.055, 0.085, 0.085, 0.15, 0.21],
        "monsters.md": [0.045, 0.145] + [0.04] * 15 + [0.21],
        "spells.md": [0.05, 0.035, 0.105, 0.085, 0.04, 0.04, 0.05, 0.22, 0.11, 0.14, 0.13],
        "map-symbols.md": [0.09, 0.2, 0.42, 0.29],
    }
    profile = profiles.get(source_name)
    if profile is None or len(profile) != columns:
        profile = [1 / columns] * columns
    total = sum(profile)
    return [available * value / total for value in profile]


def table_cell(cell: str, source_directory: Path, header: bool = False):
    """Create a paragraph or exact SVG flowable for one Markdown table cell."""

    image_match = re.search(r'<img src="([^"]+)"[^>]*alt="([^"]*)"[^>]*>', cell)
    if image_match:
        image_path = (source_directory / image_match.group(1)).resolve()
        return svg_flowable(image_path, 24, 28)
    style = STYLES["TableHeader"] if header else STYLES["TableCell"]
    cell = re.sub(r"</?[^>]+>", "", cell)
    return Paragraph(inline_markup(cell), style)


def build_table(table: MarkdownTable, available_width: float, main_guide: bool):
    """Convert a parsed Markdown table to a repeating, page-splittable table."""

    if not table.rows:
        return Spacer(1, 1)
    columns = max(len(row) for row in table.rows)
    normalized = [row + [""] * (columns - len(row)) for row in table.rows]
    data = [
        [table_cell(cell, table.source_directory, header=row_index == 0) for cell in row]
        for row_index, row in enumerate(normalized)
    ]
    widths = table_widths(table.source_name, columns, available_width)
    if main_guide and table.source_name == GUIDE.name:
        # Manual tables are normally two or three prose columns and need a
        # roomier type size than dense catalog appendices.
        widths = [available_width / columns] * columns
        for row in data:
            for cell in row:
                if isinstance(cell, Paragraph):
                    cell.style = ParagraphStyle(
                        "GuideTableCell",
                        parent=cell.style,
                        fontSize=7.6,
                        leading=9.3,
                    )
    result = Table(data, colWidths=widths, repeatRows=1, splitByRow=1, hAlign="LEFT")
    result.setStyle(
        TableStyle(
            [
                ("BACKGROUND", (0, 0), (-1, 0), BLUE_INK),
                ("TEXTCOLOR", (0, 0), (-1, 0), colors.white),
                ("BACKGROUND", (0, 1), (-1, -1), colors.HexColor("#F7EDCF")),
                ("ROWBACKGROUNDS", (0, 1), (-1, -1), [colors.HexColor("#F7EDCF"), PARCHMENT]),
                ("GRID", (0, 0), (-1, -1), 0.35, LIGHT_RULE),
                ("BOX", (0, 0), (-1, -1), 0.8, RULE),
                ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
                ("LEFTPADDING", (0, 0), (-1, -1), 2.2),
                ("RIGHTPADDING", (0, 0), (-1, -1), 2.2),
                ("TOPPADDING", (0, 0), (-1, -1), 2.2),
                ("BOTTOMPADDING", (0, 0), (-1, -1), 2.2),
            ]
        )
    )
    return result


def markdown_flowables(path: Path, available_width: float, reference: bool = False):
    """Parse the repository's constrained Markdown dialect into flowables."""

    lines = path.read_text(encoding="utf-8").splitlines()
    output = []
    paragraph_lines: list[str] = []
    code_lines: list[str] = []
    in_code = False

    def flush_paragraph() -> None:
        if paragraph_lines:
            output.append(Paragraph(inline_markup(" ".join(paragraph_lines)), STYLES["Body"]))
            paragraph_lines.clear()

    index = 0
    while index < len(lines):
        line = lines[index]
        stripped = line.strip()
        if stripped.startswith("```"):
            flush_paragraph()
            if in_code:
                output.append(Preformatted(ascii_punctuation("\n".join(code_lines)), STYLES["Code"]))
                code_lines.clear()
                in_code = False
            else:
                in_code = True
            index += 1
            continue
        if in_code:
            code_lines.append(line)
            index += 1
            continue
        if not stripped:
            flush_paragraph()
            index += 1
            continue
        if stripped.startswith("|") and index + 1 < len(lines) and re.match(r"^\s*\|?\s*:?-+", lines[index + 1]):
            flush_paragraph()
            rows = [parse_pipe_row(line)]
            index += 2  # Skip the Markdown alignment row.
            while index < len(lines) and lines[index].strip().startswith("|"):
                rows.append(parse_pipe_row(lines[index]))
                index += 1
            output.append(
                build_table(
                    MarkdownTable(rows, path.parent, path.name),
                    available_width,
                    main_guide=not reference,
                )
            )
            output.append(Spacer(1, 8))
            continue
        heading = re.match(r"^(#{1,4})\s+(.+)$", stripped)
        if heading:
            flush_paragraph()
            level = len(heading.group(1))
            title = inline_markup(heading.group(2))
            style = (
                STYLES["ReferenceHeading2"]
                if reference and level == 2
                else STYLES[f"Heading{level}"]
            )
            output.append(Paragraph(title, style))
            index += 1
            continue
        image_match = re.match(r"^!\[([^]]*)]\(([^)]+)\)$", stripped)
        if image_match:
            flush_paragraph()
            image_path = (path.parent / image_match.group(2)).resolve()
            output.append(svg_flowable(image_path, 72, 83))
            output.append(Spacer(1, 5))
            index += 1
            continue
        if stripped.startswith(">"):
            flush_paragraph()
            quote_lines = []
            while index < len(lines) and lines[index].strip().startswith(">"):
                quote_lines.append(lines[index].strip()[1:].strip())
                index += 1
            output.append(Paragraph(inline_markup(" ".join(quote_lines)), STYLES["Quote"]))
            continue
        bullet = re.match(r"^[-*]\s+(.+)$", stripped)
        numbered = re.match(r"^(\d+)\.\s+(.+)$", stripped)
        if bullet or numbered:
            flush_paragraph()
            if bullet:
                marker, content = "-", bullet.group(1)
            else:
                marker, content = f"{numbered.group(1)}.", numbered.group(2)
            output.append(Paragraph(inline_markup(content), STYLES["Bullet"], bulletText=marker))
            index += 1
            continue
        paragraph_lines.append(stripped)
        index += 1
    flush_paragraph()
    return output


def cover_story() -> list:
    """Compose a period-inspired but original fantasy manual cover."""

    logo = ink_image(ROOT / "original/game/qmajik/MAJLOGO.TIF", 5.6 * inch, 1.7 * inch)
    dragon = complete_dragon(5.25 * inch, 4.6 * inch)
    title_style = ParagraphStyle(
        "CoverTitle",
        fontName=SERIF_BOLD,
        fontSize=30,
        leading=33,
        alignment=TA_CENTER,
        textColor=RED_INK,
        spaceAfter=5,
    )
    subtitle_style = ParagraphStyle(
        "CoverSubtitle",
        fontName=SERIF_BOLD,
        fontSize=15,
        leading=18,
        alignment=TA_CENTER,
        textColor=BLUE_INK,
    )
    small_style = ParagraphStyle(
        "CoverSmall",
        fontName=SERIF_ITALIC,
        fontSize=9,
        leading=12,
        alignment=TA_CENTER,
        textColor=INK,
    )
    return [
        Spacer(1, 0.28 * inch),
        logo,
        Spacer(1, 0.12 * inch),
        Paragraph("QUIK MAJIK ADVENTURE", title_style),
        Paragraph("THE ILLUSTRATED PLAYER'S MANUAL", subtitle_style),
        Spacer(1, 0.12 * inch),
        dragon,
        Spacer(1, 0.12 * inch),
        Paragraph("Rules - Commands - Sorcery - Bestiary - Artifacts - Survival", small_style),
        Spacer(1, 0.22 * inch),
        Paragraph("FULL CAMPAIGN EDITION - RECOVERED RULES RESTORED", small_style),
        NextPageTemplate("Body"),
        PageBreak(),
    ]


def build_pdf() -> None:
    """Assemble, index, and write the complete manual."""

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    document = ManualDocument(OUTPUT)
    story = cover_story()

    toc = TableOfContents()
    toc.levelStyles = [
        ParagraphStyle(
            "TOC1",
            fontName=SERIF_BOLD,
            fontSize=10,
            leading=13,
            leftIndent=8,
            firstLineIndent=-8,
            textColor=RED_INK,
            spaceBefore=3,
        ),
        ParagraphStyle(
            "TOC2",
            fontName=SERIF,
            fontSize=8.5,
            leading=11,
            leftIndent=24,
            firstLineIndent=-8,
            textColor=INK,
        ),
    ]
    story.extend(
        [
            Paragraph("CONTENTS", STYLES["ContentsTitle"]),
            toc,
            PageBreak(),
        ]
    )
    story.extend(markdown_flowables(GUIDE, 7.2 * inch))

    story.extend([NextPageTemplate("Landscape"), PageBreak()])
    for reference_index, reference in enumerate(REFERENCES):
        if reference_index:
            story.append(PageBreak())
        story.extend(markdown_flowables(reference, 10.1 * inch, reference=True))

    document.multiBuild(story)
    print(f"wrote {OUTPUT.relative_to(ROOT)}")


if __name__ == "__main__":
    build_pdf()
