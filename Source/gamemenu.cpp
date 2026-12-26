/**
 * @file gamemenu.cpp
 *
 * Implementation of the in-game menu functions.
 */
#include "all.h"
#include "engine/render/text_render.h"
#include "gmenu.h"
#include "plrctrls.h"
#include "storm/storm_cfg.h"
#if HAS_GAMECTRL || HAS_JOYSTICK || HAS_KBCTRL || HAS_DPAD
#include "controls/axis_direction.h"
#include "controls/controller_motion.h"
#endif

DEVILUTION_BEGIN_NAMESPACE

/** Contains the game menu items of the single player menu. */
static TMenuItem sgSingleMenu[] = {
	// clang-format off
	// pszStr,     fnMenu, dwFlags, wMenuParam*
	{ "Settings",  NULL,   GMF_ENABLED, 0, 0 },
	{ "New Game",  NULL,   GMF_ENABLED, 0, 0 },
	// { "Load Game", NULL, GMF_ENABLED, 0, 0 },
	{ "Save Game", NULL,   GMF_ENABLED, 0, 0 },
	{ "Exit Game", NULL,   GMF_ENABLED, 0, 0 },
	// clang-format on
};
/** Contains the game menu items of the multi player menu. */
static TMenuItem sgMultiMenu[] = {
	// clang-format off
	// pszStr,           fnMenu, dwFlags, wMenuParam*
	{ "Settings",        NULL,   GMF_ENABLED, 0, 0 },
	{ "New Game",        NULL,   GMF_ENABLED, 0, 0 },
	{ "Open Chat",       NULL,   GMF_ENABLED, 0, 0 },
	{ "Restart In Town", NULL,   GMF_ENABLED, 0, 0 },
	{ "Exit Game",       NULL,   GMF_ENABLED, 0, 0 },
	// clang-format on
};
/** Contains the menu items of the settings menu. */
static TMenuItem sgSettingsMenu[] = {
	// clang-format off
	// pszStr,          fnMenu,                 dwFlags, wMenuParam*
#ifdef NOSOUND
	{ "Music Disabled", NULL, 0, 0, 0 },
	{ "Sound Disabled", NULL, 0, 0, 0 },
#else
	{ "Music",          NULL, GMF_ENABLED | GMF_SLIDER, 0, 0 },
	{ "Sound",          NULL, GMF_ENABLED | GMF_SLIDER, 0, 0 },
#endif
	{ "Gamma",          NULL, GMF_ENABLED | GMF_SLIDER, 0, 0 },
	{ "Speed",          NULL, GMF_ENABLED | GMF_SLIDER, 0, 0 },
	{ "Previous Menu",  NULL, GMF_ENABLED, 0, 0 },
	// clang-format on
};

/** The number of options in the small-menu. */
static unsigned gnNumSubmenus;
/** Currently selected entry in the small-menu */
static unsigned gnCurrSubmenu;
/** Specifies whether the cursor should be moved to the current small-menu */
static bool gbMoveCursor;

static void gamemenu_update_single()
{
	bool enable;

	// disable saving in case the player died, the player is changing the level, or diablo is dying
	enable = /*pcursicon == CURSOR_HAND &&*/ gbDeathflag == MDM_ALIVE && !myplr._pLvlChanging;
	// TODO: disable saving if there is a live turn in transit? (SNetGetLiveTurnsInTransit)
	gmenu_enable(&sgSingleMenu[2], enable);
}

static void gamemenu_update_multi()
{
	// disable new game in case the player is dying or dead
	gmenu_enable(&sgMultiMenu[1], gbDeathflag == MDM_ALIVE);
	// disable start chat in case of local games
	gmenu_enable(&sgMultiMenu[2], !IsLocalGame);
	// disable restart in town in case the player is not dead
	gmenu_enable(&sgMultiMenu[3], gbDeathflag == MDM_DEAD);
}

static void gamemenu_update_settings()
{
}

