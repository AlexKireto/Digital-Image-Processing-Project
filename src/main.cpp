#include "BMPReader.h"
#include "Processing.h"
#include <iostream>
#include <string>
#include <vector>
#include <chrono>

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Usage: image_segmentation input.bmp output_prefix [experiment|morph:0|1] [raw:0|1 width height]" << std::endl;
        return 1;
    }

    std::string input = argv[1];
    std::string output = argv[2];
    std::string mode = argc > 3 ? argv[3] : "normal";
    bool applyMorph = mode == "normal" ? true : false;
    if (mode == "experiment") applyMorph = true; // for morph experiment
    bool isRaw = argc > 4 ? std::stoi(argv[4]) : false;
    int rawW = argc > 5 ? std::stoi(argv[5]) : 0;
    int rawH = argc > 6 ? std::stoi(argv[6]) : 0;

    Image img;
    try {
        if (isRaw) {
            img = BMPReader::loadRAW(input, rawW, rawH);
        } else {
            img = BMPReader::loadBMP(input);
        }
    } catch (const std::exception& e) {
        std::cerr << "Error loading image: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "Image loaded: " << img.width << "x" << img.height << " channels: " << img.channels << std::endl;

    auto start = std::chrono::high_resolution_clock::now();

    Image gray;
    if (img.channels == 3) {
        gray = Processing::rgbToGray(img);
        BMPReader::saveBMP(output + "_original.bmp", img);
    } else {
        gray = img;
    }

    if (mode == "experiment") {
        BMPReader::saveBMP(output + "_gray.bmp", gray);

        // Threshold influence
        std::cout << "Threshold influence:" << std::endl;
        for (int t = 0; t <= 255; t += 25) {
            Image bin = Processing::binarize(gray, t);
            auto objs = Processing::findConnectedComponents(bin);
            std::cout << "Threshold " << t << ": " << objs.size() << " objects" << std::endl;
        }

        // Morphological operations influence
        int threshold = Processing::otsuThreshold(gray);
        Image binOtsu = Processing::binarize(gray, threshold);
        auto objsOtsu = Processing::findConnectedComponents(binOtsu);
        std::cout << "Otsu without morph: " << objsOtsu.size() << std::endl;

        std::vector<std::vector<uint8_t>> kernel = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}};
        Image binMorph = Processing::opening(binOtsu, kernel);
        auto objsMorph = Processing::findConnectedComponents(binMorph);
        std::cout << "Otsu with morph: " << objsMorph.size() << std::endl;

        // Noise sensitivity
        std::cout << "Noise sensitivity:" << std::endl;
        for (double noise = 0.0; noise <= 0.05; noise += 0.01) {
            Image noisyGray = Processing::addNoise(gray, noise);
            int t = Processing::otsuThreshold(noisyGray);
            Image bin = Processing::binarize(noisyGray, t);
            auto objs = Processing::findConnectedComponents(bin);
            std::cout << "Noise " << noise << ": threshold " << t << ", objects " << objs.size() << std::endl;
        }

        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        std::cout << "Experiment time: " << duration.count() << " ms" << std::endl;

        return 0;
    }

    // Normal processing
    BMPReader::saveBMP(output + "_gray.bmp", gray);

    int threshold = Processing::otsuThreshold(gray);
    std::cout << "Otsu threshold: " << threshold << std::endl;

    Image binary = Processing::binarize(gray, threshold);
    BMPReader::saveBMP(output + "_binary.bmp", binary);

    std::vector<std::vector<uint8_t>> kernel = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}};

    if (applyMorph) {
        binary = Processing::opening(binary, kernel);
        BMPReader::saveBMP(output + "_morph.bmp", binary);
    }

    auto objects = Processing::findConnectedComponents(binary);
    std::cout << "Number of objects: " << objects.size() << std::endl;
    for (size_t i = 0; i < objects.size() && i < 10; ++i) {
        const auto& obj = objects[i];
        std::cout << "Object " << i + 1 << ": area=" << obj.area << ", bbox=(" << obj.minX << "," << obj.minY << ")-(" << obj.maxX << "," << obj.maxY << ")" << std::endl;
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "Processing time: " << duration.count() << " ms" << std::endl;

    return 0;
}
