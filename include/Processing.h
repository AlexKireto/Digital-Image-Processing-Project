#ifndef PROCESSING_H
#define PROCESSING_H

#include "Image.h"
#include <vector>

namespace Processing {

Image rgbToGray(const Image& img);

int otsuThreshold(const Image& grayImg);

Image binarize(const Image& grayImg, int threshold);

Image erode(const Image& img, const std::vector<std::vector<uint8_t>>& kernel);

Image dilate(const Image& img, const std::vector<std::vector<uint8_t>>& kernel);

Image opening(const Image& img, const std::vector<std::vector<uint8_t>>& kernel);

Image closing(const Image& img, const std::vector<std::vector<uint8_t>>& kernel);

struct Object {
    int area;
    int minX, minY, maxX, maxY;
};

std::vector<Object> findConnectedComponents(const Image& binaryImg);

// For experiments
Image addNoise(const Image& img, double noiseLevel);

double calculatePSNR(const Image& original, const Image& processed);

} // namespace Processing

#endif // PROCESSING_H