#ifndef NOSOUND
static void gamemenu_sound_music_update_slider(/*const char *const *names,*/ TMenuItem* menu_item, int volume)
{
	assert(gbSndInited);
	//if (!gbSndInited)
	//	return;
	//menu_item->dwFlags |= GMF_ENABLED | GMF_SLIDER;
	//menu_item->pszStr = *names;
	static_assert(((VOLUME_MAX - VOLUME_MIN) % 16) == 0, "sfx slider expects a volume range divisible by 16.");
	gmenu_slider_setup(menu_item, VOLUME_MIN, VOLUME_MAX, 16 /*(VOLUME_MAX - VOLUME_MIN) / 100*/, volume);
}

static void gamemenu_get_music()
{
	gamemenu_sound_music_update_slider(/*music_toggle_names,*/ &sgSettingsMenu[0], gnMusicVolume);
}

static void gamemenu_get_sound()
{
	gamemenu_sound_music_update_slider(/*sound_toggle_names,*/ &sgSettingsMenu[1], gnSoundVolume);
}

static void gamemenu_music_volume(int volume)
{
	bool musicOn;

	sound_set_music_volume(volume);
	musicOn = gbMusicOn;
	if (volume == VOLUME_MIN) {
		// assert(!gbMusicOn);
		if (musicOn)
			music_stop();
	} else {
		// assert(gbMusicOn);
		if (!musicOn)
			music_start(AllLevels[currLvl._dLevelNum].dMusic);
	}
	gamemenu_get_music();
	PlaySfx(IS_TITLEMOV);
}

static void gamemenu_music_toggle()
{
	gamemenu_music_volume(gbMusicOn ? VOLUME_MIN : VOLUME_MAX);
}

static void gamemenu_music_change(int param)
{
	int volume;

	volume = gmenu_slider_get(&sgSettingsMenu[0], VOLUME_MIN, VOLUME_MAX);
	static_assert(((VOLUME_MAX - VOLUME_MIN) / 16) * 16 == (VOLUME_MAX - VOLUME_MIN), "gamemenu_music_change lose volume");
	volume += param * ((VOLUME_MAX - VOLUME_MIN) / 16);
	if (volume >= VOLUME_MIN && volume <= VOLUME_MAX)
		gamemenu_music_volume(volume);
}

static void gamemenu_music_set(int param)
{
	static_assert((VOLUME_MAX / SLIDER_PRECISION) * SLIDER_PRECISION == VOLUME_MAX, "gamemenu_music_set lose volume");
	gamemenu_music_volume(param * (VOLUME_MAX / SLIDER_PRECISION));
}

static void gamemenu_music_get(int* param)
{
	*param = (gnMusicVolume - VOLUME_MIN) * SLIDER_PRECISION / (VOLUME_MAX - VOLUME_MIN);
}

static void gamemenu_sound_volume(int volume)
{
	bool soundOn;

	sound_set_sound_volume(volume);
	soundOn = gbSoundOn;
	if (volume == VOLUME_MIN) {
		// assert(!gbSoundOn);
		if (soundOn)
			StopSFX();
	} else {
		; // assert(gbSoundOn);
	}
	gamemenu_get_sound();
	PlaySfx(IS_TITLEMOV);
}

static void gamemenu_sound_toggle()
{
	gamemenu_sound_volume(gbSoundOn ? VOLUME_MIN : VOLUME_MAX);
}

static void gamemenu_sound_change(int param)
{
	int volume;

	volume = gmenu_slider_get(&sgSettingsMenu[1], VOLUME_MIN, VOLUME_MAX);
	static_assert(((VOLUME_MAX - VOLUME_MIN) / 16) * 16 == (VOLUME_MAX - VOLUME_MIN), "gamemenu_sound_change lose volume");
	volume += param * ((VOLUME_MAX - VOLUME_MIN) / 16);
	if (volume >= VOLUME_MIN && volume <= VOLUME_MAX)
		gamemenu_sound_volume(volume);
}

