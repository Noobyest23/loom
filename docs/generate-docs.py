import json
import re
import textwrap
from pathlib import Path

DOCS_DIR = Path(__file__).resolve().parent
ROOT_DIR = DOCS_DIR.parent
SRC_DIR = ROOT_DIR / "src"
CONTENT_DIR = DOCS_DIR / "content"
INDEX_FILE = DOCS_DIR / "index.html"

CPP_EXTENSIONS = {".h", ".hpp", ".hh", ".hxx", ".cpp", ".cc", ".cxx", ".c"}
SKIP_FILENAMES = {"glad.c"}
SKIP_DIRS = {".build", ".bin", ".git", "build", "target", "third_party"}


def should_skip_path(path: Path) -> bool:
    if path.name in SKIP_FILENAMES:
        return True
    return any(part in SKIP_DIRS for part in path.parts)


def iter_cpp_files(root_dir: Path):
    for file_path in sorted(root_dir.rglob("*")):
        if not file_path.is_file():
            continue
        if file_path.suffix not in CPP_EXTENSIONS:
            continue
        if should_skip_path(file_path):
            continue
        yield file_path


def parse_cpp_inheritance(root_dir: Path):
    """
    Scans C++ headers/sources for class/struct inheritance declarations like:
      class Object3D : public Object
      class Object : public Instance, public std::enable_shared_from_this<Object>
    Returns (parents_map, children_map).
    """
    class_pattern = re.compile(
        r"\b(?:class|struct)\s+([A-Za-z_]\w*)\s*:\s*([^\{;]+)\{",
        re.MULTILINE,
    )
    base_pattern = re.compile(r"\b(?:public|protected|private)?\s*([A-Za-z_]\w*(?:::[A-Za-z_]\w*)*)")

    parents_map = {}
    children_map = {}

    for file_path in iter_cpp_files(root_dir):
        if file_path.suffix not in {".h", ".hpp", ".hh", ".hxx"}:
            continue
        try:
            content = file_path.read_text(encoding="utf-8")
        except Exception:
            continue

        # Strip comments before matching class declarations
        no_block = re.sub(r"/\*.*?\*/", " ", content, flags=re.DOTALL)
        no_comments = re.sub(r"//[^\n\r]*", " ", no_block)

        for match in class_pattern.finditer(no_comments):
            cls_name = match.group(1)
            bases_raw = match.group(2)
            bases = []
            for part in bases_raw.split(","):
                part = part.strip()
                base_match = base_pattern.match(part)
                if not base_match:
                    continue
                base_name = base_match.group(1)
                if "::" in base_name or base_name.startswith("std"):
                    continue
                if base_name not in bases:
                    bases.append(base_name)
            if bases:
                parents_map[cls_name] = bases
                for base in bases:
                    children_map.setdefault(base, [])
                    if cls_name not in children_map[base]:
                        children_map[base].append(cls_name)

    return parents_map, children_map


def clean_block_comment_body(raw_body: str) -> str:
    lines = raw_body.splitlines()
    cleaned = []
    for line in lines:
        stripped = line.lstrip()
        if stripped.startswith("*"):
            stripped = stripped[1:]
            if stripped.startswith(" "):
                stripped = stripped[1:]
            cleaned.append(stripped)
        else:
            cleaned.append(line)
    return textwrap.dedent("\n".join(cleaned)).strip()


def extract_cpp_exports(content: str):
    """
    Extracts (@export path, comment_body) tuples from C++ source/header text.
    Supports:
      1) // @export path
         /*
         body
         */
      2) /* @export path
         body
         */
         or /** @export path ... */
      3) // @export path
         /// line 1 (or // line 1)
         /// line 2
    """
    pattern = re.compile(
        r"(?:"
        r"//\s*@export\s+([^\n\r]+)[\r\n]+\s*/\*(.*?)\*/"
        r"|"
        r"/\*\*?\s*(?:\*\s*)?@export\s+([^\n\r]+)[\r\n]+(.*?)\*/"
        r"|"
        r"//\s*@export\s+([^\n\r]+)((?:[\r\n]+\s*//(?!/\s*@export)[^\n\r]*)+)"
        r")",
        re.DOTALL,
    )

    exports = []
    for match in pattern.finditer(content):
        if match.group(1) is not None:
            export_path = match.group(1).strip()
            body = clean_block_comment_body(match.group(2))
        elif match.group(3) is not None:
            export_path = match.group(3).strip()
            body = clean_block_comment_body(match.group(4))
        else:
            export_path = match.group(5).strip()
            raw_lines = match.group(6).splitlines()
            body_lines = []
            for line in raw_lines:
                s = line.lstrip()
                if s.startswith("///"):
                    s = s[3:]
                elif s.startswith("//"):
                    s = s[2:]
                if s.startswith(" "):
                    s = s[1:]
                body_lines.append(s)
            body = "\n".join(body_lines).strip()
        exports.append((export_path, body))
    return exports


