/* asp_extras.h - suspend and resume, start over, favourites.
 *
 * Shared by the console emulators. Include after asp_help.h: the notices
 * borrow the controls list's drawing (cht_text, man_grab_background).
 *
 * Suspend: quitting writes the whole machine state to
 *   <emulator dir>/suspend/<rom name>.sus
 * and the next launch of that game restores it. The file is renamed to
 * .sus.used before it is loaded, so a state is only ever resumed once: if the
 * stick is switched off without quitting, the next launch starts from the
 * battery save instead of rolling back to an older suspend (which would also
 * roll the battery save back, since a state carries it). suspend=0 in
 * asp_screen.cfg turns it off.
 *
 * Hold Select + Left for a second: start the game over (the console is
 * reset; the suspend is written again on quit as usual).
 * Hold Select + Right for a second: add the game to Favourites, or take it
 * off. The game id comes from the launcher's log (its last "argv:" line);
 * the list is hack/bin/recent/favourites.txt and recent.sh builds the page.
 */
#ifndef ASP_EXTRAS_H
#define ASP_EXTRAS_H
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

static char asp_x_dir[512];          /* the emulator's own directory */
static char asp_sus_file[700], asp_sus_tmp[710], asp_sus_used[710];
static int asp_sus_on = -1;

static const char *asp_x_exedir(void)
{
	int n;
	if (asp_x_dir[0]) return asp_x_dir;
	n = readlink("/proc/self/exe", asp_x_dir, sizeof(asp_x_dir) - 1);
	if (n <= 0) { strcpy(asp_x_dir, "."); return asp_x_dir; }
	asp_x_dir[n] = 0;
	while (n > 0 && asp_x_dir[n - 1] != '/') n--;
	asp_x_dir[n ? n - 1 : 0] = 0;
	return asp_x_dir;
}

/* The card's ASPh folder: three levels up from hack/bin/<console>. */
static const char *asp_x_root(void)
{
	static char root[512];
	int i, n;
	if (root[0]) return root;
	strncpy(root, asp_x_exedir(), sizeof(root) - 1);
	for (i = 0; i < 3; i++) {
		n = (int)strlen(root);
		while (n > 0 && root[n - 1] != '/') n--;
		root[n ? n - 1 : 0] = 0;
	}
	if (getenv("ASP_ROOT")) strncpy(root, getenv("ASP_ROOT"), sizeof(root) - 1);
	return root;
}

static int asp_sus_enabled(void)
{
	char path[600], line[200];
	FILE *f;
	int v;
	if (asp_sus_on >= 0) return asp_sus_on;
	asp_sus_on = 1;
	snprintf(path, sizeof(path), "%s/asp_screen.cfg", asp_x_exedir());
	if ((f = fopen(path, "r")) != NULL) {
		while (fgets(line, sizeof(line), f))
			if (sscanf(line, "suspend = %d", &v) == 1 || sscanf(line, "suspend=%d", &v) == 1)
				asp_sus_on = v != 0;
		fclose(f);
	}
	fprintf(stderr, "asp: suspend=%d\n", asp_sus_on);
	return asp_sus_on;
}

/* Call once the ROM path is known. */
static void asp_sus_setup(const char *rom)
{
	char dir[600], base[300];
	const char *b = strrchr(rom, '/');
	char *dot;
	strncpy(base, b ? b + 1 : rom, sizeof(base) - 1);
	base[sizeof(base) - 1] = 0;
	if ((dot = strrchr(base, '.')) != NULL && dot != base) *dot = 0;
	snprintf(dir, sizeof(dir), "%s/suspend", asp_x_exedir());
	mkdir(dir, 0777);
	snprintf(asp_sus_file, sizeof(asp_sus_file), "%s/%s.sus", dir, base);
	snprintf(asp_sus_tmp, sizeof(asp_sus_tmp), "%s.tmp", asp_sus_file);
	snprintf(asp_sus_used, sizeof(asp_sus_used), "%s.used", asp_sus_file);
}

