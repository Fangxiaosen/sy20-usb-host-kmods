#!/bin/sh
# SY20 USB host experiment loader - runs entirely on-device
# Uses only applets verified on-device: insmod ls echo cat grep dmesg sleep
# kill sync reboot mkdir basename lsmod.

LOG=/tmp/usbhost.log
: > $LOG

log() { echo "$*" >> $LOG; }

# --- watchdog: reboot in 240s unless cancelled ---
( sleep 240; log "WATCHDOG FIRE - reboot"; sync; reboot -f ) &
WD=$!
cancel_wd() { kill $WD 2>/dev/null; }

log "=== SY20 USB host experiment start ==="
log "watchdog pid $WD (240s)"

mkdir -p /tmp/kmod
cd /tmp/kmod || { log "no /tmp/kmod"; reboot -f; }

log "--- insmod usbcore ---"
insmod ./usbcore.ko 2>>$LOG && log "usbcore OK" || { log "usbcore FAIL"; cancel_wd; reboot -f; }
ls /sys/bus/usb >/dev/null 2>&1 && log "usb bus registered" || log "WARN: no /sys/bus/usb"

log "--- insmod xhci-hcd ---"
insmod ./xhci-hcd.ko 2>>$LOG && log "xhci-hcd OK" || log "xhci-hcd FAIL (continue)"

log "--- unbind vendor dwc3 + insmod dual-role dwc3 ---"
DWC=/sys/devices/platform/e8b00000.usb_main/e8a00000.dwc3_core
echo e8a00000.dwc3_core > $DWC/driver/unbind 2>>$LOG && log "vendor dwc3 unbound" || log "unbind FAIL"
insmod ./dwc3.ko 2>>$LOG && log "dwc3 OK" || log "dwc3 FAIL"
lsmod >> $LOG

log "--- insmod xhci-plat-hcd ---"
insmod ./xhci-plat-hcd.ko 2>>$LOG && log "xhci-plat OK" || log "xhci-plat FAIL"
sleep 2

log "--- usbnet family ---"
for m in usb-common usbnet cdc_ether cdc_ncm rndis_host r8152 asix ax88179_178a; do
  if [ -f ./$m.ko ]; then
    insmod ./$m.ko 2>>$LOG && log "$m OK" || log "$m FAIL"
  fi
done

sleep 2
log "--- result snapshot ---"
ls /sys/bus/usb/devices/ >> $LOG 2>&1
cat /proc/net/dev >> $LOG
dmesg | grep -iE "xhci|usb|dwc3" >> $LOG

if ls /sys/bus/usb/devices/ >/dev/null 2>&1; then
  log "SUCCESS: usb bus has devices nodes"
  cancel_wd
  log "watchdog cancelled - staying alive"
else
  log "NO root hub after 8s - rebooting to restore gadget/adb"
  cancel_wd
  reboot -f
fi
log "=== end ==="
