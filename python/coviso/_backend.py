import contextvars
import importlib
import importlib.util
import os
import types
import warnings
from contextlib import contextmanager

_PKG = __package__ or "cv"
_MODULES = {"cpp": f"{_PKG}._cpp", "python": f"{_PKG}._python"}

_global: str | None = None
_local: contextvars.ContextVar = contextvars.ContextVar(
    "cv_backend", default=None
)
_cache: dict = {}  # (backend, subpkg) -> module


def _require_native() -> bool:
    return os.environ.get("CV_REQUIRE_NATIVE") == "1"


def available_backends() -> list[str]:
    return [
        n
        for n, m in _MODULES.items()
        if importlib.util.find_spec(m) is not None
    ]


def _load(name: str) -> None:
    importlib.import_module(_MODULES[name])


def _resolve(name: str) -> str:
    if name not in ("auto", *_MODULES):
        raise ValueError(f"Unknown backend {name!r}. Valid: auto, cpp, python")

    avail = available_backends()

    if name == "auto":
        cpp_error = None
        if "cpp" in avail:
            try:
                _load("cpp")
                return "cpp"
            except ImportError as e:
                cpp_error = e
                if _require_native():
                    raise ImportError(
                        "C++ backend could not be loaded (CV_REQUIRE_NATIVE=1)"
                    ) from e
        if "python" in avail:
            if cpp_error is not None:
                warnings.warn(
                    f"C++ backend could not be loaded, falling back to pure "
                    f"Python: {cpp_error}",
                    RuntimeWarning,
                    stacklevel=3,
                )
            _load("python")
            return "python"
        raise ImportError(
            f"No available backend. Installed: {avail}"
        ) from cpp_error

    if name not in avail:
        raise ImportError(
            f"The {name!r} backend is not present in this installation. "
            f"Installed: {avail}"
        )
    try:
        _load(name)
    except ImportError as e:
        raise ImportError(f"Could not load the {name!r} backend") from e
    return name


def set_backend(name: str) -> None:
    global _global
    _global = _resolve(name)


def get_backend() -> str:
    return _local.get() or _global


def backend_info() -> dict:
    return {
        "current": get_backend(),
        "available": available_backends(),
        "require_native": _require_native(),
    }


@contextmanager
def use_backend(name: str):  # noqa
    token = _local.set(_resolve(name))
    try:
        yield
    finally:
        _local.reset(token)


def impl(subpkg: str):  # noqa
    backend = get_backend()
    key = (backend, subpkg)
    mod = _cache.get(key)
    if mod is None:
        mod = importlib.import_module(_MODULES[backend])
        for part in subpkg.split("."):
            try:
                mod = getattr(mod, part)
            except AttributeError:
                mod = importlib.import_module(
                    f"{mod.__name__}.{part}"
                )
        _cache[key] = mod
    return mod


def _public_names(mod) -> list[str]:  # noqa
    names = getattr(mod, "__all__", None)
    if names is not None:
        return list(names)
    return [
        n
        for n in dir(mod)
        if not n.startswith("_")
        and not isinstance(getattr(mod, n), types.ModuleType)
    ]


def export(subpkg: str, namespace: dict, funcs: list[str]) -> None:
    if len(available_backends()) == 1:
        mod = impl(subpkg)
        for n in _public_names(mod):
            namespace[n] = getattr(mod, n)
        return

    modname = namespace.get("__name__", subpkg)

    for fname in funcs:

        def make(fname=fname):  # noqa
            def wrapper(*args, **kwargs):  # noqa
                return getattr(impl(subpkg), fname)(*args, **kwargs)

            wrapper.__name__ = fname
            wrapper.__qualname__ = fname
            wrapper.__module__ = modname
            return wrapper

        namespace[fname] = make()

    def __getattr__(name: str):  # noqa
        if name.startswith("__"):
            raise AttributeError(name)
        return getattr(impl(subpkg), name)

    def __dir__():  # noqa
        return sorted(set(namespace) | set(dir(impl(subpkg))))

    namespace["__getattr__"] = __getattr__
    namespace["__dir__"] = __dir__


set_backend(os.environ.get("CV_BACKEND", "auto"))
