#include "common.h"
#include "coviso/sim/tasks/base.hpp"
#include "coviso/sim/core/simulator.hpp"


class PyTask : public Task {
public:
    using Task::Task;
    bool init(TaskData taskData) override {
        PYBIND11_OVERRIDE_PURE(bool, Task, init, taskData);
    }
    std::vector<Detection> generate() {
        PYBIND11_OVERRIDE_PURE(std::vector<Detection>, Task, generate);
    }
    void calculate(AgentInfo& agentInfo) {
        PYBIND11_OVERRIDE_PURE(void, Task, calculate, agentInfo);
    }
    void drawCanvas(cv::Mat& canvas) {
        PYBIND11_OVERRIDE_PURE(void, Task, drawCanvas, canvas);
    }
    void drawCanvasStatus(cv::Mat& canvas) {
        PYBIND11_OVERRIDE_PURE(void, Task, drawCanvasStatus, canvas);
    }
    int getPolyNum() {
        PYBIND11_OVERRIDE_PURE(int, Task, getPolyNum);
    }
};


void bind_sim(py::module_& m) {
    auto sim = m.def_submodule("sim", "Sim");

    auto core = sim.def_submodule("core", "Sim Core");
    auto tasks = sim.def_submodule("tasks", "Sim Tasks");

    py::class_<TaskData>(core, "TaskData").def(py::init<>());
    py::class_<AgentInfo>(core, "AgentInfo").def(py::init<>());
    py::class_<AgentData>(tasks, "AgentData")
        .def(py::init<>())
        .def("update_coord", &AgentData::updateCoord);

    py::class_<Task, PyTask>(core, "Task")
        .def(py::init<>())
        .def("generate", &Task::generate)
        .def("get_agent_map", &Task::getAgentMap);

    py::class_<TaskInfo>(m, "TaskInfo")
        .def(py::init([](std::string name, std::unique_ptr<Task> task) {
            return TaskInfo{std::move(name), std::move(task)};
        }), py::arg("name"), py::arg("task"))

        .def_readwrite("name", &TaskInfo::name)

        .def_property_readonly("task", [](const TaskInfo &self) -> Task* {
            return self.task.get();
        }, py::return_value_policy::reference_internal);

    py::class_<Simulator>(core, "Simulator", "Simulator")
        .def(py::init<Size<int>>(), py::arg("imgsz"))
        .def("add_task_config", &Simulator::addTaskConfig, py::arg("name"), py::arg("config_path"))
        .def("run", &Simulator::run)
        .def("draw", &Simulator::draw, py::arg("image"), py::arg("detections"))
        .def("write_state", &Simulator::writeState, py::arg("image"), py::arg("summary_str"))
        .def_readonly("tasks", &Simulator::tasks_, py::return_value_policy::reference_internal);
}