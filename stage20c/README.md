# Stage 20C — ArkUI Lite animation subset + GPU bridge

Builds real, pinned upstream OpenHarmony arkui_ui_lite EasingEquation and graphic_graphic_utils_lite graphic_math sources, unmodified. A project-specific bridge supplies the curve position to the proven Stage 20A GLES shader. This is not a complete ArkUI runtime, ACE engine, widgets or independent rootfs. The easing computation runs on CPU; GPU draws the translated triangle. CI checks the easing under ARM QEMU, not the GPU. Hardware tests require actual dory. Physical display is not proven by eglSwapBuffers or readback; observe it separately.

Extract artifact under C:\platform-tools\dory-stage20c-armhf.

```powershell
cd C:\platform-tools
.\adb.exe wait-for-device
.\adb.exe push .\dory-stage20c-armhf\dory-stage20c /home/ceres/dory-stage20c
.\adb.exe shell chmod 755 /home/ceres/dory-stage20c
.\adb.exe shell mcetool -D on
try {
    .\adb.exe shell "su - ceres -c 'XDG_RUNTIME_DIR=/run/user/1000 WAYLAND_DISPLAY=wayland-0 EGL_PLATFORM=wayland timeout 20 /home/ceres/dory-stage20c'" | Tee-Object -FilePath .\stage20c-result.txt
} finally {
    .\adb.exe shell mcetool -D off
}
```
Expected: moving red triangle, varying blue background, OH_EASING=PASS, Adreno renderer, five GPU readback passes, 120 swaps, STAGE20C_PASS. No kernel, PMIC, BMS, watchdog, charging, partition or permanent suspend changes. Keep Stage 20A and B intact. Future standalone image goal: new minimal rootfs; retain working HAL, libhybris and power stack until replacements are verified; produce boot.img and userdata.img, checksums, manifest, restoration tests and release artifacts, with proprietary driver redistribution review.