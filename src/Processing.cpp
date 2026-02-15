#include "Processing.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <map>

namespace Processing {

Image rgbToGray(const Image& img) {
    if (img.channels != 3) {
        throw std::runtime_error("Input image must be RGB");
    }
    Image gray(img.width, img.height, 1);
    for (int y = 0; y < img.height; ++y) {
        for (int x = 0; x < img.width; ++x) {
            uint8_t r = img.at(x, y, 0);
            uint8_t g = img.at(x, y, 1);
            uint8_t b = img.at(x, y, 2);
            uint8_t grayVal = static_cast<uint8_t>(0.299 * r + 0.587 * g + 0.114 * b);
            gray.setGray(x, y, grayVal);
        }
    }
    return gray;
}

int otsuThreshold(const Image& grayImg) {
    if (grayImg.channels != 1) {
        throw std::runtime_error("Input image must be grayscale");
    }
    std::vector<int> hist(256, 0);
    for (auto& val : grayImg.data) {
        hist[val]++;
    }
    int total = grayImg.width * grayImg.height;
    double sum = 0.0;
    for (int i = 0; i < 256; ++i) {
        sum += static_cast<double>(i) * hist[i];
    }
    double sumB = 0.0;
    int wB = 0;
    int wF = 0;
    double varMax = 0.0;
    int threshold = 0;
    for (int t = 0; t < 256; ++t) {
        wB += hist[t];
        if (wB == 0) continue;
        wF = total - wB;
        if (wF == 0) break;
        sumB += static_cast<double>(t) * hist[t];
        double mB = sumB / wB;
        double mF = (sum - sumB) / wF;
        double varBetween = static_cast<double>(wB) * wF * (mB - mF) * (mB - mF);
        if (varBetween > varMax) {
            varMax = varBetween;
            threshold = t;
        }
    }
    return threshold;
}

Image binarize(const Image& grayImg, int threshold) {
    if (grayImg.channels != 1) {
        throw std::runtime_error("Input image must be grayscale");
    }
    Image bin(grayImg.width, grayImg.height, 1);
    for (int y = 0; y < grayImg.height; ++y) {
        for (int x = 0; x < grayImg.width; ++x) {
            uint8_t val = grayImg.getGray(x, y);
            bin.setGray(x, y, val > threshold ? 255 : 0);
        }
    }
    return bin;
}

Image erode(const Image& img, const std::vector<std::vector<uint8_t>>& kernel) {
    if (img.channels != 1) {
        throw std::runtime_error("Input image must be binary");
    }
    int kw = kernel[0].size();
    int kh = kernel.size();
    int ox = kw / 2;
    int oy = kh / 2;
    Image res(img.width, img.height, 1);
    for (int y = 0; y < img.height; ++y) {
        for (int x = 0; x < img.width; ++x) {
            bool all = true;
            for (int ky = 0; ky < kh; ++ky) {
                for (int kx = 0; kx < kw; ++kx) {
                    if (kernel[ky][kx] == 0) continue;
                    int nx = x + kx - ox;
                    int ny = y + ky - oy;
                    if (nx < 0 || nx >= img.width || ny < 0 || ny >= img.height || img.getGray(nx, ny) == 0) {
                        all = false;
                        break;
                    }
                }
                if (!all) break;
            }
            res.setGray(x, y, all ? 255 : 0);
        }
    }
    return res;
}

Image dilate(const Image& img, const std::vector<std::vector<uint8_t>>& kernel) {
    if (img.channels != 1) {
        throw std::runtime_error("Input image must be binary");
    }
    int kw = kernel[0].size();
    int kh = kernel.size();
    int ox = kw / 2;
    int oy = kh / 2;
    Image res(img.width, img.height, 1);
    for (int y = 0; y < img.height; ++y) {
        for (int x = 0; x < img.width; ++x) {
            bool any = false;
            for (int ky = 0; ky < kh; ++ky) {
                for (int kx = 0; kx < kw; ++kx) {
                    if (kernel[ky][kx] == 0) continue;
                    int nx = x + kx - ox;
                    int ny = y + ky - oy;
                    if (nx >= 0 && nx < img.width && ny >= 0 && ny < img.height && img.getGray(nx, ny) == 255) {
                        any = true;
                        break;
                    }
                }
                if (any) break;
            }
            res.setGray(x, y, any ? 255 : 0);
        }
    }
    return res;
}

Image opening(const Image& img, const std::vector<std::vector<uint8_t>>& kernel) {
    Image eroded = erode(img, kernel);
    return dilate(eroded, kernel);
}

Image closing(const Image& img, const std::vector<std::vector<uint8_t>>& kernel) {
    Image dilated = dilate(img, kernel);
    return erode(dilated, kernel);
}

std::vector<Object> findConnectedComponents(const Image& binaryImg) {
    if (binaryImg.channels != 1) {
        throw std::runtime_error("Input image must be binary");
    }
    int w = binaryImg.width;
    int h = binaryImg.height;
    std::vector<std::vector<int>> labels(static_cast<size_t>(h), std::vector<int>(static_cast<size_t>(w), 0));
    int label = 1;
    std::vector<int> findParent;
    findParent.push_back(0); // index 0 unused

    auto find = [&](auto& self, int x) -> int {
        if (findParent[x] != x) findParent[x] = self(self, findParent[x]);
        return findParent[x];
    };

    auto unionSets = [&](int x, int y) {
        int px = find(find, x);
        int py = find(find, y);
        if (px != py) findParent[px] = py;
    };

    // First pass
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            if (binaryImg.getGray(x, y) == 0) continue;
            std::vector<int> neighbors;
            if (x > 0 && labels[y][x - 1] != 0) neighbors.push_back(labels[y][x - 1]);
            if (y > 0 && labels[y - 1][x] != 0) neighbors.push_back(labels[y - 1][x]);
            if (x > 0 && y > 0 && labels[y - 1][x - 1] != 0) neighbors.push_back(labels[y - 1][x - 1]);
            if (x < w - 1 && y > 0 && labels[y - 1][x + 1] != 0) neighbors.push_back(labels[y - 1][x + 1]);
            if (neighbors.empty()) {
                labels[y][x] = label;
                findParent.push_back(label);
                label++;
            } else {
                int minLabel = *std::min_element(neighbors.begin(), neighbors.end());
                labels[y][x] = minLabel;
                for (int n : neighbors) {
                    unionSets(minLabel, n);
                }
            }
        }
    }

    // Second pass
    std::map<int, Object> objs;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            int l = labels[y][x];
            if (l == 0) continue;
            int root = find(find, l);
            if (objs.find(root) == objs.end()) {
                objs[root] = {0, x, y, x, y};
            }
            objs[root].area++;
            objs[root].minX = std::min(objs[root].minX, x);
            objs[root].minY = std::min(objs[root].minY, y);
            objs[root].maxX = std::max(objs[root].maxX, x);
            objs[root].maxY = std::max(objs[root].maxY, y);
        }
    }

    std::vector<Object> result;
    for (auto& p : objs) {
        result.push_back(p.second);
    }
    return result;
}

