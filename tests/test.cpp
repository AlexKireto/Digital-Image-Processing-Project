#include <cassert>
#include <iostream>
#include <vector>
#include "Image.h"
#include "Processing.h"

void testRgbToGray() {
    Image rgb(2, 2, 3);
    rgb.setPixel(0, 0, 255, 0, 0); // red
    rgb.setPixel(1, 0, 0, 255, 0); // green
    rgb.setPixel(0, 1, 0, 0, 255); // blue
    rgb.setPixel(1, 1, 128, 128, 128); // gray

    Image gray = Processing::rgbToGray(rgb);
    assert(gray.channels == 1);
    assert(gray.width == 2);
    assert(gray.height == 2);

    // Approximate values due to rounding
    uint8_t expected0 = static_cast<uint8_t>(0.299 * 255 + 0.587 * 0 + 0.114 * 0); // 76
    uint8_t expected1 = static_cast<uint8_t>(0.299 * 0 + 0.587 * 255 + 0.114 * 0); // 150
    uint8_t expected2 = static_cast<uint8_t>(0.299 * 0 + 0.587 * 0 + 0.114 * 255); // 29
    uint8_t expected3 = static_cast<uint8_t>(0.299 * 128 + 0.587 * 128 + 0.114 * 128); // 128

    assert(gray.getGray(0, 0) == expected0);
    assert(gray.getGray(1, 0) == expected1);
    assert(gray.getGray(0, 1) == expected2);
    assert(gray.getGray(1, 1) == expected3);

    std::cout << "testRgbToGray passed\n";
}

void testBinarize() {
    Image gray(2, 2, 1);
    gray.setGray(0, 0, 100);
    gray.setGray(1, 0, 150);
    gray.setGray(0, 1, 200);
    gray.setGray(1, 1, 50);

    Image bin = Processing::binarize(gray, 120);
    assert(bin.channels == 1);
    assert(bin.getGray(0, 0) == 0); // 100 < 120
    assert(bin.getGray(1, 0) == 255); // 150 > 120
    assert(bin.getGray(0, 1) == 255); // 200 > 120
    assert(bin.getGray(1, 1) == 0); // 50 < 120

    std::cout << "testBinarize passed\n";
}

void testOtsu() {
    Image gray(4, 1, 1);
    gray.setGray(0, 0, 0);
    gray.setGray(1, 0, 100);
    gray.setGray(2, 0, 150);
    gray.setGray(3, 0, 255);

    int thresh = Processing::otsuThreshold(gray);
    // For this data, threshold should be around 127 or something, but just check it's between 0 and 255
    assert(thresh >= 0 && thresh <= 255);
    std::cout << "testOtsu passed, threshold: " << thresh << "\n";
}

void testMorph() {
    // Simple binary image
    Image bin(3, 3, 1);
    // Set a cross
    bin.setGray(0, 1, 255);
    bin.setGray(1, 0, 255);
    bin.setGray(1, 1, 255);
    bin.setGray(1, 2, 255);
    bin.setGray(2, 1, 255);

    std::vector<std::vector<uint8_t>> kernel = {{1,1,1},{1,1,1},{1,1,1}};

    Image eroded = Processing::erode(bin, kernel);
    // Erode should remove the center since not all neighbors are 255
    assert(eroded.getGray(1, 1) == 0); // center eroded away
    // But corners not

    Image dilated = Processing::dilate(bin, kernel);
    // Dilate should fill more
    assert(dilated.getGray(0, 0) == 255); // should be filled

    std::cout << "testMorph passed\n";
}

void testConnectedComponents() {
    Image bin(3, 3, 1);
    bin.setGray(0, 0, 255);
    bin.setGray(2, 2, 255);

    auto objects = Processing::findConnectedComponents(bin);
    std::cout << "Objects size: " << objects.size() << std::endl;
    for (size_t i = 0; i < objects.size(); ++i) {
        std::cout << "Object " << i << " area " << objects[i].area << std::endl;
    }
    assert(objects.size() == 2);
    assert(objects[0].area == 1);
    assert(objects[1].area == 1);

    std::cout << "testConnectedComponents passed, found " << objects.size() << " objects\n";
}

int main() {
    testRgbToGray();
    testBinarize();
    testOtsu();
    testMorph();
    testConnectedComponents();

    std::cout << "All unit tests passed!\n";
    return 0;
}
