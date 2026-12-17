#pragma once
#include "core.hpp"
#include <opencv2/core.hpp>

namespace sy {
void analyzeCopyMoveSift(const cv::Mat& bgr, Page& page);
}
