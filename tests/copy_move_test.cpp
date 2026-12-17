#include "copy_move.hpp"
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

namespace {
bool hasCopyMove(const sy::Page& page) {
    bool pairA = false, pairB = false;
    for (const auto& region : page.regions) {
        pairA |= region.engine == "copy-move-sift-v1-pair-a";
        pairB |= region.engine == "copy-move-sift-v1-pair-b";
    }
    return pairA && pairB;
}

cv::Mat texturedPatch() {
    cv::Mat patch(130, 130, CV_8UC3, cv::Scalar(238, 238, 238));
    cv::RNG rng(20261218);
    for (int i = 0; i < 180; ++i) {
        const cv::Point center(rng.uniform(4, 126), rng.uniform(4, 126));
        const cv::Scalar color(rng.uniform(0, 220), rng.uniform(0, 220), rng.uniform(0, 220));
        if (i % 3 == 0) cv::circle(patch, center, rng.uniform(2, 8), color, rng.uniform(1, 3), cv::LINE_AA);
        else if (i % 3 == 1) cv::line(patch, center, {rng.uniform(0,130), rng.uniform(0,130)}, color, rng.uniform(1, 4), cv::LINE_AA);
        else cv::rectangle(patch, {center.x, center.y, rng.uniform(4, 20), rng.uniform(4, 20)}, color, rng.uniform(1, 3), cv::LINE_AA);
    }
    return patch;
}
}

int main() {
    cv::Mat copyImage(640, 640, CV_8UC3, cv::Scalar(245, 245, 245));
    const auto sourcePatch = texturedPatch();
    sourcePatch.copyTo(copyImage(cv::Rect(20, 20, 130, 130)));
    cv::Mat transformed(160, 160, CV_8UC3, cv::Scalar(245, 245, 245));
    auto affine = cv::getRotationMatrix2D({65.0, 65.0}, 22.0, 1.12);
    affine.at<double>(0, 2) += 15.0;
    affine.at<double>(1, 2) += 15.0;
    cv::warpAffine(sourcePatch, transformed, affine, transformed.size(), cv::INTER_LINEAR,
                   cv::BORDER_CONSTANT, cv::Scalar(245, 245, 245));
    transformed.copyTo(copyImage(cv::Rect(480, 480, 160, 160)));

    sy::Page copied;
    copied.width = copyImage.cols; copied.height = copyImage.rows;
    sy::analyzeCopyMoveSift(copyImage, copied);
    CHECK(hasCopyMove(copied));
    CHECK(copied.regions.size() >= 2);
    bool localizedPairA = false, localizedPairB = false;
    for (const auto& region : copied.regions) {
        const auto centerX = region.x + region.w / 2;
        const auto centerY = region.y + region.h / 2;
        if (region.engine == "copy-move-sift-v1-pair-a")
            localizedPairA |= centerX < 220 && centerY < 220;
        if (region.engine == "copy-move-sift-v1-pair-b")
            localizedPairB |= centerX >= 440 && centerY >= 440;
    }
    CHECK(localizedPairA && localizedPairB);
    CHECK(std::any_of(copied.notes.begin(), copied.notes.end(), [](const std::string& note) {
        return note.find("elapsed_ms=") != std::string::npos;
    }));

    cv::Mat unrelated(640, 640, CV_8UC3);
    cv::RNG noise(99173);
    noise.fill(unrelated, cv::RNG::UNIFORM, 0, 256);
    sy::Page clean;
    clean.width = unrelated.cols; clean.height = unrelated.rows;
    sy::analyzeCopyMoveSift(unrelated, clean);
    CHECK(!hasCopyMove(clean));

    cv::Mat repeating(640, 640, CV_8UC3, cv::Scalar(245, 245, 245));
    auto motif = texturedPatch();
    cv::resize(motif, motif, cv::Size(80, 80));
    for (int y = 0; y < repeating.rows; y += 80)
        for (int x = 0; x < repeating.cols; x += 80)
            motif.copyTo(repeating(cv::Rect(x, y, 80, 80)));
    sy::Page repeated;
    repeated.width = repeating.cols; repeated.height = repeating.rows;
    sy::analyzeCopyMoveSift(repeating, repeated);
    CHECK(!hasCopyMove(repeated));

    std::cout << "copy-move SIFT synthetic positive/negative checks passed\n";
}
