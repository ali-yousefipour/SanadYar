#include "copy_move.hpp"
#include <opencv2/calib3d.hpp>
#include <opencv2/features2d.hpp>
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace sy {
namespace {
constexpr int gridSide = 4;
constexpr int maxWorkingEdge = 2048;
constexpr int maxKeypoints = 1200;
constexpr float ratioLimit = 0.75f;
constexpr int minimumInliers = 8;
constexpr double minimumInlierRatio = 0.60;
constexpr double ransacPixels = 3.0;

struct Candidate {
    cv::Rect pairA, pairB;
    int matches{}, inliers{};
    double scale{}, rotation{}, ratio{};
};

cv::Mat cellDescriptors(const cv::Mat& all, const std::vector<int>& rows) {
    cv::Mat result(static_cast<int>(rows.size()), all.cols, all.type());
    for (std::size_t i = 0; i < rows.size(); ++i) all.row(rows[i]).copyTo(result.row(static_cast<int>(i)));
    return result;
}

std::map<int, int> ratioMatches(const std::vector<std::vector<cv::DMatch>>& neighbors) {
    std::map<int, int> accepted;
    for (const auto& pair : neighbors) {
        if (pair.size() >= 2 && pair[0].distance < ratioLimit * pair[1].distance)
            accepted.emplace(pair[0].queryIdx, pair[0].trainIdx);
    }
    return accepted;
}

cv::Rect bounds(const std::vector<cv::Point2f>& points, int width, int height) {
    if (points.empty()) return {};
    float left = points.front().x, right = left, top = points.front().y, bottom = top;
    for (const auto& point : points) {
        left = std::min(left, point.x); right = std::max(right, point.x);
        top = std::min(top, point.y); bottom = std::max(bottom, point.y);
    }
    constexpr int pad = 8;
    const int x0 = std::clamp(static_cast<int>(std::floor(left)) - pad, 0, width - 1);
    const int y0 = std::clamp(static_cast<int>(std::floor(top)) - pad, 0, height - 1);
    const int x1 = std::clamp(static_cast<int>(std::ceil(right)) + pad + 1, x0 + 1, width);
    const int y1 = std::clamp(static_cast<int>(std::ceil(bottom)) + pad + 1, y0 + 1, height);
    return {x0, y0, x1 - x0, y1 - y0};
}

cv::Rect toOriginal(const cv::Rect& rect, double sx, double sy, int width, int height) {
    const int x0 = std::clamp(static_cast<int>(std::floor(rect.x * sx)), 0, width - 1);
    const int y0 = std::clamp(static_cast<int>(std::floor(rect.y * sy)), 0, height - 1);
    const int x1 = std::clamp(static_cast<int>(std::ceil((rect.x + rect.width) * sx)), x0 + 1, width);
    const int y1 = std::clamp(static_cast<int>(std::ceil((rect.y + rect.height) * sy)), y0 + 1, height);
    return {x0, y0, x1 - x0, y1 - y0};
}

double intersectionOverUnion(const cv::Rect& a, const cv::Rect& b) {
    const auto intersection = a & b;
    const auto combined = a.area() + b.area() - intersection.area();
    return combined > 0 ? double(intersection.area()) / combined : 0.0;
}

bool duplicateCandidate(const Candidate& candidate, const std::vector<Candidate>& accepted) {
    for (const auto& other : accepted) {
        const bool sameOrder = intersectionOverUnion(candidate.pairA, other.pairA) > 0.45 &&
                               intersectionOverUnion(candidate.pairB, other.pairB) > 0.45;
        const bool swapped = intersectionOverUnion(candidate.pairA, other.pairB) > 0.45 &&
                            intersectionOverUnion(candidate.pairB, other.pairA) > 0.45;
        if (sameOrder || swapped) return true;
    }
    return false;
}

struct ElapsedNote {
    Page& page;
    std::chrono::steady_clock::time_point started{std::chrono::steady_clock::now()};
    ~ElapsedNote() noexcept {
        try {
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - started).count();
            page.notes.push_back("Copy-move SIFT v1 elapsed_ms=" + std::to_string(elapsed) + ".");
        } catch (...) {}
    }
};

void appendUnavailable(Page& page, const char* reason) {
    page.notes.emplace_back(std::string("Copy-move SIFT v1 unavailable: ") + reason);
}
} // namespace

