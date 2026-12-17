#!/system/bin/sh
# Updates the Recently Played and Favourites pages, runs the emulator, then
# updates them again so a favourite added in the game shows straight away.
R=/mnt/hdisk/ASPh/hack/bin/recent
/system/bin/sh $R/recent.sh >/dev/null 2>&1
/mnt/hdisk/ASPh/hack/bin/psx/psx_emu_p21.dge "$@"
rc=$?
/system/bin/sh $R/recent.sh >/dev/null 2>&1
exit $rc
