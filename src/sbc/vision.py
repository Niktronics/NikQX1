from pathlib import Path
import platform
import time
import cv2 as cv
import numpy as np


class Vision:
    def __init__(self, camera_index=0, out_queue=None, stop_event=None, show_fps=True):
        self.camera_index = camera_index
        self.out_queue = out_queue
        self.stop_event = stop_event
        self.show_fps = show_fps

        self.w, self.h = 320, 180
        self.num_disp = 96
        self.block_size = 5

        self.params_file = Path(__file__).resolve().parent / "other" / "stereo_params.npz"

        valid_x = self.num_disp + self.block_size // 2
        step = (self.w - valid_x) / 3
        self.grids = {
            "SINISTRA": (int(valid_x), int(valid_x + step)),
            "CENTRO": (int(valid_x + step), int(valid_x + 2 * step)),
            "DESTRA": (int(valid_x + 2 * step), self.w),
        }
        self.y1, self.y2 = int(0.25 * self.h), int(0.75 * self.h)

    def load_calibration(self):
        p = np.load(self.params_file)
        K1 = p["K1"].copy()
        D1 = p["D1"]
        K2 = p["K2"].copy()
        D2 = p["D2"]
        R = p["R"]
        T = p["T"]

        baseline = float(np.linalg.norm(T))
        if baseline > 10:
            baseline /= 1000.0

        K1[0, :] *= (self.w / 1280)
        K1[1, :] *= (self.h / 720)
        K2[0, :] *= (self.w / 1280)
        K2[1, :] *= (self.h / 720)

        size = (self.w, self.h)
        R1, R2, P1, P2, _, _, _ = cv.stereoRectify(K1, D1, K2, D2, size, R, T, flags=cv.CALIB_ZERO_DISPARITY, alpha=0)
        m1x, m1y = cv.initUndistortRectifyMap(K1, D1, R1, P1, size, cv.CV_16SC2)
        m2x, m2y = cv.initUndistortRectifyMap(K2, D2, R2, P2, size, cv.CV_16SC2)
        return m1x, m1y, m2x, m2y, float(P1[0, 0]), baseline

    def create_stereo(self):
        return cv.StereoSGBM_create(
            minDisparity=0,
            numDisparities=self.num_disp,
            blockSize=self.block_size,
            P1=8 * self.block_size ** 2,
            P2=32 * self.block_size ** 2,
            disp12MaxDiff=1,
            preFilterCap=31,
            uniquenessRatio=8,
            speckleWindowSize=60,
            speckleRange=2,
        )

    def analyze(self, depth, mask):
        res = {}
        for name, (x1, x2) in self.grids.items():
            vals = depth[self.y1:self.y2, x1:x2][mask[self.y1:self.y2, x1:x2]]
            if len(vals) < 20:
                res[name] = {"distance": None, "status": "LIBERO"}
            else:
                d = float(np.percentile(vals, 15))
                status = "PERICOLO" if d < 0.30 else ("ATTENZIONE" if d < 0.5 else "LIBERO")
                res[name] = {"distance": d, "status": status}
        return res

    def run(self):
        m1x, m1y, m2x, m2y, focal, baseline = self.load_calibration()
        stereo = self.create_stereo()

        backend = cv.CAP_MSMF if platform.system() == "Windows" else cv.CAP_V4L2
        cap = cv.VideoCapture(self.camera_index, backend)
        if not cap.isOpened():
            cap = cv.VideoCapture(self.camera_index)
        if not cap.isOpened():
            print(f"[VISION] Impossibile aprire camera {self.camera_index}")
            return

        cap.set(cv.CAP_PROP_FOURCC, cv.VideoWriter_fourcc(*"MJPG"))
        cap.set(cv.CAP_PROP_FRAME_WIDTH, 1280)
        cap.set(cv.CAP_PROP_FRAME_HEIGHT, 360)
        cap.set(cv.CAP_PROP_FPS, 30)
        cap.set(cv.CAP_PROP_BUFFERSIZE, 1)

        print("[VISION] Avviata.")
        frame_idx = 0
        fps_t0 = time.perf_counter()

        try:
            while not (self.stop_event and self.stop_event.is_set()):
                ret, frame = cap.read()

                if not ret or frame is None:
                    time.sleep(0.01)
                    continue

                if frame.shape[:2] != (360, 1280):
                    print(f"[VISION] Modalità inattesa: {frame.shape[1]}x{frame.shape[0]}, mi fermo.")
                    break

                small = cv.resize(frame, (2 * self.w, self.h), interpolation=cv.INTER_AREA)
                left = small[:, :self.w]
                right = small[:, self.w:]

                rect_l = cv.remap(left, m1x, m1y, cv.INTER_LINEAR)
                rect_r = cv.remap(right, m2x, m2y, cv.INTER_LINEAR)

                gray_l = cv.cvtColor(rect_l, cv.COLOR_BGR2GRAY)
                gray_r = cv.cvtColor(rect_r, cv.COLOR_BGR2GRAY)

                disp = stereo.compute(gray_l, gray_r).astype(np.float32) / 16.0

                frame_idx += 1
                if self.show_fps and frame_idx % 30 == 0:
                    now = time.perf_counter()
                    fps = 30.0 / (now - fps_t0)
                    fps_t0 = now
                    print(f"[VISION] FPS: {fps:.1f}")

                disp_mask = (disp > 0.5) & (disp < self.num_disp)
                depth = np.zeros_like(disp)
                depth[disp_mask] = focal * baseline / disp[disp_mask]
                mask = disp_mask & (depth >= 0.10) & (depth <= 5.0)

                obs = self.analyze(depth, mask)
                if self.out_queue:
                    self.out_queue.put({"source": "vision", "type": "obstacles", "data": obs})

        finally:
            cap.release()
            print("[VISION] Arrestata.")


if __name__ == "__main__":
    Vision().run()
