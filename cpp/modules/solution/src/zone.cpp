#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include "coviso/solution/zone.hpp"
#include "coviso/solution/draw.hpp"
#include "utils.hpp"


struct ZoneTracker::Impl {
    cv::Mat mask;
};

ZoneTracker::ZoneTracker(std::filesystem::path configPath, std::string strategy)
    : BaseSolution(configPath), strategy_(strategy), state_(imgsz_), impl_(std::make_unique<Impl>()) {

    if (strategy_ == "tracked") {
        activeStrategy = &ZoneTracker::trackedStrategy;
    } else {
        activeStrategy = &ZoneTracker::plainStrategy;
    }
}

ZoneTracker::~ZoneTracker() = default;

bool ZoneTracker::init() {
    name_ = config_->get_or<std::string>("name", "");
    if (name_.empty()) return false;

    zones_ = config_->get_or<CoordinateData>("points", {});
    if (zones_.empty()) return false;

    return createMask();
}

bool ZoneTracker::createMask() {
    impl_->mask = cv::Mat::zeros(imgsz_.height, imgsz_.width, CV_8UC1); 

    int zoneId = 1;
    constexpr int MAX_ZONE_ID = 255;

    for (const auto& [zoneName, zoneMap] : zones_) {
        auto it = zoneMap.find("zone");
        if (it == zoneMap.end()) {
            continue; 
        }

        const auto& zonePointsRaw = it->second;

        std::vector<cv::Point> zonePoints;
        zonePoints.reserve(zonePointsRaw.size()); 

        for (const auto& pt : zonePointsRaw) {
            if (pt.size() == 2 && 
                pt[0] >= 0 && pt[0] < imgsz_.width && 
                pt[1] >= 0 && pt[1] < imgsz_.height) 
            {
                zonePoints.emplace_back(pt[0], pt[1]);
            }
        }
        
        if (zonePoints.size() < 3) continue;

        state_.add(zoneId, fromCv(zonePoints));

        std::vector<std::vector<cv::Point>> currentZone = { std::move(zonePoints) };            

        cv::fillPoly(impl_->mask, currentZone, cv::Scalar(zoneId));

        zoneId++;

        if (zoneId > MAX_ZONE_ID) {
            LOG_WARN("Zone limit reached!");
            return true;
        }
    }

    state_.add(0, {});
    zoneNum_ = zoneId - 1;

    return true;
}

void ZoneTracker::plainStrategy(std::vector<Detection> detections) {
    std::unordered_map<int, int> zoneFreq;

    for (Detection det : detections) {
        const int x = static_cast<int>(det.bbox.x);
        const int y = static_cast<int>(det.bbox.y);

        if (x < 0 || x >= impl_->mask.cols || y < 0 || y >= impl_->mask.rows) [[unlikely]] {
            continue;
        }

        uchar value_byte = impl_->mask.at<uchar>(y, x);
        int value = static_cast<int>(value_byte);
        zoneFreq[value]++;
    }
    state_.updatePlain(zoneFreq);

}

void ZoneTracker::trackedStrategy(std::vector<Detection> detections) {
    std::unordered_map<int, std::vector<int>> zoneIn;
    
    for (Detection det : detections) {
        const int x = static_cast<int>(det.bbox.x);
        const int y = static_cast<int>(det.bbox.y);
        int trackId = det.trackId;

        if (x < 0 || x >= impl_->mask.cols || y < 0 || y >= impl_->mask.rows) [[unlikely]] {
            continue;
        }

        uchar value_byte = impl_->mask.at<uchar>(y, x);
        int value = static_cast<int>(value_byte);
        zoneIn[value].push_back(trackId);
        entity_.update(trackId, value);
    }

    state_.updateTracked(zoneIn);
    entity_.apply();
}

void ZoneTracker::process(cv::Mat& image, std::vector<Detection> detections) {
    (this->*activeStrategy)(detections);
    draw(image);
}

void ZoneTracker::draw(cv::Mat& image) {
    drawZone(image, state_);
}

std::vector<std::string> ZoneTracker::getStateInfoStr() {
    return state_.summary();
}