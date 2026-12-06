#pragma once

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>
#include <pybind11/stl.h>
#include <pybind11/stl/filesystem.h>
#include <pybind11/stl_bind.h>
#include <opencv2/core/mat.hpp>
#include "coviso/core/types.hpp"

namespace py = pybind11;

namespace pybind11 { namespace detail {

// =============================================================================
// Size
// =============================================================================

template <typename T>
struct type_caster<Size<T>> {
public:
    PYBIND11_TYPE_CASTER(Size<T>, const_name("tuple"));

    // 1. Python -> C++
    bool load(handle src, bool convert) {
        if (!isinstance<sequence>(src)) {
            return false;
        }

        auto seq = reinterpret_borrow<sequence>(src);
        if (seq.size() != 2) {
            return false;
        }

        try {
            value.width = seq[0].cast<T>();
            value.height = seq[1].cast<T>();
        } catch (const cast_error &) {
            return false;
        }

        return true;
    }

    // 2. C++ -> Python
    static handle cast(const Size<T> &src, return_value_policy /* policy */, handle /* parent */) {
        return make_tuple(src.width, src.height).release();
    }
};

// =============================================================================
// cv::Mat <-> numpy.ndarray
// =============================================================================

template <> struct type_caster<cv::Mat> {
public:
    PYBIND11_TYPE_CASTER(cv::Mat, _("numpy.ndarray"));

    // Python (NumPy) -> C++ (cv::Mat)
    bool load(handle src, bool) {
        if (!isinstance<buffer>(src)) return false;
        
        auto buf = reinterpret_borrow<buffer>(src);
        buffer_info info = buf.request();

        int ndims = info.ndim;
        if (ndims != 2 && ndims != 3) return false;

        int rows = info.shape[0];
        int cols = info.shape[1];
        int channels = (ndims == 3) ? info.shape[2] : 1;

        int depth = CV_8U;
        if (info.format == format_descriptor<uint8_t>::format()) depth = CV_8U;
        else if (info.format == format_descriptor<int8_t>::format()) depth = CV_8S;
        else if (info.format == format_descriptor<uint16_t>::format()) depth = CV_16U;
        else if (info.format == format_descriptor<int16_t>::format()) depth = CV_16S;
        else if (info.format == format_descriptor<int32_t>::format()) depth = CV_32S;
        else if (info.format == format_descriptor<float>::format()) depth = CV_32F;
        else if (info.format == format_descriptor<double>::format()) depth = CV_64F;
        else return false;

        int type = CV_MAKETYPE(depth, channels);
        
        value = cv::Mat(rows, cols, type, info.ptr, info.strides[0]);
        return true;
    }

    // C++ (cv::Mat) -> Python (NumPy)
    static handle cast(const cv::Mat &m, return_value_policy, handle defval) {
        std::string format = format_descriptor<uint8_t>::format();
        size_t elemsize = sizeof(uint8_t);
        int dim = m.channels() > 1 ? 3 : 2;
        
        switch (m.depth()) {
            case CV_8U:  format = format_descriptor<uint8_t>::format(); elemsize = sizeof(uint8_t); break;
            case CV_8S:  format = format_descriptor<int8_t>::format(); elemsize = sizeof(int8_t); break;
            case CV_16U: format = format_descriptor<uint16_t>::format(); elemsize = sizeof(uint16_t); break;
            case CV_16S: format = format_descriptor<int16_t>::format(); elemsize = sizeof(int16_t); break;
            case CV_32S: format = format_descriptor<int32_t>::format(); elemsize = sizeof(int32_t); break;
            case CV_32F: format = format_descriptor<float>::format(); elemsize = sizeof(float); break;
            case CV_64F: format = format_descriptor<double>::format(); elemsize = sizeof(double); break;
            default: throw std::logic_error("Desteklenmeyen cv::Mat veri tipi!");
        }

        std::vector<size_t> bufferdim;
        std::vector<size_t> strides;
        if (dim == 2) {
            bufferdim = {(size_t)m.rows, (size_t)m.cols};
            strides = {elemsize * (size_t)m.cols, elemsize};
        } else {
            bufferdim = {(size_t)m.rows, (size_t)m.cols, (size_t)m.channels()};
            strides = {(size_t)elemsize * m.cols * m.channels(), (size_t)elemsize * m.channels(), (size_t)elemsize};
        }

        return array(buffer_info(m.data, elemsize, format, dim, bufferdim, strides)).release();
    }
};
}} // namespace pybind11::detail


void bind_detect(py::module_& m);
void bind_sim(py::module_& m);
void bind_solution(py::module_& m);
void bind_tool(py::module_& m);