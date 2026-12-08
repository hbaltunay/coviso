#pragma once

#include <vector>

#include "base.hpp"
#include "state.hpp"
#include "coviso/tool/logger.hpp"
#include "coviso/solution/entity.hpp"
#include "coviso/solution/export.h"


class CVS_SOLUTION_EXPORT LineTracker : public BaseSolution {
private:
    LineState state_;
    EntityLine entity_;
    
    struct Impl;
    std::unique_ptr<Impl> impl_;

    CoordinateData lines_;
    int lineNum_ = 0;

public:
    LineTracker(std::filesystem::path configPath);
    ~LineTracker();

    bool init();
    std::vector<std::vector<Point2i>> createLineZones(Point2i firstPoint, Point2i secondPoint, float width, float angle);
    bool createMask();
    void process(cv::Mat& image, std::vector<Detection> detections) override;
    void draw(cv::Mat& image);
    std::vector<std::string> getStateInfoStr();
    int getLineNum() { return lineNum_; }
};