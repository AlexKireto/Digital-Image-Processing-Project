import cv2
import numpy as np
import argparse
import time
import os

def load_bmp(filename):
    img = cv2.imread(filename)
    if img is None:
        raise ValueError(f"Cannot load image {filename}")
    return img

def load_raw(filename, width, height):
    with open(filename, 'rb') as f:
        data = np.frombuffer(f.read(), dtype=np.uint8)
    return data.reshape((height, width))

def rgb_to_gray(img):
    if len(img.shape) == 3:
        return cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
    return img

def otsu_threshold(gray):
    ret, thresh = cv2.threshold(gray, 0, 255, cv2.THRESH_BINARY + cv2.THRESH_OTSU)
    return ret, thresh

def binarize(gray, threshold):
    _, thresh = cv2.threshold(gray, threshold, 255, cv2.THRESH_BINARY)
    return thresh

def erode(img, kernel_size=3):
    kernel = np.ones((kernel_size, kernel_size), np.uint8)
    return cv2.erode(img, kernel)

def dilate(img, kernel_size=3):
    kernel = np.ones((kernel_size, kernel_size), np.uint8)
    return cv2.dilate(img, kernel)

def opening(img, kernel_size=3):
    kernel = np.ones((kernel_size, kernel_size), np.uint8)
    return cv2.morphologyEx(img, cv2.MORPH_OPEN, kernel)

def closing(img, kernel_size=3):
    kernel = np.ones((kernel_size, kernel_size), np.uint8)
    return cv2.morphologyEx(img, cv2.MORPH_CLOSE, kernel)

def find_connected_components(binary_img):
    num_labels, labels, stats, centroids = cv2.connectedComponentsWithStats(binary_img, connectivity=8)
    objects = []
    for i in range(1, num_labels):  # skip background
        area = stats[i, cv2.CC_STAT_AREA]
        left = stats[i, cv2.CC_STAT_LEFT]
        top = stats[i, cv2.CC_STAT_TOP]
        width = stats[i, cv2.CC_STAT_WIDTH]
        height = stats[i, cv2.CC_STAT_HEIGHT]
        objects.append({
            'area': area,
            'bbox': (left, top, left + width, top + height)
        })
    return objects

def add_noise(img, noise_level):
    noisy = img.copy()
    num_noise = int(img.size * noise_level)
    rows, cols = img.shape[:2]
    for _ in range(num_noise):
        y = np.random.randint(0, rows)
        x = np.random.randint(0, cols)
        noisy[y, x] = 0 if np.random.rand() < 0.5 else 255
    return noisy

def experiment_threshold(gray, output_prefix):
    print("Threshold influence:")
    for t in range(0, 256, 25):
        thresh = binarize(gray, t)
        objects = find_connected_components(thresh)
        print(f"Threshold {t}: {len(objects)} objects")
        cv2.imwrite(f"{output_prefix}_thresh_{t}.png", thresh)

def experiment_morph(gray, output_prefix):
    threshold, _ = otsu_threshold(gray)
    thresh = binarize(gray, threshold)
    objects_otsu = find_connected_components(thresh)
    print(f"Otsu without morph: {len(objects_otsu)} objects")

    morph = opening(thresh)
    objects_morph = find_connected_components(morph)
    print(f"Otsu with morph: {len(objects_morph)} objects")
    cv2.imwrite(f"{output_prefix}_morph.png", morph)

def experiment_noise(gray, output_prefix):
    print("Noise sensitivity:")
    threshold, _ = otsu_threshold(gray)
    for noise in np.arange(0.0, 0.06, 0.01):
        noisy = add_noise(gray, noise)
        ret, thresh = cv2.threshold(noisy, 0, 255, cv2.THRESH_BINARY + cv2.THRESH_OTSU)
        objects = find_connected_components(thresh)
        print(f"Noise {noise:.2f}: threshold {ret:.1f}, objects {len(objects)}")

def main():
    parser = argparse.ArgumentParser(description="Image Segmentation")
    parser.add_argument("input", help="Input image file")
    parser.add_argument("output", help="Output prefix")
    parser.add_argument("--mode", choices=["normal", "experiment"], default="normal")
    parser.add_argument("--raw", nargs=2, metavar=("WIDTH", "HEIGHT"), help="Load as RAW with width height")
    args = parser.parse_args()

    start_time = time.time()

    if args.raw:
        width, height = map(int, args.raw)
        img = load_raw(args.input, width, height)
    else:
        img = load_bmp(args.input)

    gray = rgb_to_gray(img)
    cv2.imwrite(f"{args.output}_gray.png", gray)

    if args.mode == "experiment":
        experiment_threshold(gray, args.output)
        experiment_morph(gray, args.output)
        experiment_noise(gray, args.output)
    else:
        threshold, binary = otsu_threshold(gray)
        print(f"Otsu threshold: {threshold}")
        cv2.imwrite(f"{args.output}_binary.png", binary)

        morph = opening(binary)
        cv2.imwrite(f"{args.output}_morph.png", morph)

        objects = find_connected_components(morph)
        print(f"Number of objects: {len(objects)}")
        for i, obj in enumerate(objects[:10]):  # limit output
            print(f"Object {i+1}: area={obj['area']}, bbox={obj['bbox']}")

    end_time = time.time()
    print(f"Processing time: {end_time - start_time:.4f} seconds")

if __name__ == "__main__":
    main()
