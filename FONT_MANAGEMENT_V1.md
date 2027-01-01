# Reaper Font Management v1

Reaper owns typography policy and validates requests. The standalone manager in `tools/font_manager.py` performs the current-user file transaction; the Reaper runtime module builds versioned requests for an explicitly installed `fonts.v1` host adapter.

## Commands

Run from a Reaper checkout with Python 3.10+:

```bash
python tools/font_manager.py install ./my-fonts
python tools/font_manager.py install ./my-fonts --dry-run
python tools/font_manager.py replace ./my-fonts
python tools/font_manager.py status
python tools/font_manager.py uninstall
```

Use `--vendor DAK` to manage a shared DAK profile; Reaper's default profile is `Reaper`. Accepted files are TTF, OTF, TTC and OTC up to 128 MiB each.

## Runtime boundary

`stdlib/runtime/font_manager.rpr` validates package metadata, safe file names, SHA-256 and operation intent. It emits host-gateway requests only when the caller's grant explicitly supplies the required effects, capabilities and `fonts.v1` adapter. This request contract is not a host implementation; an environment without the adapter must fail closed and use the standalone manager.

The manager operates in the current-user font scope. It does not replace operating-system fonts, modify unrelated files or force every application's private font preference. Reaper Studio and other UI surfaces should use the shared UTS-30 role map, verify family availability and retain script-safe fallback stacks. Restart applications when their font inventory is cached.

## Verification

```bash
python -m unittest discover -s tests -p "test_font_manager.py" -v
```

---
> «Язык заслуживает доверия, когда смысл программы остаётся ясным от исходного кода до выполнения.»

> «Мова заслуговує на довіру, коли зміст програми залишається зрозумілим від вихідного коду до виконання.»

> “A language earns trust when a program’s meaning remains clear from source to execution.”

> 「当程序的含义从源代码到执行始终清晰，语言才值得信赖。」
