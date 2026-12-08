# COVISO 0.0.1

from . import detect, sim, solution, tool
from ._backend import (
    available_backends,
    backend_info,
    get_backend,
    set_backend,
    use_backend,
)

__all__ = [
    "detect",
    "sim",
    "solution",
    "tool",
    "available_backends",
    "backend_info",
    "get_backend",
    "set_backend",
    "use_backend",
]

__version__ = "0.0.1"

BANNER = """
   _____ _____ _   __ __ _____ _____
  / ___//    /| | / // //  __//    /
 / /__ / // / | |/ // //__  // // /
/____//____/  |___//_//____//____/
"""
