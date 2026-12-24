# Sphinx config

import re

from docutils import nodes

project = "qemu-expeed"
author = "Arne Baeyens"
copyright = "2026, Arne Baeyens"

extensions = [
    "myst_parser",  # support Markdown files
    "sphinx.ext.extlinks",  # the :source: role below
    "sphinx.ext.graphviz",  # render the .dot figures at build time
    "sphinx_sitemap",  # creates sitemap.xml
]
source_suffix = {
    ".rst": "restructuredtext",
    ".md": "markdown",
}
exclude_patterns = [
    "build",
    "diagram_color_legend.md",
    "README.md",
]
# disclaimer and trademark footer
templates_path = ["_templates"]

html_theme = "sphinx_rtd_theme"
html_baseurl = "https://qemu-expeed.arnebaeyens.com/"
html_title = "qemu-expeed"

# Additional files to put in the site root
html_extra_path = ["_extra"]
html_static_path = ["_static"]
html_css_files = ["custom.css"]
# Skip the empty genindex.html
html_use_index = False

# "Edit on GitHub" link on every page
html_context = {
    "display_github": True,
    "github_user": "abaeyens",
    "github_repo": "qemu-expeed",
    "github_version": "main",
    "conf_py_path": "/docs/",
}

# Link to source files on GitHub
# usage example:  :source:`qemu/fe_regs.h`
extlinks = {
    "source": (
        "https://github.com/{github_user}/{github_repo}/blob/{github_version}/%s".format(**html_context),
        "%s",
    ),
}

graphviz_output_format = "svg"

# Plain page URLs in sitemap.xml
sitemap_url_scheme = "{link}"

# Allow anchors on Markdown headings up to `##`
myst_heading_anchors = 2


def _addr_role(name, rawtext, text, lineno, inliner, options=None, content=None):
    """Render an address in a fixed width font
    usage example:  :addr:`0x20016000` (MyST: {addr}`0x20016000`)
    """
    return [nodes.inline(rawtext, text, classes=["addr"])], []


# Configure GitHub's alerts as our theme's admonition boxes
# so our docs get the same rendering as GitHub Markdown
_GITHUB_ALERTS = {
    "NOTE": nodes.note,
    "TIP": nodes.tip,
    "IMPORTANT": nodes.important,
    "WARNING": nodes.warning,
    "CAUTION": nodes.caution,
}


def _github_alerts(app, doctree):
    for quote in list(doctree.findall(nodes.block_quote)):
        para = quote.children[0] if quote.children else None
        if not isinstance(para, nodes.paragraph) or not isinstance(para.children[0], nodes.Text):
            continue
        match = re.match(r"\[!(\w+)\]\s*", para[0].astext())
        if not match or match[1] not in _GITHUB_ALERTS:
            continue
        rest = para[0].astext()[match.end() :]
        if rest:
            para.replace(para[0], nodes.Text(rest))
        else:
            para.remove(para[0])
        quote.replace_self(_GITHUB_ALERTS[match[1]]("", *quote.children))


def _sitemap_exclude_search(app, exception):
    """Exclude the search page from sitemap.xml
    because Ubuntu 24.04's sphinx-sitemap 2.2.0 lacks the `sitemap_excludes` option
    """
    if "search.html" in app.sitemap_links:
        app.sitemap_links.remove("search.html")


def setup(app):
    app.add_role("addr", _addr_role)
    app.connect("doctree-read", _github_alerts)
    # before sphinx-sitemap writes sitemap.xml at the default priority 500
    app.connect("build-finished", _sitemap_exclude_search, priority=400)
