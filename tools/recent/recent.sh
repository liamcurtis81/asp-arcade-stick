#!/system/bin/sh
# Recently Played page: rebuilds local/Korean/games.ini from the launches the
# launcher writes to log.asp.txt ("argv: <game id>"), kept across power-offs
# in history.txt. Run by the emulator wrappers just before each game starts.
B=busybox
D=/mnt/hdisk/ASPh
R=$D/hack/bin/recent
H=$R/history.txt
G=$D/local/Korean/games.ini
N=20

$B touch $H
# launches since this power-on, oldest first
$B grep '^argv: ' $D/log.asp.txt | $B sed 's/^argv: //' | $B tr -d '\r ' > $R/new.tmp
# history then this session; keep each game's last appearance, oldest first;
# keep at most 200 so the file stays small
$B cat $H $R/new.tmp | $B awk 'NF { a[++n] = $1 }
  END { m = 0
        for (i = n; i >= 1; i--) if (!(a[i] in s)) { s[a[i]] = 1; o[++m] = a[i] }
        if (m > 200) m = 200
        for (i = m; i >= 1; i--) print o[i] }' > $R/history.tmp && $B mv $R/history.tmp $H

# newest first, only games that still have a folder on the card
{
  $B printf '#=========Game list  =================\n#Type 1 STG, 2 ACT, 3 FTG, 4 PUZ, 5 OTHER\n#English\n\n[TIME]=< >\n[TYPE]=< >\n[NAME]=< >\n\n\n'
  i=0
  for id in $($B awk '{ l[NR] = $0 } END { for (i = NR; i >= 1; i--) print l[i] }' $H); do
    [ $i -ge $N ] && break
    [ -d "$D/games/$id" ] || continue
    $B printf '[GAME]\n[ID]=<%d>\n[TIME]=< >\n[TYPE]=< >\n[NAME]=<  >\n[DIR]=<%s>\n[GAME\\]\n\n' $i "$id"
    i=$((i + 1))
  done
} > $G.tmp && $B mv $G.tmp $G
$B rm -f $R/new.tmp
$B sync
