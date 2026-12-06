#include "common.h"


PYBIND11_MODULE(_native, m) {
    m.doc() = "Computer Vision Solutions";
    bind_detect(m);
    bind_sim(m);
    bind_solution(m);
    bind_tool(m);
}