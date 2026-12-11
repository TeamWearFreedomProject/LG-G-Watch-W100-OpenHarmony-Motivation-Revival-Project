# Stage 20B — OpenHarmony Native Core (file API subset)
Actual upstream commonlibrary_utils_lite file/src/file_impl_hal/file.c, pinned at 1e88eb4db9ccf57ad51c371dba6710842c99c25d, compiled unchanged with the project's POSIX HAL. The securec header is an upstream dependency; no securec routines are used by this source. This is an ARM Linux/glibc adaptation, not the full OpenHarmony userspace or ArkUI. The Stage 20A GPU binary is preserved independently. No graphics, kernel, power, BMS or partition changes.

Run the workflow and extract the dory-stage20b-armhf artifact inside C:\platform-tools. The probe runs as ceres and only writes a unique temporary directory under /tmp, then cleans it up. The QEMU test is not hardware validation.

PowerShell:

```powershell
cd C:\platform-tools
.\adb.exe wait-for-device
.\adb.exe push .\dory-stage20b-armhf\dory-stage20b /home/ceres/dory-stage20b
.\adb.exe shell chmod 755 /home/ceres/dory-stage20b
.\adb.exe shell "su - ceres -c 'timeout 20 /home/ceres/dory-stage20b'" | Tee-Object -FilePath .\stage20b-result.txt
```

Expected STAGE20B_PASS. The linked archive is for subsequent port development. Do not install it into system library paths.