static void gamemenu_sound_set(int param)
{
	static_assert(((VOLUME_MAX - VOLUME_MIN) / SLIDER_PRECISION) * SLIDER_PRECISION == (VOLUME_MAX - VOLUME_MIN), "gamemenu_sound_set lose volume");
	gamemenu_sound_volume(VOLUME_MIN + param * ((VOLUME_MAX - VOLUME_MIN) / SLIDER_PRECISION));
}

static void gamemenu_sound_get(int* param)
{
	*param = (gnSoundVolume - VOLUME_MIN) * SLIDER_PRECISION / (VOLUME_MAX - VOLUME_MIN);
}
#endif
static void gamemenu_get_gamma()
{
	gmenu_slider_setup(&sgSettingsMenu[2], 30, 100, 14 /*(100 - 30) / 5*/, 130 - GetGamma());
}

static void gamemenu_gamma(int gamma)
{
	SetGamma(gamma);
	gamemenu_get_gamma();
	PlaySfx(IS_TITLEMOV);
}

static void gamemenu_gamma_toggle()
{
	int gamma;

	gamma = GetGamma();
	if (gamma == 100)
		gamma = 30;
	else
		gamma = 100;
	gamemenu_gamma(gamma);
}

static void gamemenu_gamma_change(int param)
{
	int gamma;

	gamma = gmenu_slider_get(&sgSettingsMenu[2], 100, 30);
	gamma += (param * (30 - 100)) / 14;
	if (gamma >= 30 && gamma <= 100)
		gamemenu_gamma(gamma);
}

static void gamemenu_gamma_set(int param)
{
	gamemenu_gamma(100 + param * (30 - 100) / SLIDER_PRECISION);
}

static void gamemenu_gamma_get(int* param)
{
	*param = (GetGamma() - 100) * SLIDER_PRECISION / (30 - 100);
}

static void gamemenu_get_speed()
{
	TMenuItem* pItem = &sgSettingsMenu[3];

	// speed can not be changed in multi-player mode if not in the main menu
	if (IsMultiGame && gbRunGame) {
		pItem->dwFlags = 0; // &= ~(GMF_ENABLED | GMF_SLIDER);
		const char* speed = "Speed: Normal";
		if (gnTicksRate >= SPEED_FAST)
			speed = "Speed: Fast";
		if (gnTicksRate >= SPEED_FASTER)
			speed = "Speed: Faster";
		if (gnTicksRate >= SPEED_FASTEST)
			speed = "Speed: Fastest";
		pItem->pszStr = speed;
		return;
	}

	pItem->dwFlags = GMF_ENABLED | GMF_SLIDER; // |= GMF_ENABLED | GMF_SLIDER;

	pItem->pszStr = "Speed";
	gmenu_slider_setup(pItem, SPEED_NORMAL, SPEED_FASTEST, SPEED_FASTEST - SPEED_NORMAL, gnTicksRate);
}

static void gamemenu_speed(int speed)
{
	gnTicksRate = speed;
	gnTickDelay = 1000 / speed;
	setIniInt("Diablo", "Game Speed", speed);
	gamemenu_get_speed();
	PlaySfx(IS_TITLEMOV);
}

static void gamemenu_speed_toggle()
{
	gamemenu_speed(gnTicksRate == SPEED_NORMAL ? SPEED_FASTEST : SPEED_NORMAL);
}

static void gamemenu_speed_change(int param)
{
	int speed;

	speed = gmenu_slider_get(&sgSettingsMenu[3], SPEED_NORMAL, SPEED_FASTEST);
	speed += param;
	if (speed >= SPEED_NORMAL && speed <= SPEED_FASTEST)
		gamemenu_speed(speed);
}

static void gamemenu_speed_set(int param)
{
	gamemenu_speed(SPEED_NORMAL + param * (SPEED_FASTEST - SPEED_NORMAL) / SLIDER_PRECISION);
}

static void gamemenu_speed_get(int* param)
{
	*param = (gnTicksRate - SPEED_NORMAL) * SLIDER_PRECISION / (SPEED_FASTEST - SPEED_NORMAL);
}

