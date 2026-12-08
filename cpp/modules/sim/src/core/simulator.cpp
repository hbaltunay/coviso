#include <iostream>
#include "coviso/sim/core.hpp"

#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

struct Simulator::Impl {
    cv::Mat canvas;
};

Simulator::Simulator(Size<int> imgsz) : imgsz_(imgsz), impl_(std::make_unique<Impl>())  {
    impl_->canvas = cv::Mat::zeros(imgsz_.height, imgsz_.width, CV_8UC3);
}

Simulator::~Simulator() = default; 

cv::Mat& Simulator::getCanvas() { return impl_->canvas; }

bool Simulator::addTask(std::string name, std::string taskName, int agentNum, int seed, int fps, Size<int> imgsz, CoordinateData coorData) {
    std::unique_ptr<Task> task = TaskFactory::getInstance().createTask(taskName);

    TaskData taskData{agentNum, seed, fps, imgsz, coorData};

    bool success = task->init(taskData);
    if (!success) return false;

    task->drawCanvas(impl_->canvas);

    tasks_.push_back({name, std::move(task)});

    return true;
}

bool Simulator::addTaskConfig(std::string name, std::filesystem::path configPath) {
    std::unique_ptr<Config> config = std::make_unique<Config>(configPath);
    if (!config->load()) return false;

    std::string taskName = config->get_or<std::string>("taskName", "");
    if (taskName.empty()) return false;

    imgsz_ = config->get_or<Size<int>>("imgsz", Size<int>(0, 0));
    if (imgsz_.area() <= 0) throw std::runtime_error("Invalid imgsz");

    CoordinateData coorData = config->get_or<CoordinateData>("points", {});
    if (coorData.empty()) return false;

    int agentNum = config->get_or<int>("agentNum", 1);
    int seed = config->get_or<int>("seed", 123);
    int fps = config->get_or<int>("fps", 30);

    bool success = addTask(name, taskName, agentNum, seed, fps, imgsz_, coorData);

    return success;
}

void Simulator::run() {
    while (true) {

        cv::Mat display_canvas;
        impl_->canvas.copyTo(display_canvas);

        for (const auto& [name, task]: tasks_) {
            std::vector<Detection> detectionList = task->generate();

            draw(display_canvas, detectionList);

            task->drawCanvasStatus(display_canvas);
        }

        cv::imshow("Simulation", display_canvas);

        if (cv::waitKey(1) == 27) break; 
    }
}

void Simulator::draw(cv::Mat& image, std::vector<Detection> detections) {
    for (Detection detection : detections) {
        cv::Point center(detection.bbox.x, detection.bbox.y);
        cv::circle(image, center, 5, cv::Scalar(255, 255, 255), -1);
    }
}

void Simulator::writeState(cv::Mat& image, std::vector<std::string> strSummary) {
    int startX = 15;
    int startY = 30;
    int lineSpacing = 25;

    for (std::string text : strSummary) {
        cv::putText(image, 
                    text, 
                    cv::Point(startX, startY), 
                    cv::FONT_HERSHEY_SIMPLEX, 
                    0.9,
                    cv::Scalar(255, 255, 255),
                    1,
                    cv::LINE_AA);
        startY += lineSpacing;
    }
}