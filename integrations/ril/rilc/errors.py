class RILError(Exception):
    """A user-facing RIL diagnostic."""

    def __init__(self, message: str, *, path: str = "<input>", line: int | None = None):
        self.message = message
        self.path = path
        self.line = line
        where = path if line is None else f"{path}:{line}"
        super().__init__(f"{where}: error: {message}")
