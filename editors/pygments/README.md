# Pygments — Reaper MORA styles

Requires Python 3.10+ and Pygments:

```sh
python -m pip install Pygments
```

Render a source file with the dark or light MORA terminal palette:

```sh
python editors/pygments/highlight_reaper.py path/to/example.rpr --theme dark
python editors/pygments/highlight_reaper.py path/to/example.rpr --theme light
```

The lexer supports `.rpr` and `.most`, Scenario Flow declarations, the registered runtime builtin catalogue, literal/type/operator roles and explicit invalid string escapes. It is a lexical renderer, not a parser or type checker.

Terminal appearance depends on the terminal's ANSI color support. The command works from the repository root because Python adds the script directory to the module search path.