def format_comment_body(comment_body: str) -> str:
    preserved_blocks = []

    def save_block(match_obj):
        preserved_blocks.append(match_obj.group(0))
        return f"___PRESERVED_BLOCK_{len(preserved_blocks) - 1}___"

    block_tags = r"(?:pre|table|ul|ol|blockquote|div)"
    temp_body = re.sub(
        rf"<({block_tags})(?:\s[^>]*)?>.*?</\1>",
        save_block,
        comment_body,
        flags=re.DOTALL | re.IGNORECASE,
    )

    paragraphs = [p.strip() for p in temp_body.split("\n\n") if p.strip()]
    formatted_chunks = []

    for block in paragraphs:
        if re.fullmatch(r"___PRESERVED_BLOCK_\d+___", block):
            formatted_chunks.append(block)
        elif re.match(r"^<(?:p|h[1-6]|hr)\b", block, flags=re.IGNORECASE):
            formatted_chunks.append(block)
        elif "___PRESERVED_BLOCK_" in block:
            # Handle inline label like <b>Usage:</b>\n___PRESERVED_BLOCK_0___
            parts = re.split(r"(___PRESERVED_BLOCK_\d+___)", block)
            out_parts = []
            for part in parts:
                part_s = part.strip()
                if not part_s:
                    continue
                if re.fullmatch(r"___PRESERVED_BLOCK_\d+___", part_s) or re.match(r"^<(?:p|h[1-6]|hr)\b", part_s, flags=re.IGNORECASE):
                    out_parts.append(part_s)
                else:
                    out_parts.append(f"<p>{part_s.replace(chr(10), '<br>')}</p>")
            formatted_chunks.append("\n".join(out_parts))
        else:
            formatted_chunks.append(f"<p>{block.replace(chr(10), '<br>')}</p>")

    formatted_body = "\n".join(formatted_chunks)
    for i, preserved in enumerate(preserved_blocks):
        formatted_body = formatted_body.replace(f"___PRESERVED_BLOCK_{i}___", preserved)
    return formatted_body


def make_slug(path_segments):
    raw = "-".join(path_segments).lower()
    slug = re.sub(r"[^a-z0-9\-_]+", "-", raw).strip("-")
    return slug or "index"


def make_anchor_id(anchor: str) -> str:
    cleaned = anchor.replace("#", "-").replace(".", "-").replace("()", "")
    cleaned = re.sub(r"\s+", "-", cleaned)
    cleaned = re.sub(r"[^A-Za-z0-9_\-:]", "", cleaned)
    return cleaned.strip("-")


def format_title(segment: str) -> str:
    if segment == "Config":
        return ".loom/config.ini"
    if segment == "InputEvent":
        return "InputEvent"
    if segment == "SilkScripting":
        return "Silk Scripting"
    return segment


def resolve_inheritance_segments(path_segments, parents_map):
    """
    If a page corresponds to a C++ class in parents_map whose path isn't already
    prefixed by its C++ inheritance chain, expand it to match object inheritance.
    """
    if not path_segments:
        return path_segments
    leaf = path_segments[-1]
    if leaf not in parents_map:
        return path_segments

    chain = [leaf]
    cur = leaf
    seen = {leaf}
    while cur in parents_map:
        parent = parents_map[cur][0]
        if parent in seen:
            break
        seen.add(parent)
        chain.append(parent)
        cur = parent
    chain.reverse()

    if path_segments[-len(chain):] == chain:
        return path_segments
    return chain


