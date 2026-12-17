#!/system/bin/sh
# Updates the Recently Played page, then runs the emulator.
/system/bin/sh /mnt/hdisk/ASPh/hack/bin/recent/recent.sh >/dev/null 2>&1
exec /mnt/hdisk/ASPh/hack/bin/sfc/sfc_emu_p14.dge "$@"
