/* asp_help.h - the controls list: hold Select on its own for a second.
 *
 * Shared by the console emulators, like asp_cheats.h (include it after that
 * header: it draws with cht_text/cht_fill and pauses the game the same way).
 * Before including, define ASP_HELP_SYS as one of "fc", "sfc", "md", "gba",
 * "psx": the list shows that emulator's own way out and, on the PlayStation,
 * the disc change.
 */
#ifndef ASP_HELP_H
#define ASP_HELP_H

#ifndef ASP_HELP_SYS
#define ASP_HELP_SYS ""
#endif

struct asp_help_row { const char *what, *how; };

static int help_is(const char *s) { return strcmp(ASP_HELP_SYS, s) == 0; }

/* Rows for the stick or the pad; a NULL "how" starts a section. */
static int help_rows(struct asp_help_row *r)
{
	int n = 0;
#define ROW(a, b) do { r[n].what = (a); r[n].how = (b); n++; } while (0)
	if (!pad_mode) {
		if (help_is("md")) ROW("Back to the menu", "Options for PicoDrive's menu, then Exit");
		else ROW("Back to the menu", "Options");
		ROW("Manual or move list", "Hold Select + upper grey");
		ROW("Cheats", "Hold Select + Down");
		ROW("Scan lines off / soft / strong", "Hold Select + Up");
		ROW("Start the game over", "Hold Select + Left");
		ROW("Favourite on / off", "Hold Select + Right");
		if (help_is("psx")) ROW("Next disc", "Hold Select + lower grey");
		ROW("This list", "Hold Select");
		ROW("In the manual", NULL);
		ROW("Turn the page", "Greys, or Left / Right");
		ROW("Zoom in / out", "Blue / Yellow");
		ROW("Move around when zoomed", "Stick");
		ROW("Close", "Start");
		ROW("In the cheats list", NULL);
		ROW("Switch on / off", "Blue");
		ROW("Page up / down", "Greys");
		ROW("Close", "Yellow or Start");
	} else {
		if (help_is("md")) ROW("Back to the menu", "Minus for PicoDrive's menu, then Exit");
		else ROW("Back to the menu", "Hold Select + Start");
		ROW("Manual or move list", "Hold Select + L     M30: - + Z");
		ROW("Cheats", "Hold Select + Down");
		ROW("Scan lines off / soft / strong", "Hold Select + Up");
		ROW("Start the game over", "Hold Select + Left");
		ROW("Favourite on / off", "Hold Select + Right");
		if (help_is("psx")) ROW("Next disc", "Hold Select + R     M30: - + C");
		ROW("This list", "Hold Select     M30: hold -");
		ROW("In the manual", NULL);
		ROW("Turn the page", "L / R, or Left / Right");
		ROW("Zoom in / out", "A / B");
		ROW("Move around when zoomed", "D-pad");
		ROW("Close", "Start");
		ROW("In the cheats list", NULL);
		ROW("Switch on / off", "A");
		ROW("Page up / down", "L / R");
		ROW("Close", "B or Start");
	}
#undef ROW
	return n;
}

static void help_draw(void)
{
	struct asp_help_row r[32];
	int n = help_rows(r), i, y;
	int ox = asp_inset_x, oy = asp_inset_y;
	int aw = asp_fb_w - 2 * asp_inset_x, ah = asp_fb_h - 2 * asp_inset_y;
	double kx = man_kx();
	int margin, col2, row_h = ASP_FONT_H_PX + 2;

	if (aw <= 0 || ah <= 0) { ox = oy = 0; aw = asp_fb_w; ah = asp_fb_h; }
	margin = (int)(aw * 0.08);
	col2 = margin + (int)(aw * 0.36);
	if (man_view == NULL) man_view = (uint16_t *)malloc((size_t)aw * ah * 2);
	if (man_view == NULL) return;
	if (man_bg) memcpy(man_view, man_bg, (size_t)aw * ah * 2);
	else memset(man_view, 0, (size_t)aw * ah * 2);

	cht_text(man_view, aw, ah, margin, 24, pad_mode ? "Controls   pad" : "Controls   stick",
		0xFFC43C, kx, aw - 2 * margin);
	cht_fill(man_view, aw, ah, margin, 24 + ASP_FONT_H_PX + 8, aw - 2 * margin, 2, 0x4A69);
	y = 24 + ASP_FONT_H_PX + 20;
	for (i = 0; i < n; i++) {
		if (r[i].how == NULL) {          /* section heading */
			y += row_h / 3;
			cht_text(man_view, aw, ah, margin, y, r[i].what, 0xFFC43C, kx, aw - 2 * margin);
		} else {
			cht_text(man_view, aw, ah, margin, y, r[i].what, 0x9AA0B4, kx, col2 - margin - 16);
			cht_text(man_view, aw, ah, col2, y, r[i].how, 0xEBEBEB, kx, aw - margin - col2);
		}
		y += row_h;
	}
	{
		const char *hint = "Quitting saves your place.     Start to close";
		int hw = cht_textw(hint, kx);
		cht_text(man_view, aw, ah, (aw - hw) / 2, ah - ASP_FONT_H_PX - 18, hint, 0x9AA0B4, kx, aw);
	}
	asp_fb_present(man_view, aw, ah, aw, ox, oy, aw, ah);
}

