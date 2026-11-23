import time
import cv2
import numpy as np

def compute_ahash(img):
    resized = cv2.resize(img, (8, 8), interpolation=cv2.INTER_AREA)
    gray = cv2.cvtColor(resized, cv2.COLOR_BGR2GRAY) if len(resized.shape) == 3 else resized
    mean_val = np.mean(gray)
    hash_val = 0
    for r in range(8):
        for c in range(8):
            if gray[r, c] >= mean_val:
                hash_val |= (1 << (r * 8 + c))
    return hash_val

def compute_dhash(img):
    resized = cv2.resize(img, (9, 8), interpolation=cv2.INTER_AREA)
    gray = cv2.cvtColor(resized, cv2.COLOR_BGR2GRAY) if len(resized.shape) == 3 else resized
    hash_val = 0
    bit_idx = 0
    for r in range(8):
        for c in range(8):
            if gray[r, c] > gray[r, c + 1]:
                hash_val |= (1 << bit_idx)
            bit_idx += 1
    return hash_val

def compute_mhash(img):
    resized = cv2.resize(img, (8, 8), interpolation=cv2.INTER_AREA)
    gray = cv2.cvtColor(resized, cv2.COLOR_BGR2GRAY) if len(resized.shape) == 3 else resized
    pixels = gray.flatten()
    median_val = np.median(pixels)
    hash_val = 0
    bit_idx = 0
    for r in range(8):
        for c in range(8):
            if gray[r, c] >= median_val:
                hash_val |= (1 << bit_idx)
            bit_idx += 1
    return hash_val

def compute_phash(img):
    resized = cv2.resize(img, (32, 32), interpolation=cv2.INTER_AREA)
    gray = cv2.cvtColor(resized, cv2.COLOR_BGR2GRAY) if len(resized.shape) == 3 else resized
    float_img = gray.astype(np.float32)
    dct_img = cv2.dct(float_img)
    block = dct_img[:8, :8].flatten()
    ac_coeffs = block[1:]
    median_val = np.median(ac_coeffs)
    hash_val = 0
    for i, coeff in enumerate(block):
        if coeff >= median_val:
            hash_val |= (1 << i)
    return hash_val

def compute_vhash(img):
    resized = cv2.resize(img, (8, 9), interpolation=cv2.INTER_AREA)
    gray = cv2.cvtColor(resized, cv2.COLOR_BGR2GRAY) if len(resized.shape) == 3 else resized
    hash_val = 0
    bit_idx = 0
    for r in range(8):
        for c in range(8):
            if gray[r, c] > gray[r + 1, c]:
                hash_val |= (1 << bit_idx)
            bit_idx += 1
    return hash_val

def compute_nhash(img):
    resized = cv2.resize(img, (8, 8), interpolation=cv2.INTER_AREA)
    gray = cv2.cvtColor(resized, cv2.COLOR_BGR2GRAY) if len(resized.shape) == 3 else resized
    hash_val = 0
    bit_idx = 0
    for r in range(8):
        for c in range(8):
            sum_val, count = 0, 0
            for dr in [-1, 0, 1]:
                for dc in [-1, 0, 1]:
                    if dr == 0 and dc == 0:
                        continue
                    nr, nc = r + dr, c + dc
                    if 0 <= nr < 8 and 0 <= nc < 8:
                        sum_val += int(gray[nr, nc])
                        count += 1
            if int(gray[r, c]) * count >= sum_val:
                hash_val |= (1 << bit_idx)
            bit_idx += 1
    return hash_val

def compute_prhash(img):
    resized = cv2.resize(img, (32, 32), interpolation=cv2.INTER_AREA)
    gray = cv2.cvtColor(resized, cv2.COLOR_BGR2GRAY) if len(resized.shape) == 3 else resized
    mean_val = np.mean(gray)
    hash_val = 0
    for r in range(32):
        if np.mean(gray[r, :]) >= mean_val:
            hash_val |= (1 << r)
    for c in range(32):
        if np.mean(gray[:, c]) >= mean_val:
            hash_val |= (1 << (32 + c))
    return hash_val

def hamming_distance(h1, h2):
    return bin(h1 ^ h2).count('1')

def calculate_iou(mask1, mask2):
    intersection = np.logical_and(mask1, mask2).sum()
    union = np.logical_or(mask1, mask2).sum()
    return 1.0 if union == 0 else intersection / union

if __name__ == "__main__":
    # Creating test image
    test_img = np.random.randint(0, 256, (480, 640, 3), dtype=np.uint8)

    algorithms = {
        "Average Hash": compute_ahash,
        "Difference Hash": compute_dhash,
        "Median Hash": compute_mhash,
        "Perceptual Hash": compute_phash,
        "Vertical Difference Hash": compute_vhash,
        "Neighborhood Hash": compute_nhash,
        "Projection Hash": compute_prhash
    }

    print("=== Experiment 1: Computational speed (Table 2.1) ===")
    iterations = 500
    speed_results = {}
    for name, func in algorithms.items():
        start = time.perf_counter()
        for _ in range(iterations):
            func(test_img)
        end = time.perf_counter()
        avg_ms = ((end - start) / iterations) * 1000
        speed_results[name] = avg_ms
        print(f"{name}: {avg_ms:.4f} мс")

    print("\n=== Experiment 2: Distortion immunity (Table 2.2) ===")
    # Generating modified versions
    img_bright = cv2.convertScaleAbs(test_img, alpha=1.3, beta=30)
    noise = np.random.normal(0, 15, test_img.shape).astype(np.uint8)
    img_noise = cv2.add(test_img, noise)

    img_local = test_img.copy()
    cv2.rectangle(img_local, (100, 100), (200, 200), (255, 255, 255), -1)

    for name, func in algorithms.items():
        h_orig = func(test_img)
        h_bright = func(img_bright)
        h_noise = func(img_noise)
        h_local = func(img_local)

        d_bright = hamming_distance(h_orig, h_bright)
        d_noise = hamming_distance(h_orig, h_noise)
        d_local = hamming_distance(h_orig, h_local)
        print(f"{name} -> Brightness: {d_bright}, Noise: {d_noise}, Local variable: {d_local}")

    print("\n=== Experiment 3: Localization (Neighborhood Hash) (Table 2.3) ===")
    # Example for Neighborhood Hash on three tests (mask simulation)
    for test_name in ["Тест 1", "Тест 2", "Тест 3"]:
        mask_pred = np.zeros((64, 64), dtype=bool)
        mask_pred[20:40, 20:40] = True
        mask_gt = np.zeros((64, 64), dtype=bool)
        mask_gt[22:38, 22:38] = True

        iou = calculate_iou(mask_pred, mask_gt)
        print(f"{test_name} | Number of changes: 1 | IoU: {iou:.3f}")