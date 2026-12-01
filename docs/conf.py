# Sphinx config

project = "qemu-expeed"
author = "Arne Baeyens"
copyright = "2026, Arne Baeyens"

extensions = [
    "myst_parser",  # support Markdown files
]
source_suffix = {
    ".rst": "restructuredtext",
    ".md": "markdown",
}
exclude_patterns = [
    "build",
    "README.md",
]
# disclaimer and trademark footer
templates_path = ["_templates"]

html_theme = "sphinx_rtd_theme"
html_baseurl = "https://qemu-expeed.arnebaeyens.com/"
html_title = "qemu-expeed"

# "Edit on GitHub" link on every page
html_context = {
    "display_github": True,
    "github_user": "abaeyens",
    "github_repo": "qemu-expeed",
    "github_version": "main",
    "conf_py_path": "/docs/",
}

# Allow anchors on Markdown headings up to `##`
myst_heading_anchors = 2