def parse_cpp_comments(root_dir: Path):
    parents_map, children_map = parse_cpp_inheritance(root_dir)
    pages = {}

    resolved_root = root_dir.resolve()
    print(f" Scanning directory: {resolved_root}")

    files_scanned = 0
    exports_found = 0

    for file_path in iter_cpp_files(root_dir):
        files_scanned += 1
        try:
            content = file_path.read_text(encoding="utf-8")
        except Exception as e:
            print(f"   [Error] Could not read file {file_path}: {e}")
            continue

        exports = extract_cpp_exports(content)
        if not exports:
            continue

        print(f" Checking: {file_path}")
        for export_path, comment_body in exports:
            exports_found += 1
            print(f"   ├──  Found @export: {export_path}")

            formatted_body = format_comment_body(comment_body)

            is_top_level = False
            if export_path.startswith("#"):
                is_top_level = True
                export_path = export_path.lstrip("#").strip()

            parts = export_path.split("#", 1)
            raw_path = parts[0].strip()
            anchor = parts[1].strip() if len(parts) > 1 else ""

            path_segments = [p.strip() for p in raw_path.split("/") if p.strip()]
            if not is_top_level:
                path_segments = resolve_inheritance_segments(path_segments, parents_map)

            slug = make_slug(path_segments)
            raw_title = path_segments[-1] if path_segments else "Loom"
            title = format_title(raw_title)

            if slug not in pages:
                pages[slug] = {
                    "slug": slug,
                    "title": title,
                    "class_name": raw_title,
                    "path_segments": path_segments,
                    "top_level": is_top_level,
                    "sections": [],
                }

            pages[slug]["sections"].append({
                "anchor": anchor,
                "body": formatted_body,
            })

    print(f"\n Scan Summary: Scanned {files_scanned} C/C++ files | Found {exports_found} @export doc blocks.\n")

    class_to_slug = {
        info["class_name"]: slug
        for slug, info in pages.items()
        if not info["top_level"]
    }

    processed_pages = {}
    for slug, data in pages.items():
        content_html = f"<h1>{data['title']}</h1>\n"

        # Render C++ inheritance block when applicable
        cls_name = data["class_name"]
        if not data["top_level"] and (cls_name in parents_map or cls_name in children_map):
            ancestors = []
            cur = cls_name
            seen = {cls_name}
            while cur in parents_map:
                parent = parents_map[cur][0]
                if parent in seen:
                    break
                seen.add(parent)
                ancestors.append(parent)
                cur = parent
            ancestors.reverse()

            derived = sorted(c for c in children_map.get(cls_name, []) if c in class_to_slug)

            if ancestors or derived:
                lines = []
                if ancestors:
                    links = []
                    for anc in ancestors:
                        if anc in class_to_slug:
                            links.append(f'<a href="#{class_to_slug[anc]}" data-page="{class_to_slug[anc]}">{anc}</a>')
                        else:
                            links.append(anc)
                    lines.append(f'<div><strong>Inherits:</strong> {" &rsaquo; ".join(links)}</div>')
                if derived:
                    child_links = [
                        f'<a href="#{class_to_slug[d]}" data-page="{class_to_slug[d]}">{d}</a>'
                        for d in derived
                    ]
                    lines.append(f'<div><strong>Inherited by:</strong> {", ".join(child_links)}</div>')
                content_html += '<div class="inheritance-box">\n  ' + "\n  ".join(lines) + "\n</div>\n"

        intro_sections = [sec for sec in data["sections"] if not sec["anchor"]]
        anchored_sections = [sec for sec in data["sections"] if sec["anchor"]]

        for sec in intro_sections:
            content_html += f'<div class="doc-section">\n  {sec["body"]}\n</div>\n'

        if len(anchored_sections) > 1:
            content_html += '<div class="table-of-contents">\n'
            content_html += '  <h2>Table of Contents</h2>\n'
            content_html += '  <ul>\n'
            for sec in anchored_sections:
                anchor_id = make_anchor_id(sec["anchor"])
                content_html += f'    <li><a href="#{slug}#{anchor_id}"><code>{sec["anchor"]}</code></a></li>\n'
            content_html += '  </ul>\n'
            content_html += '</div>\n<hr>\n'

        for sec in anchored_sections:
            anchor_id = make_anchor_id(sec["anchor"])
            content_html += f'<div id="{anchor_id}" class="doc-section">\n'
            content_html += f'  <h2><code>{sec["anchor"]}</code></h2>\n'
            content_html += f'  {sec["body"]}\n'
            content_html += '</div>\n'

        processed_pages[slug] = {
            "slug": slug,
            "title": data["title"],
            "class_name": cls_name,
            "path_segments": data["path_segments"],
            "top_level": data["top_level"],
            "body": content_html,
        }

    return processed_pages


def generate_content_files(pages):
    CONTENT_DIR.mkdir(exist_ok=True)
    if not pages:
        print(" [Warning] No data found to generate content files!")
        return

    # Remove stale generated html files
    for old_file in CONTENT_DIR.glob("*.html"):
        old_file.unlink()

    print(" Writing HTML files to content/")
    for slug, info in pages.items():
        file_path = CONTENT_DIR / f"{slug}.html"
        with open(file_path, "w", encoding="utf-8") as f:
            f.write(f"<!-- Auto-generated -->\n<section>\n{info['body']}\n</section>")
        print(f"   ├── Wrote: {file_path}")

    index_file = CONTENT_DIR / "index.html"
    landing_page = pages.get("loom") or pages[next(iter(pages))]
    with open(index_file, "w", encoding="utf-8") as f:
        f.write(f"<!-- Auto-generated -->\n<section>\n{landing_page['body']}\n</section>")
    print(f"   ├── Wrote: {index_file} (default landing page)")