void analyzeCopyMoveSift(const cv::Mat& bgr, Page& page) {
    ElapsedNote elapsed{page};
    page.notes.emplace_back("Copy-move SIFT v1: longest side <= 2048 px; <=1200 keypoints; mutual Lowe ratio <0.75; affine RANSAC 3 px; >=8 inliers and >=0.60 raw inlier ratio; accepted scale 0.5-2.0. Signal is not a probability.");
    if (bgr.empty() || bgr.type() != CV_8UC3) {
        appendUnavailable(page, "invalid raster input.");
        return;
    }

    try {
        cv::Mat gray;
        cv::cvtColor(bgr, gray, cv::COLOR_BGR2GRAY);
        const double downscale = std::min(1.0, double(maxWorkingEdge) / std::max(gray.cols, gray.rows));
        if (downscale < 1.0) {
            cv::Mat reduced;
            const auto scaledDimension = [downscale](int length) {
                return std::max(1, static_cast<int>(std::lround(length * downscale)));
            };
            cv::resize(gray,
                       reduced,
                       cv::Size(scaledDimension(gray.cols), scaledDimension(gray.rows)),
                       0,
                       0,
                       cv::INTER_AREA);
            gray = std::move(reduced);
        }
        if (gray.cols < 160 || gray.rows < 160) {
            appendUnavailable(page, "image is too small for separated-region matching.");
            return;
        }

        std::vector<cv::KeyPoint> keypoints;
        cv::Mat descriptors;
        auto sift = cv::SIFT::create(maxKeypoints, 3, 0.04, 10.0, 1.6);
        sift->detectAndCompute(gray, cv::noArray(), keypoints, descriptors);
        if (descriptors.empty() || keypoints.size() < minimumInliers * 2) {
            appendUnavailable(page, "too few distinctive keypoints.");
            return;
        }

        std::array<std::vector<int>, gridSide * gridSide> cells;
        for (std::size_t i = 0; i < keypoints.size(); ++i) {
            const auto& point = keypoints[i].pt;
            const int column = std::clamp(int(point.x * gridSide / gray.cols), 0, gridSide - 1);
            const int row = std::clamp(int(point.y * gridSide / gray.rows), 0, gridSide - 1);
            cells[row * gridSide + column].push_back(static_cast<int>(i));
        }

        cv::BFMatcher matcher(cv::NORM_L2, false);
        std::vector<Candidate> candidates;
        for (std::size_t a = 0; a < cells.size(); ++a) {
            if (cells[a].size() < 2) continue;
            const auto descriptorsA = cellDescriptors(descriptors, cells[a]);
            for (std::size_t b = a + 1; b < cells.size(); ++b) {
                if (cells[b].size() < 2) continue;
                const auto descriptorsB = cellDescriptors(descriptors, cells[b]);
                std::vector<std::vector<cv::DMatch>> forward, reverse;
                matcher.knnMatch(descriptorsA, descriptorsB, forward, 2);
                matcher.knnMatch(descriptorsB, descriptorsA, reverse, 2);
                const auto forwardMap = ratioMatches(forward);
                const auto reverseMap = ratioMatches(reverse);

                std::vector<cv::Point2f> sourcePoints, targetPoints;
                for (const auto& [localA, localB] : forwardMap) {
                    auto back = reverseMap.find(localB);
                    if (back == reverseMap.end() || back->second != localA) continue;
                    sourcePoints.push_back(keypoints[cells[a][localA]].pt);
                    targetPoints.push_back(keypoints[cells[b][localB]].pt);
                }
                if (sourcePoints.size() < minimumInliers) continue;

                cv::Mat inlierMask;
                const auto affine = cv::estimateAffinePartial2D(sourcePoints, targetPoints, inlierMask,
                                                                cv::RANSAC, ransacPixels, 2000, 0.995, 10);
                if (affine.empty() || inlierMask.total() != sourcePoints.size()) continue;
                cv::Mat matrix;
                affine.convertTo(matrix, CV_64F);
                const double aa = matrix.at<double>(0, 0), bb = matrix.at<double>(1, 0);
                const double scale = std::hypot(aa, bb);
                if (!std::isfinite(scale) || scale < 0.5 || scale > 2.0) continue;

                const auto* mask = inlierMask.ptr<std::uint8_t>();
                std::vector<cv::Point2f> inlierSource, inlierTarget;
                for (std::size_t i = 0; i < sourcePoints.size(); ++i) {
                    if (mask[i]) { inlierSource.push_back(sourcePoints[i]); inlierTarget.push_back(targetPoints[i]); }
                }
                const auto inliers = static_cast<int>(inlierSource.size());
                const double ratio = double(inliers) / sourcePoints.size();
                if (inliers < minimumInliers || ratio < minimumInlierRatio) continue;

                auto pairABox = bounds(inlierSource, gray.cols, gray.rows);
                auto pairBBox = bounds(inlierTarget, gray.cols, gray.rows);
                if (pairABox.width < 32 || pairABox.height < 32 || pairBBox.width < 32 || pairBBox.height < 32 ||
                    pairABox.area() < 1024 || pairBBox.area() < 1024) continue;
                if ((pairABox & pairBBox).area() > 0) continue;

                Candidate candidate{pairABox, pairBBox, static_cast<int>(sourcePoints.size()), inliers,
                                    scale, std::atan2(bb, aa) * 180.0 / CV_PI, ratio};
                if (!duplicateCandidate(candidate, candidates)) candidates.push_back(candidate);
            }
        }

        std::stable_sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
            if (a.inliers != b.inliers) return a.inliers > b.inliers;
            return a.ratio > b.ratio;
        });
        const double sx = double(bgr.cols) / gray.cols, sy = double(bgr.rows) / gray.rows;
        const auto count = std::min<std::size_t>(candidates.size(), 4);
        for (std::size_t i = 0; i < count; ++i) {
            const auto& candidate = candidates[i];
            const auto pairA = toOriginal(candidate.pairA, sx, sy, bgr.cols, bgr.rows);
            const auto pairB = toOriginal(candidate.pairB, sx, sy, bgr.cols, bgr.rows);
            page.regions.push_back({pairA.x, pairA.y, pairA.width, pairA.height,
                                    "copy-move-sift-v1-pair-a", candidate.ratio});
            page.regions.push_back({pairB.x, pairB.y, pairB.width, pairB.height,
                                    "copy-move-sift-v1-pair-b", candidate.ratio});
            std::ostringstream evidence;
            evidence << std::fixed << std::setprecision(2)
                     << "Copy-move SIFT v1 candidate " << (i + 1) << ": paired regions A/B; "
                     << candidate.inliers << '/'
                     << candidate.matches << " mutual matches are affine-RANSAC inliers; scale="
                     << candidate.scale << ", rotation=" << candidate.rotation
                     << " degrees. Pair order does not identify the original region. Repeated visual patterns can still produce false matches.";
            page.notes.push_back(evidence.str());
        }
        if (candidates.empty()) {
            page.notes.emplace_back("Copy-move SIFT v1 found no displaced keypoint pair above its configured thresholds; this does not exclude duplicated content.");
        }
    } catch (const cv::Exception&) {
        appendUnavailable(page, "OpenCV could not complete the bounded feature analysis.");
    }
}
} // namespace sy
