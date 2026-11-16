# Appliance image (pi-gen)

`build-image.sh` assembles the reproducible "alarm-clock" appliance image:

- Raspberry Pi OS **Lite 64-bit** (trixie), pinned kernel/firmware
- `dtoverlay=vc4-kms-v3d` -> DRM/KMS (the render path for Qt EGLFS)
- `dtoverlay=vc4-kms-dsi-waveshare-panel-v2,8_8_inch_a` -> Waveshare 8.8" DSI panel
  (480x1920, native **portrait** - pinned via `video=DSI-1:480x1920@60` on the
  kernel cmdline) + Goodix touch
- `dtparam=i2s=on` + `dtoverlay=max98357a` (+ `dtparam=audio=off`) -> MAX98357A
  I2S DAC as the default ALSA card, the kiosk container gets `--device /dev/snd`
- user `clock` + SSH enabled
- `systemd-timesyncd` (NTP server configurable in the stage script)
- volatile journald (SD-wear)
- Docker + `kiosk.service` (container autostart, `Restart=always`).
  `python3-rpi-lgpio` for GPIO (trixie dropped `pigpiod`)

## Build

```bash
./image/build-image.sh          # needs Docker on the host; privileged container
# or via CI: manual pipeline job "os-image"
```

Output: `pi-gen-work/deploy/alarm-clock-*.img.xz`

## Flash

```bash
xz -dk alarm-clock-*.img.xz
sudo dd bs=4M if=alarm-clock-*.img of=/dev/sdX conv=fsync status=progress
# or: Raspberry Pi Imager -> Operating System -> Use custom -> *.img
```

## First boot checklist

1. Pi boots headless, find it via `alarm-clock` mDNS or your router's DHCP list.
2. `ssh clock@alarm-clock` (change the password from `build-image.sh` first!).
3. Load the app image so the first boot works even offline:
   `docker save alarm-clock:latest | ssh clock@alarm-clock sudo docker load`
4. `sudo systemctl status kiosk.service` -> the clock face appears on the DSI
   display. Until the first NTP sync you'll see the **TIME NOT VERIFIED**
   banner - that's the designed behavior.
5. If the display stays black: check `vc4-kms-v3d` in `config.txt`
   (`sudo vcgencmd dtvideo` / `dmesg | grep -i drm`), and whether the
   Waveshare overlay is needed (set in the stage script).

## Why pi-gen (and not Buildroot/Yocto/balenaOS)

Keeps stock Raspberry Pi OS packages (Qt, docker), builds in CI like any
artifact, and the SD card stays disposable: app updates arrive as new
containers, never by hand-editing the OS.