def generate_js_bundle(pages):
    docs_map = {
        slug: f"<section>\n{info['body']}\n</section>"
        for slug, info in pages.items()
    }
    js_content = f"window.DOCS_CONTENT = {json.dumps(docs_map, indent=2)};"
    with open(DOCS_DIR / "docs-content.js", "w", encoding="utf-8") as f:
        f.write(js_content)
    print(" Wrote docs-content.js bundle")


def build_nav_tree(pages):
    top_level = []
    root = {"children": {}, "page": None, "title": None}

    for slug, info in pages.items():
        if info["top_level"]:
            top_level.append(info)
            continue
        node = root
        for seg in info["path_segments"]:
            if seg not in node["children"]:
                node["children"][seg] = {
                    "title": format_title(seg),
                    "page": None,
                    "children": {},
                }
            node = node["children"][seg]
        node["page"] = info

    return top_level, root


def render_tree_node(name, node, indent=2, open_by_default=False):
    pad = " " * indent
    children = node["children"]
    page = node["page"]
    title = page["title"] if page else node["title"] or format_title(name)

    if not children:
        if page:
            return [f'{pad}<li><a href="#{page["slug"]}" data-page="{page["slug"]}">{title}</a></li>']
        return []

    lines = [f'{pad}<li class="nav-dropdown">']
    open_attr = " open" if open_by_default else ""
    lines.append(f'{pad}  <details{open_attr}>')
    if page:
        lines.append(f'{pad}    <summary><a href="#{page["slug"]}" data-page="{page["slug"]}">{title}</a></summary>')
    else:
        lines.append(f'{pad}    <summary>{title}</summary>')
    lines.append(f'{pad}    <ul>')

    preferred_child_order = ["Object", "Object2D", "Object3D", "Asset", "Engine", "Window", "Scene", "InputEvent", "Renderer", "SilkScripting"]
    sorted_children = sorted(
        children.items(),
        key=lambda kv: (preferred_child_order.index(kv[0]) if kv[0] in preferred_child_order else 999, kv[0].lower()),
    )
    for child_name, child_node in sorted_children:
        lines.extend(render_tree_node(child_name, child_node, indent=indent + 6, open_by_default=(name == "Instance" and child_name in {"Object", "Asset"})))

    lines.append(f'{pad}    </ul>')
    lines.append(f'{pad}  </details>')
    lines.append(f'{pad}</li>')
    return lines


def build_nav_html(pages):
    top_level, root = build_nav_tree(pages)
    html = ["<ul>"]

    preferred_top_order = ["loom", "config"]
    sorted_top = sorted(
        top_level,
        key=lambda p: (preferred_top_order.index(p["slug"]) if p["slug"] in preferred_top_order else 999, p["title"].lower()),
    )
    for info in sorted_top:
        html.append(f'  <li><a href="#{info["slug"]}" data-page="{info["slug"]}">{info["title"]}</a></li>')

    preferred_root_order = ["Core", "Instance"]
    sorted_roots = sorted(
        root["children"].items(),
        key=lambda kv: (preferred_root_order.index(kv[0]) if kv[0] in preferred_root_order else 999, kv[0].lower()),
    )
    for name, node in sorted_roots:
        html.extend(render_tree_node(name, node, indent=2, open_by_default=(name == "Instance")))

    html.append("</ul>")
    return "\n".join(html)


def update_index_nav(nav_html):
    if not INDEX_FILE.exists():
        print(f" [Error] {INDEX_FILE} not found! Navigation was not updated.")
        return

    with open(INDEX_FILE, "r", encoding="utf-8") as f:
        content = f.read()

    pattern = r"(<!-- NAV_START -->)(.*?)(<!-- NAV_END -->)"
    if not re.search(pattern, content, flags=re.DOTALL):
        print(f" [Error] <!-- NAV_START --> and <!-- NAV_END --> markers missing in {INDEX_FILE}!")
        return

    replacement = f"\\1\n{nav_html}\n\\3"
    updated_content = re.sub(pattern, replacement, content, flags=re.DOTALL)

    with open(INDEX_FILE, "w", encoding="utf-8") as f:
        f.write(updated_content)

    print(f" Updated navigation inside {INDEX_FILE}")


if __name__ == "__main__":
    pages = parse_cpp_comments(SRC_DIR)
    generate_js_bundle(pages)
    generate_content_files(pages)
    nav_markup = build_nav_html(pages)
    update_index_nav(nav_markup)
    print("\n Process completed!")
