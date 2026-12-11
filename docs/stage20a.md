# Dory Stage 20A — GPU Bootstrap
Independent ARMv7 Linux graphics probe, NOT an OpenHarmony build. No kernel, firmware, partition, watchdog, charging or suspend changes. Keep AsteroidOS launcher running.

Run Actions > Dory Stage 20A GPU Bootstrap. Download dory-stage20a-armhf and extract. Build and hardware run need verification.

PowerShell, from platform-tools (adjust local binary path):

```powershell
.\adb.exe push .\dory-stage20a /home/ceres/dory-stage20a
.\adb.exe shell chmod 755 /home/ceres/dory-stage20a
.\adb.exe shell mcetool -D on
try {
    .\adb.exe shell "su - ceres -c 'XDG_RUNTIME_DIR=/run/user/1000 WAYLAND_DISPLAY=wayland-0 EGL_PLATFORM=wayland timeout 20 /home/ceres/dory-stage20a'" | Tee-Object stage20a.txt
} finally {
    .\adb.exe shell mcetool -D off
}
```
Expected visual: red triangle on changing blue background. Screen may be covered by launcher or incompatible shell protocol. Log reports globals and EGL errors. A successful swap is not proof of scanout. Driver identity and readback must pass separately. If execution fails, send stage20a.txt and build-info.txt. Do not replace target EGL or glibc libraries. Remove /home/ceres/dory-stage20a to clean up.