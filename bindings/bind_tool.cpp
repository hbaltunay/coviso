#include "common.h"

void bind_tool(py::module_& m) {
    auto tool = m.def_submodule("tool", "Tool");
}