/* The state to resume, or NULL. Moves it aside first (see the top). */
static const char *asp_sus_take(void)
{
	struct stat st;
	if (!asp_sus_enabled() || !asp_sus_file[0]) return NULL;
	if (getenv("ASP_NO_RESUME")) return NULL;
	if (stat(asp_sus_file, &st) != 0 || st.st_size == 0) return NULL;
	if (rename(asp_sus_file, asp_sus_used) != 0) return NULL;
	sync();
	fprintf(stderr, "asp: resuming from %s\n", asp_sus_file);
	return asp_sus_used;
}

/* After the emulator has written asp_sus_tmp: make it the suspend state. */
static int asp_sus_commit(void)
{
	struct stat st;
	int fd;
	if (stat(asp_sus_tmp, &st) != 0 || st.st_size == 0) {
		fprintf(stderr, "asp: suspend not written\n");
		unlink(asp_sus_tmp);
		return 0;
	}
	if ((fd = open(asp_sus_tmp, O_RDONLY)) >= 0) { fsync(fd); close(fd); }
	if (rename(asp_sus_tmp, asp_sus_file) != 0) return 0;
	sync();
	fprintf(stderr, "asp: suspended to %s (%ld bytes)\n", asp_sus_file, (long)st.st_size);
	return 1;
}

/* Hold Select + a direction for a second. which: 0 = Left, 1 = Right.
 * Returns 1 once per hold. */
static int asp_x_dir_down(SDL_Joystick *j, int which)
{
	Uint8 *ks = SDL_GetKeyState(NULL);
	if (ks && ks[which ? SDLK_RIGHT : SDLK_LEFT]) return 1;
	return j && SDL_JoystickNumHats(j) > 0 &&
		(SDL_JoystickGetHat(j, 0) & (which ? SDL_HAT_RIGHT : SDL_HAT_LEFT));
}

static int asp_x_hold(int which, int sel, SDL_Joystick *j)
{
	static Uint32 since[2];
	if (sel && asp_x_dir_down(j, which)) {
		if (since[which] == 0) since[which] = SDL_GetTicks() | 2;
		else if (since[which] != 1 && SDL_GetTicks() - since[which] > 1000) {
			since[which] = 1;
			return 1;
		}
	} else
		since[which] = 0;
	return 0;
}

/* A short message in a box in the middle of the picture. ms > 0: the game
 * is paused that long, then the picture comes back. ms == 0: drawn and left
 * (for "Saving" on the way out). */
static void asp_notice(const char *msg, int ms)
{
	int ox = asp_inset_x, oy = asp_inset_y;
	int aw = asp_fb_w - 2 * asp_inset_x, ah = asp_fb_h - 2 * asp_inset_y;
	int tw, bw, bh, bx, by;
	double kx;
	if (!asp_fb_first_frame_setup()) return;
#ifdef ASP_MAN_PRESENTER
	{	/* let a picture still being drawn on the other thread finish */
		int idle, guard = 0;
		do {
			pthread_mutex_lock(&pb_mx);
			idle = pb_busy < 0 && pb_ready < 0;
			pthread_mutex_unlock(&pb_mx);
			if (!idle) SDL_Delay(2);
		} while (!idle && guard++ < 250);
	}
#endif
	if (aw <= 0 || ah <= 0) { ox = oy = 0; aw = asp_fb_w; ah = asp_fb_h; }
	kx = man_kx();
	if (ms > 0 && audio_ok) SDL_PauseAudio(1);
	man_grab_background(ox, oy, aw, ah);
	if (man_view == NULL) man_view = (uint16_t *)malloc((size_t)aw * ah * 2);
	if (man_view == NULL) return;
	if (man_bg) memcpy(man_view, man_bg, (size_t)aw * ah * 2);
	else memset(man_view, 0, (size_t)aw * ah * 2);
	tw = cht_textw(msg, kx);
	bw = tw + 80; bh = ASP_FONT_H_PX + 44;
	if (bw > aw) bw = aw;
	bx = (aw - bw) / 2; by = (ah - bh) / 2;
	cht_fill(man_view, aw, ah, bx, by, bw, bh, 0x4A69);
	cht_fill(man_view, aw, ah, bx + 2, by + 2, bw - 4, bh - 4, 0x10A3);
	cht_text(man_view, aw, ah, bx + 40, by + 22, msg, 0xFFC43C, kx, bw - 80);
	asp_fb_present(man_view, aw, ah, aw, ox, oy, aw, ah);
	if (ms <= 0) return;
	SDL_Delay(ms);
	free(man_bg); man_bg = NULL;
	asp_fb_clear();
	asp_reset_target_cache();
	if (audio_ok) SDL_PauseAudio(0);
}

