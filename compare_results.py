import os
import subprocess
import re
import glob

def parse_cpp_output(output):
    num_objects = re.search(r'Number of objects: (\d+)', output)
    time_match = re.search(r'Processing time: (\d+) ms', output)
    threshold_match = re.search(r'Otsu threshold: (\d+)', output)
    objects = []
    for match in re.finditer(r'Object \d+: area=(\d+), bbox=\((\d+),(\d+)\)-\((\d+),(\d+)\)', output):
        area = int(match.group(1))
        bbox = (int(match.group(2)), int(match.group(3)), int(match.group(4)), int(match.group(5)))
        objects.append({'area': area, 'bbox': bbox})
    return {
        'num_objects': int(num_objects.group(1)) if num_objects else 0,
        'time_ms': int(time_match.group(1)) if time_match else 0,
        'threshold': int(threshold_match.group(1)) if threshold_match else 0,
        'objects': objects
    }

def parse_python_output(output):
    num_objects = re.search(r'Number of objects: (\d+)', output)
    time_match = re.search(r'Processing time: ([\d.]+) seconds', output)
    threshold_match = re.search(r'Otsu threshold: ([\d.]+)', output)
    objects = []
    for match in re.finditer(r'Object \d+: area=(\d+), bbox=\((\d+), (\d+), (\d+), (\d+)\)', output):
        area = int(match.group(1))
        bbox = (int(match.group(2)), int(match.group(3)), int(match.group(4)), int(match.group(5)))
        objects.append({'area': area, 'bbox': bbox})
    return {
        'num_objects': int(num_objects.group(1)) if num_objects else 0,
        'time_sec': float(time_match.group(1)) if time_match else 0.0,
        'threshold': float(threshold_match.group(1)) if threshold_match else 0.0,
        'objects': objects
    }

def compare_results(cpp, python):
    print("Comparison:")
    print(f"C++ num objects: {cpp['num_objects']}, Python: {python['num_objects']} - {'Match' if cpp['num_objects'] == python['num_objects'] else 'Mismatch'}")
    print(f"C++ time: {cpp['time_ms']} ms, Python: {python['time_sec']*1000:.0f} ms")
    print(f"C++ threshold: {cpp['threshold']}, Python: {python['threshold']} - {'Match' if abs(cpp['threshold'] - python['threshold']) <= 1 else 'Mismatch'}")
    min_len = min(len(cpp['objects']), len(python['objects']))
    for i in range(min_len):
        c_obj = cpp['objects'][i]
        p_obj = python['objects'][i]
        area_match = abs(c_obj['area'] - p_obj['area']) <= 1  # allow small difference
        bbox_match = c_obj['bbox'] == p_obj['bbox']
        print(f"Object {i+1}: C++ area {c_obj['area']}, bbox {c_obj['bbox']}; Python area {p_obj['area']}, bbox {p_obj['bbox']} - Area {'Match' if area_match else 'Mismatch'}, BBox {'Match' if bbox_match else 'Mismatch'}")

def main():
    images_dir = 'images'
    bmp_files = glob.glob(os.path.join(images_dir, '*.bmp'))
    for bmp in bmp_files:
        base = os.path.splitext(os.path.basename(bmp))[0]
        print(f"\nProcessing {bmp}")
        
        # Run C++
        cpp_result = subprocess.run(['.\\build\\Debug\\image_segmentation.exe', bmp, f'output/cpp_{base}'], capture_output=True, text=True, cwd='.')
        cpp_data = parse_cpp_output(cpp_result.stdout)
        
        # Run Python
        py_result = subprocess.run(['python', 'image_segmentation.py', bmp, f'output/py_{base}'], capture_output=True, text=True)
        py_data = parse_python_output(py_result.stdout)
        
        compare_results(cpp_data, py_data)

if __name__ == "__main__":
    main()
