# COVISO 0.0.1

# from coviso.tool import configure_logging

from . import detect, sim, solution, tool
from ._backend import (
    available_backends,
    backend_info,
    get_backend,
    set_backend,
    use_backend,
)

__all__ = [
    "set_backend",
    "get_backend",
    "use_backend",
    "available_backends",
    "backend_info",
    "detect",
    "sim",
    "solution",
    "tool",
]


__version__ = "0.0.1"


# Configuration of the logger
# configure_logging()

BANNER = """
   _____ _____ _   __ __ _____ _____
  / ___//    /| | / // //  __//    /
 / /__ / // / | |/ // //__  // // /
/____//____/  |___//_//____//____/
"""
