#include "common.h"
#include "coviso/solution/zone.hpp"
#include "coviso/solution/line.hpp"

void bind_solution(py::module_& m) {
    auto solution = m.def_submodule("solution", "Solution");

    py::class_<ZoneTracker>(solution, "ZoneTracker", "Zone Tracker")
        .def(py::init<std::filesystem::path, std::string>(), py::arg("config_path"), py::arg("strategy") = "plain")
        .def("init", &ZoneTracker::init)
        .def("process", &ZoneTracker::process, py::arg("image"), py::arg("detections"))
        .def("get_state_info_str", &ZoneTracker::getStateInfoStr);

    py::class_<LineTracker>(solution, "LineTracker", "Line Tracker")
        .def(py::init<std::filesystem::path>(), py::arg("config_path"))
        .def("init", &LineTracker::init)
        .def("process", &LineTracker::process, py::arg("image"), py::arg("detections"))
        .def("get_state_info_str", &LineTracker::getStateInfoStr);
}