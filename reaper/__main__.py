"""Reaper package entry point."""

import sys

if len(sys.argv) > 1 and sys.argv[1] == "ui-import-flow":
    from .gui_builder_flow_import import main as flow_import_main

    raise SystemExit(flow_import_main(sys.argv[2:]))

from .cli import main

raise SystemExit(main())
