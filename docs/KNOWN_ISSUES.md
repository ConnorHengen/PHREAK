# Verification limits

The hosted Linux environment cannot establish Windows or macOS GPU frame times. Native compilation and a headless campaign check are separate from a measured real-device playthrough.

The hybrid path still rasterizes a full 800×450 CPU frame. Changing display size does not resize the targeting buffer. Screen-space shadows cannot include occluders outside the view. The CPU packet test does not compile native shaders or present a frame. Five Linux dock samples during development took roughly 32–60 ms each including scene setup and UI, above the 16.7 ms target.
