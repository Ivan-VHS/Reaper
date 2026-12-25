"""Compatibility exports for the former application common module.

New application code should import these contracts from :mod:`application_input`.
This module remains available for existing callers.
"""
from .application_input import (
    ApplicationInputError,
    optional_number,
    optional_text,
    require_array,
    require_integer,
    require_number,
    require_object,
    require_text,
)

__all__ = [
    "ApplicationInputError",
    "optional_number",
    "optional_text",
    "require_array",
    "require_integer",
    "require_number",
    "require_object",
    "require_text",
]