/*static void gamemenu_load_game()
{
	WNDPROC saveProc = SetWindowProc(DisableInputWndProc);
	gamemenu_off();
	NewCursor(CURSOR_NONE);
	InitDiabloMsg(EMSG_LOADING);
	// gbRedrawFlags |= REDRAW_DRAW_ALL;
	scrollrt_render_game();
	gbDeathflag = MDM_ALIVE;
	// gbZoomInFlag = false;
	FreeLevelMem();
	LoadGame();
	ClrDiabloMsg();
	PaletteFadeOut();
	InitLevelCursor();
	gbRedrawFlags = REDRAW_RECALC_FLASKS; // | REDRAW_DRAW_ALL;
	scrollrt_render_game();
	LoadPWaterPalette();
	PaletteFadeIn(false);
	interface_msg_pump();
	SetWindowProc(saveProc);
}*/

static void gamemenu_save_game()
{
	WNDPROC saveProc = SetWindowProc(DisableInputWndProc);
	assert(saveProc == GameWndProc);
	gamemenu_off();
	// NewCursor(CURSOR_NONE);
	// InitDiabloMsg(EMSG_SAVING);
	// gbRedrawFlags |= REDRAW_DRAW_ALL;
	scrollrt_render_game();
	SaveGame();
	// ClrDiabloMsg();
	EventPlrMsg("Game saved.");
	// InitLevelCursor();
	// gbRedrawFlags |= REDRAW_DRAW_ALL;
	interface_msg_pump();
	SetWindowProc(GameWndProc); // saveProc);
}

static void gamemenu_open_chat()
{
	gamemenu_off();
	StartPlrMsg();
}

static void gamemenu_restart_town()
{
	NetSendCmd(CMD_RETOWN);
}

static void gamemenu_previous()
{
	gamemenu_on();
}

static void gamemenu_new_game()
{
	gamemenu_off();
	NetSendCmd(CMD_DISCONNECT);
}

static void gamemenu_exit_game()
{
	gamemenu_new_game();
	gbRunGameResult = false;
}

