# Documentation
The docs are built with Sphinx.

To build the documentation HTML, in this directory run
```bash
rm -rf build && sphinx-build -W --keep-going . build
```

Then, open in your browser, for example
```bash
firefox build/index.html
```