Image addNoise(const Image& img, double noiseLevel) {
    Image noisy = img;
    int numNoise = static_cast<int>(img.width * img.height * noiseLevel);
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> disX(0, img.width - 1);
    std::uniform_int_distribution<> disY(0, img.height - 1);
    for (int i = 0; i < numNoise; ++i) {
        int x = disX(gen);
        int y = disY(gen);
        if (img.channels == 1) {
            noisy.setGray(x, y, rand() % 2 == 0 ? 0 : 255);
        } else {
            // For RGB, add noise to each channel, but for simplicity, assume gray
            uint8_t r, g, b;
            noisy.getPixel(x, y, r, g, b);
            r = rand() % 2 == 0 ? 0 : 255;
            g = rand() % 2 == 0 ? 0 : 255;
            b = rand() % 2 == 0 ? 0 : 255;
            noisy.setPixel(x, y, r, g, b);
        }
    }
    return noisy;
}

double calculatePSNR(const Image& original, const Image& processed) {
    if (original.width != processed.width || original.height != processed.height || original.channels != processed.channels) {
        throw std::runtime_error("Images must have the same dimensions");
    }
    double mse = 0;
    int n = original.width * original.height * original.channels;
    for (int i = 0; i < n; ++i) {
        double diff = original.data[i] - processed.data[i];
        mse += diff * diff;
    }
    mse /= n;
    if (mse == 0) return 100.0;
    return 20.0 * log10(255.0 / sqrt(mse));
}

} // namespace Processing
