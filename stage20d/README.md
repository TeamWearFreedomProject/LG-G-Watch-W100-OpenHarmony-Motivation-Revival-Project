# Stage 20D: ArkUI GLES backend subset

Real upstream BaseGfxEngine header and manager implementation, Style, Color, Rect and easing from the same pinned revisions as 20C. DoryGfx implements Fill, limited DrawRect, full-circle DrawArc, and tightly packed A8 DrawLetter. GPU-only owned target uses an RGBA framebuffer object; this is NOT a general BufferInfo backend. Generic buffers, border/gradient, arbitrary paths, line and image transform, font rasterizer, input, and actual UIView/RootView dispatch remain unimplemented. Unsupported required methods flag failure. Texture composition uses a private GLES path, not generic Blit. No fake success stubs. Shader performs rounded rectangle and circle clipping, GL blending and sampling; font alpha mask is synthetic, not the actual ArkUI font stack. Easing is CPU math; rendering and composition use GPU. CI compiles and checks symbols; actual GPU verification requires device.

Extract dory-stage20d-armhf inside C:\platform-tools.

```powershell
cd C:\platform-tools
.\adb.exe wait-for-device
.\adb.exe push .\dory-stage20d-armhf\dory-stage20d /home/ceres/dory-stage20d
.\adb.exe shell chmod 755 /home/ceres/dory-stage20d
.\adb.exe shell mcetool -D on
try {
    .\adb.exe shell "su - ceres -c 'XDG_RUNTIME_DIR=/run/user/1000 WAYLAND_DISPLAY=wayland-0 EGL_PLATFORM=wayland timeout 30 /home/ceres/dory-stage20d'" | Tee-Object -FilePath .\stage20d-result.txt
} finally {
    .\adb.exe shell mcetool -D off
}
```
Expected: red rectangle, green circle, blue rounded rectangle, overlapping red/blue alpha rectangles, white clipped rectangle, yellow H bitmap, cyan animated bar. Readback checks on offscreen FBO and window surface. 120 swaps, STAGE20D_PASS. Observe physical screen separately. No kernel, PMIC, BMS, watchdog, boot or userdata changes; preserve working 20A-C. This is a step toward native OH UI integration, not an entire ArkUI UI engine.