static void event_handler_settings(int eventType, int itemIdx, void* param)
{
	switch (eventType) {
	case GME_SELECT:
		switch (itemIdx) {
#ifndef NOSOUND
/*music*/    case 0: gamemenu_music_toggle(); break;
/*sound*/    case 1: gamemenu_sound_toggle(); break;
#endif
/*gamma*/    case 2: gamemenu_gamma_toggle(); break;
/*speed*/    case 3: gamemenu_speed_toggle(); break;
/*previous*/ case 4: gamemenu_previous();     break;
             default: ASSUME_UNREACHABLE;     break;
		}
		break;
	case GME_SLIDER_CHANGE:
		switch (itemIdx) {
#ifndef NOSOUND
/*music*/    case 0: gamemenu_music_change(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
/*sound*/    case 1: gamemenu_sound_change(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
#endif
/*gamma*/    case 2: gamemenu_gamma_change(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
/*speed*/    case 3: gamemenu_speed_change(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
             default: ASSUME_UNREACHABLE;                                                         break;
		}
		break;
	case GME_SLIDER_SET:
		switch (itemIdx) {
#ifndef NOSOUND
/*music*/    case 0: gamemenu_music_set(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
/*sound*/    case 1: gamemenu_sound_set(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
#endif
/*gamma*/    case 2: gamemenu_gamma_set(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
/*speed*/    case 3: gamemenu_speed_set(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
             default: ASSUME_UNREACHABLE;                                                      break;
		}
		break;
	case GME_GET_VALUE_INT:
		switch (itemIdx) {
#ifndef NOSOUND
/*music*/    case 0: gamemenu_music_get((int*)param); break;
/*sound*/    case 1: gamemenu_sound_get((int*)param); break;
#endif
/*gamma*/    case 2: gamemenu_gamma_get((int*)param); break;
/*speed*/    case 3: gamemenu_speed_get((int*)param); break;
             default: ASSUME_UNREACHABLE;             break;
		}
		break;
	default: ASSUME_UNREACHABLE; break;
	}
}

static void gamemenu_settings()
{
#ifndef NOSOUND
	gamemenu_get_music();
	gamemenu_get_sound();
#endif
	gamemenu_get_gamma();
	gamemenu_get_speed();
	gmenu_init_items(sgSettingsMenu, lengthof(sgSettingsMenu), event_handler_settings, gamemenu_update_settings);
}

static void event_handler_multi(int eventType, int itemIdx, void* param)
{
	// assert(eventType == GME_SELECT);
	switch (itemIdx) {
/*settings*/ case 0: gamemenu_settings();     break;
/*new game*/ case 1: gamemenu_new_game();     break;
/*openchat*/ case 2: gamemenu_open_chat();    break;
/*restart*/  case 3: gamemenu_restart_town(); break;
/*exitgame*/ case 4: gamemenu_exit_game();    break;
             default: ASSUME_UNREACHABLE; break;
	}
}

static void event_handler_single(int eventType, int itemIdx, void* param)
{
	// assert(eventType == GME_SELECT);
	switch (itemIdx) {
/*settings*/ case 0: gamemenu_settings();  break;
/*new game*/ case 1: gamemenu_new_game();  break;
/*loadgame*///case 2: gamemenu_load_game(); break;
/*savegame*/ case 2: gamemenu_save_game(); break;
/*exitgame*/ case 3: gamemenu_exit_game(); break;
             default: ASSUME_UNREACHABLE;  break;
	}
}

void gamemenu_init()
{
	InitGMenu();
}

void gamemenu_free()
{
	FreeGMenu();
}

/* Initalize the settings-menu in the main menu */
void gamemenu_main_on()
{
	gamemenu_init();
	gnNumSubmenus = 0;
	gamemenu_settings();
}

/* close the (settings-)menu in the main menu */
void gamemenu_main_off()
{
	gmenu_init_items(NULL, 0, NULL, NULL);
	gamemenu_free();
}

bool gamemenu_is_active()
{
	return gpCurrentMenu != NULL;
}

bool gamemenu_in_settings()
{
	return gpCurrentMenu == sgSettingsMenu;
}

static void gamemenu_large()
{
	gnNumSubmenus = 0;
	if (IsMultiGame) {
		gmenu_init_items(sgMultiMenu, lengthof(sgMultiMenu), event_handler_multi, gamemenu_update_multi);
	} else {
		gmenu_init_items(sgSingleMenu, lengthof(sgSingleMenu), event_handler_single, gamemenu_update_single);
	}
}

/* Open the menu in the game */
void gamemenu_on()
{
	if (gbDeathflag == MDM_ALIVE) {
		gnNumSubmenus = IsLocalGame ? NUM_GMMS - 2 : NUM_GMMS;
		gpCurrentMenu = (TMenuItem*)-1;
		gnCurrSubmenu = GMM_INVENTORY;
	} else {
		gamemenu_large();
	}
	// pause game
	diablo_pause_game(true);
	// stop repeating the action
	// if (gbRunGame) {
		gbActionBtnDown = 0;
	// }
}

void gamemenu_off()
{
	gmenu_init_items(NULL, 0, NULL, NULL);
	// resume game
	diablo_pause_game(false);
}

#define SMALLMENU_OFFSETX (FOCUS_MINI + 10)
#define SMALLMENU_OFFSETY 10
#define SMALLMENU_LINE_HEIGHT 26
#define SMALLMENU_WIDTH (130 + 2 * SMALLMENU_OFFSETX + 10 * 2)
#define SMALLMENU_HEIGHT (SMALLMENU_LINE_HEIGHT * gnNumSubmenus + 2 * SMALLMENU_OFFSETY)
#define SMALLMENU_X SCREEN_CENTERX(SMALLMENU_WIDTH)
#define SMALLMENU_Y SCREEN_CENTERY(SMALLMENU_HEIGHT)
void gamemenu_draw()
{
	int x, y, flags;
	int i;
	BYTE col;
	const char* label;
	if (gnNumSubmenus == 0) {
		gmenu_draw();
		return;
	}

	y = SMALLMENU_Y;
	x = SMALLMENU_X;
	DrawColorTextBox(x, y, SMALLMENU_WIDTH, SMALLMENU_HEIGHT, COL_WHITE);

	x += SMALLMENU_OFFSETX;
	y += SMALLMENU_OFFSETY;
	for (i = gnNumSubmenus - 1; i >= 0; i--) {
		switch (i) {
		case GMM_EXITGAME:  label = "exit game";  break;
		case GMM_MAINMENU:  label = "options";    break;
		case GMM_QLOG:      label = "quests";     break;
		case GMM_CHARINFO:  label = "profile";    break;
		case GMM_INVENTORY: label = "inventory";  break;
		case GMM_SKILLLIST: label = "skill list"; break;
		case GMM_SPELLBOOK: label = "skill book"; break;
		case GMM_AUTOMAP:   label = "automap";    break;
		case GMM_SENDMSG:   label = "open chat";  break;
		case GMM_TEAMBOOK:  label = "teams";      break;
		default: ASSUME_UNREACHABLE;              break;
		}
		col = COL_GOLD;
		if (POS_IN_RECT(MousePos.x, MousePos.y, x - SCREEN_X, y - SCREEN_Y, SMALLMENU_WIDTH, SMALLMENU_LINE_HEIGHT)) {
			col = COL_GOLD + 1 + 2;
		}
		y += SMALLMENU_LINE_HEIGHT;
		flags = AFF_HCENTER | AFF_BIG | (col << AFF_COLOR_SHL);
		PrintString(flags, label, x, y - (BIG_FONT_HEIGHT - 2 + SMALLMENU_LINE_HEIGHT) / 2, SMALLMENU_WIDTH - 2 * SMALLMENU_OFFSETX, 0);
		if ((unsigned)i == gnCurrSubmenu) {
			DrawSmallPentSpn(x - FOCUS_MINI, x + SMALLMENU_WIDTH - 2 * SMALLMENU_OFFSETX, y - (SMALLMENU_LINE_HEIGHT - FOCUS_MINI) / 2);
			if (gbMoveCursor) {
				gbMoveCursor = false;
				SetCursorPos(x - SCREEN_X + (SMALLMENU_WIDTH - 2 * SMALLMENU_OFFSETX) / 2, y - SCREEN_Y - SMALLMENU_LINE_HEIGHT / 2);
			}
		}
	}
}

static void gamemenu_up_down(bool isDown)
{
	// assert(gamemenu_is_active());
	// assert(gnNumSubmenus != 0);
	unsigned n;
	n = gnCurrSubmenu + (isDown ? gnNumSubmenus - 1 : 1);
	n %= gnNumSubmenus;
	// if (n != gnCurrSubmenu) {
		gnCurrSubmenu = n;
		// PlaySfx(IS_TITLEMOV);
		gbMoveCursor = true;
	// }
}

void gamemenu_enter(int submenu)
{
	if (stextflag != STORE_NONE)
		return;

	switch (submenu) {
	case GMM_EXITGAME:
		gamemenu_exit_game();
		return;
	case GMM_MAINMENU:
		gamemenu_large();
		return;
	case GMM_QLOG:
		gbSkillListFlag = false;
		if (ToggleWindow(WND_QUEST))
			StartQuestlog();
		break;
	case GMM_CHARINFO:
		gbSkillListFlag = false;
		gbLvlUp = false;
		if (ToggleWindow(WND_CHAR)) {
#if HAS_GAMECTRL || HAS_JOYSTICK || HAS_KBCTRL || HAS_DPAD
			if (sgbControllerActive)
				FocusOnCharInfo();
#endif
		}
		break;
	case GMM_INVENTORY:
		gbSkillListFlag = false;
		gbInvflag = ToggleWindow(WND_INV);
#if HAS_GAMECTRL || HAS_JOYSTICK || HAS_KBCTRL || HAS_DPAD
		if (gbInvflag && sgbControllerActive)
			FocusOnInventory();
#endif
		break;
	case GMM_SKILLLIST:
		HandleSkillBtn(false);
		break;
	case GMM_SPELLBOOK:
		gbSkillListFlag = false;
		ToggleWindow(WND_BOOK);
		break;
	case GMM_AUTOMAP:
		ToggleAutomap();
		return;
	case GMM_SENDMSG:
		if (gbTalkflag)
			StopPlrMsg();
		else
			StartPlrMsg();
		break;
	case GMM_TEAMBOOK:
		gbSkillListFlag = false;
		ToggleWindow(WND_TEAM);
		break;
	default:
		ASSUME_UNREACHABLE
		break;
	}
	gamemenu_off();
}

static void gamemenu_left_right(bool isRight)
{
	if (gnCurrSubmenu == GMM_AUTOMAP) {
		if (isRight) {
			AutomapZoomIn();
		} else {
			AutomapZoomOut();
		}
		return;
	}
	if (isRight) {
		gamemenu_enter(gnCurrSubmenu);
	} else {
		gamemenu_off();
	}
}

static void gamemenu_left_mouse_down()
{
	int px = SMALLMENU_X - SCREEN_X + SMALLMENU_OFFSETX;
	int py = SMALLMENU_Y - SCREEN_Y + SMALLMENU_OFFSETY;
	int sx = MousePos.x - px;
	int sy = MousePos.y - py;
	if (sx < 0 || sx >= SMALLMENU_WIDTH - SMALLMENU_OFFSETX) {
		return;
	}
	if (sy < 0) {
		return;
	}
	unsigned y = ((unsigned)sy) / SMALLMENU_LINE_HEIGHT;
	if (y < gnNumSubmenus) {
		y = gnNumSubmenus - y;
		y--;
		gnCurrSubmenu = y;
		gamemenu_enter(y);
	}
}

void gamemenu_on_mouse_move()
{
	if (gnNumSubmenus == 0) {
		gmenu_on_mouse_move();
	}
}

void gamemenu_presskey(int vkey)
{
	if (gnNumSubmenus == 0) {
		gmenu_presskey(vkey);
		return;
	}
	switch (vkey) {
	case DVL_VK_LBUTTON:
		gamemenu_left_mouse_down();
		break;
	case DVL_VK_RETURN:
		gamemenu_enter(gnCurrSubmenu);
		break;
	case DVL_VK_XBUTTON1:
	case DVL_VK_ESCAPE:
	case DVL_VK_SPACE:
		gamemenu_off();
		break;
	case DVL_VK_LEFT:
		gamemenu_left_right(false);
		break;
	case DVL_VK_RIGHT:
		gamemenu_left_right(true);
		break;
	case DVL_VK_UP:
		gamemenu_up_down(false);
		break;
	case DVL_VK_DOWN:
		gamemenu_up_down(true);
		break;
	}
}
#if HAS_GAMECTRL || HAS_JOYSTICK || HAS_KBCTRL || HAS_DPAD
void gamemenu_checkmove()
{
	// assert(gamemenu_is_active());
	const int move_dir = axisDirRepeater.Get(GetLeftStickOrDpadDirection(true));
	if (move_dir == DIR_NONE) return;
	if (move_dir != DIR_W && move_dir != DIR_E)
		gamemenu_presskey((move_dir > DIR_W && move_dir < DIR_E) ? DVL_VK_UP : DVL_VK_DOWN);
	if (move_dir != DIR_S && move_dir != DIR_N)
		gamemenu_presskey((move_dir > DIR_S && move_dir < DIR_N) ? DVL_VK_LEFT : DVL_VK_RIGHT);
}
#endif

void gamemenu_left_mouse(bool isDown)
{
	if (gnNumSubmenus == 0) {
		gmenu_left_mouse(isDown);
	}
}

void gamemenu_update()
{
	if (gnNumSubmenus == 0) {
		gmenu_update();
	}
}

DEVILUTION_END_NAMESPACE