/* The launcher's id for the running game: its last "argv:" log line. */
static int asp_x_game_id(char *id, int n)
{
	char path[600], line[400];
	FILE *f;
	id[0] = 0;
	snprintf(path, sizeof(path), "%s/log.asp.txt", asp_x_root());
	if ((f = fopen(path, "r")) == NULL) return 0;
	while (fgets(line, sizeof(line), f)) {
		char *p = line, *e;
		if (strncmp(p, "argv: ", 6) != 0) continue;
		p += 6;
		for (e = p; *e && *e != '\r' && *e != '\n' && *e != ' '; e++) ;
		*e = 0;
		if (*p) { strncpy(id, p, n - 1); id[n - 1] = 0; }
	}
	fclose(f);
	return id[0] != 0;
}

/* Returns 1 added, 0 removed, -1 could not tell which game this is. */
static int asp_fav_toggle(void)
{
	char id[200], path[600], tmp[620], line[300];
	char *keep[512];
	int n = 0, i, found = 0, fd;
	FILE *f;
	if (!asp_x_game_id(id, sizeof(id))) return -1;
	snprintf(path, sizeof(path), "%s/hack/bin/recent/favourites.txt", asp_x_root());
	snprintf(tmp, sizeof(tmp), "%s.tmp", path);
	if ((f = fopen(path, "r")) != NULL) {
		while (n < 512 && fgets(line, sizeof(line), f)) {
			char *e = line + strcspn(line, "\r\n ");
			*e = 0;
			if (!line[0]) continue;
			if (strcmp(line, id) == 0) { found = 1; continue; }
			keep[n++] = strdup(line);
		}
		fclose(f);
	}
	if ((f = fopen(tmp, "w")) == NULL) return -1;
	for (i = 0; i < n; i++) { fprintf(f, "%s\n", keep[i]); free(keep[i]); }
	if (!found) fprintf(f, "%s\n", id);
	fflush(f);
	fd = fileno(f);
	fsync(fd);
	fclose(f);
	rename(tmp, path);
	sync();
	fprintf(stderr, "asp: %s %s favourites\n", id, found ? "removed from" : "added to");
	return !found;
}

/* Once a frame, beside asp_help_poll. Returns 1 if the game should be reset
 * (the caller knows how), 2 to quit (tests only, ASP_QUIT_AT). */
static int asp_extras_poll(int sel, SDL_Joystick *j)
{
	static long quit_at = -2, frames;
	if (quit_at == -2) quit_at = getenv("ASP_QUIT_AT") ? atol(getenv("ASP_QUIT_AT")) : -1;
	if (quit_at >= 0 && ++frames == quit_at) return 2;   /* tests: quit as if Options */
	if (asp_x_hold(1, sel, j)) {
		int r = asp_fav_toggle();
		asp_notice(r < 0 ? "Could not tell which game this is" :
			r ? "Added to Favourites" : "Removed from Favourites", 1200);
	}
	if (asp_x_hold(0, sel, j)) {
		asp_notice("Starting over", 700);
		return 1;
	}
	return 0;
}

#endif