/* Runs with the game paused; returns when the player closes it. */
static void help_show(void)
{
	int p_start = 1, p_out = 1, p_sel = 1, released = 0;
	if (!asp_fb_first_frame_setup()) return;
#ifdef ASP_MAN_PRESENTER
	for (;;) {
		int idle;
		pthread_mutex_lock(&pb_mx);
		idle = pb_busy < 0 && pb_ready < 0;
		pthread_mutex_unlock(&pb_mx);
		if (idle) break;
		SDL_Delay(2);
	}
#endif
	if (audio_ok) SDL_PauseAudio(1);
	{
		int aw = asp_fb_w - 2 * asp_inset_x, ah = asp_fb_h - 2 * asp_inset_y;
		int ox = asp_inset_x, oy = asp_inset_y;
		if (aw <= 0 || ah <= 0) { ox = oy = 0; aw = asp_fb_w; ah = asp_fb_h; }
		man_grab_background(ox, oy, aw, ah);
	}
	fprintf(stderr, "asp: controls list open\n");
	help_draw();
	for (;;) {
		SDL_Event ev;
		int l1, r1, zin, zout, start, sel_b;
		while (SDL_PollEvent(&ev))
			if (ev.type == SDL_QUIT) { quit_now = 1; goto out; }
		SDL_JoystickUpdate();
		man_buttons(&l1, &r1, &zin, &zout, &start, &sel_b);
		if (getenv("ASP_HELP_SCRIPT")) { help_draw(); if (getenv("ASP_HELP_EXIT")) _exit(0); break; }
		if (!sel_b) released = 1;
		/* Start or back closes it; so does Select pressed again after
		 * letting go of the hold that opened it. */
		if (man_pressed(start, &p_start) || man_pressed(zout, &p_out)) break;
		if (released && man_pressed(sel_b, &p_sel)) break;
		if (!released) p_sel = 1;
		SDL_Delay(16);
	}
out:
	fprintf(stderr, "asp: controls list closed\n");
	free(man_bg); man_bg = NULL;
	asp_fb_clear();
	asp_reset_target_cache();
	if (audio_ok) SDL_PauseAudio(0);
}

/* How many inputs are down: keys, buttons, the hat, and sticks pushed well
 * off centre. Select on its own counts one. */
static int help_inputs_down(SDL_Joystick *j)
{
	int n = 0, i, nk;
	Uint8 *ks = SDL_GetKeyState(&nk);
	for (i = 0; ks && i < nk; i++) if (ks[i]) n++;
	if (j) {
		for (i = 0; i < SDL_JoystickNumButtons(j); i++) if (SDL_JoystickGetButton(j, i)) n++;
		for (i = 0; i < SDL_JoystickNumHats(j); i++) if (SDL_JoystickGetHat(j, i)) n++;
		for (i = 0; i < SDL_JoystickNumAxes(j); i++) {
			int a = SDL_JoystickGetAxis(j, i);
			if (a > 20000 || a < -20000) n++;
		}
	}
	return n;
}

/* Once a frame. Returns 1 when Select has been held a second with nothing
 * else pressed in that time, so the Select combinations never open it. */
static int asp_help_poll(int sel, SDL_Joystick *j)
{
	static Uint32 since;
	static int base;
	static long at = -2, frames;
	int n;
	if (at == -2) at = getenv("ASP_HELP_AT") ? atol(getenv("ASP_HELP_AT")) : -1;
	if (at >= 0 && ++frames == at) return 1;
	if (!sel) { since = 0; return 0; }
	n = help_inputs_down(j);
	if (since == 0) { since = n > 2 ? 1 : (SDL_GetTicks() | 2); base = n; return 0; }
	if (since == 1) return 0;
	/* Select may count once or twice (key and button) depending on the
	 * controller: anything beyond what was down when it went down makes
	 * this a combination, so wait for Select to be let go. */
	if (n > base) { since = 1; return 0; }
	if (SDL_GetTicks() - since > 1000) { since = 1; return 1; }
	return 0;
}

#endif
