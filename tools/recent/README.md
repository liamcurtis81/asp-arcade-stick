# Recently Played page

The first launcher page (language slot `Korean`, listed first in
`local/lang_array.ini`) shows the last 20 games started, newest first.

- `recent.sh` rebuilds `local/Korean/games.ini` from the `argv: <id>` lines the
  launcher writes to `log.asp.txt` on every launch (stock Neo Geo games too),
  merged into `hack/bin/recent/history.txt`, which survives power-offs.
- Each emulator's `emuinfo.txt` entry points at a wrapper (`fcx.sh` etc.) that
  runs `recent.sh` and then `exec`s the real emulator.
- Stock Neo Geo launches do not go through a wrapper, so they reach the list
  the next time any other game is started.
- Page art: `tools/art/flat_gen.py` genre style, made by the snippet in the
  2.3 changelog entry. Inserting the page at index 0 shifted every
  `image/global_bg_N.png` and `image/main/game_focus_N/` up by one.
