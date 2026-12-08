#include "common.h"
#include "coviso/detect/core.hpp"


void bind_detect(py::module_& m) {
    auto detect = m.def_submodule("detect", "Detect");

    py::class_<Detection>(detect, "Detection").def(py::init<>());
}