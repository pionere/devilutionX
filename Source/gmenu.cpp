/**
 * @file gmenu.cpp
 *
 * Implementation of the in-game navigation and interaction.
 */
#include "all.h"
#include "gmenu.h"
#include "engine/render/cel_render.h"
#include "engine/render/text_render.h"
#if HAS_GAMECTRL || HAS_JOYSTICK || HAS_KBCTRL || HAS_DPAD
#include "plrctrls.h"
#endif

DEVILUTION_BEGIN_NAMESPACE

/** Logo CEL above the menu */
static CelImageBuf* gpLogoCel;
/** Slider button CEL */
static CelImageBuf* gpOptionCel;
/** Speficifies whether the mouse is pressed while navigating the menu. */
static bool _gbMouseNavigation;
/** The array of the current menu items. */
TMenuItem* gpCurrentMenu;
/** The index of the last item in the menu item array. */
static int guSelectedItemMax;
/** The event handler function to callback for the menu items. */
static void (*gmEventHandler)(int, int, void*);
/** The index of currently selected menu item. */
static int guSelectedItem;

void FreeGMenu()
{
	MemFreeDbg(gpLogoCel);
	MemFreeDbg(gpOptionCel);
}

void InitGMenu()
{
	gpCurrentMenu = NULL;
	gmEventHandler = NULL;
	guSelectedItem = 0;
	guSelectedItemMax = 0;
	_gbMouseNavigation = false;
	assert(gpLogoCel == NULL);
	gpLogoCel = CelLoadImage(LOGO_DATA, LOGO_WIDTH);
	assert(gpOptionCel == NULL);
	gpOptionCel = CelLoadImage("Data\\option.CEL", SLIDER_BUTTON_WIDTH);
}

static void gmenu_up_down(int dn)
{
	int n;

	// assert(gpCurrentMenu != NULL);

	_gbMouseNavigation = false;
	n = guSelectedItem;
	// move to the new position
	n += dn;
	if (n < 0)
		n = 0;
	if (n > guSelectedItemMax)
		n = guSelectedItemMax;
	// skip disabled entries
	dn = dn < 0 ? -1 : 1;
	while (!(gpCurrentMenu[n].dwFlags & GMF_ENABLED)) {
		n += dn;
		if (n < 0) {
			dn = -dn;
			n = 0;
		} else if (n > guSelectedItemMax) {
			dn = -dn;
			n = guSelectedItemMax;
		}
	}
	/*do {
		n += dn;
		n %= (guSelectedItemMax + 1);
	} while (!(gpCurrentMenu[n].dwFlags & GMF_ENABLED));*/
	/*if (n != guSelectedItem) */{
		guSelectedItem = n;
		PlaySfx(IS_TITLEMOV);
	}
}

static void gmenu_enter()
{
	if (gpCurrentMenu[guSelectedItem].dwFlags & GMF_ENABLED) {
		gmEventHandler(GME_SELECT, guSelectedItem, NULL);
	}
}

static void gmenu_left_right(bool isRight)
{
	TMenuItem* pItem = &gpCurrentMenu[guSelectedItem];

	if (!(pItem->dwFlags & GMF_SLIDER)) {
		if (isRight) {
			gmenu_enter();
		} else {
			gamemenu_off();
		}
		return;
	}
	if (!(pItem->dwFlags & GMF_ENABLED)) {
		return;
	}
	gmEventHandler(GME_CHANGE_VALUE, guSelectedItem, (void*)(uintptr_t)(isRight ? 1 : -1));
}

void gmenu_init_items(TMenuItem* pItem, int nItems, void (*gmEvtHandler)(int, int, void*))
{
	_gbMouseNavigation = false;
	gpCurrentMenu = pItem;
	guSelectedItemMax = nItems - 1;
	guSelectedItem = 0;
	gmEventHandler = gmEvtHandler;
	// play select sfx only in-game
	if (gbRunGame)
		PlaySfx(IS_TITLEMOV);
}

static void gmenu_draw_rectangle(int x, int y, int width, int height)
{
	int i;
	BYTE* dst;

	dst = &gpBuffer[BUFFERXY(x, y)];
	for (i = height; i != 0; i--) {
		memset(dst, PAL16_YELLOW + 13, width);
		dst -= BUFFER_WIDTH;
	}
}

static int gmenu_get_lfont(TMenuItem* pItem)
{
	if (pItem->dwFlags & GMF_SLIDER)
		return SLIDER_ROW_WIDTH;
	return GetHugeStringWidth(pItem->pszStr);
}

static TMenuItem* current_menu_item(bool activate)
{
	int i, w;
	TMenuItem* pItem;

	i = MousePos.y - GAMEMENU_TOP;
	if (i < 0) {
		return NULL;
	}
	i /= HUGE_FONT_HEIGHT;
	if (i > guSelectedItemMax) {
		return NULL;
	}
	pItem = &gpCurrentMenu[i];
	if (!(pItem->dwFlags & GMF_ENABLED)) {
		return NULL;
	}
	w = gmenu_get_lfont(pItem) / 2u;
	if (abs(MousePos.x - (int)(SCREEN_WIDTH / 2u)) > w)
		return NULL;

	if (activate)
		guSelectedItem = i;
	return pItem;
}

static void gmenu_draw_menu_item(int i, int y, const TMenuItem* hItem, const TMenuItem* sItem)
{
	TMenuItem* pItem = &gpCurrentMenu[i];
	unsigned w, x, pos;

	w = gmenu_get_lfont(pItem);
	x = SCREEN_CENTERX(w);
	PrintHugeString(x, y, pItem->pszStr, COL_GOLD + ((pItem->dwFlags & GMF_ENABLED) ? (pItem == hItem ? 2 : 0) : MAXDARKNESS));
	if (pItem == sItem)
		DrawHugePentSpn(x - (FOCUS_HUGE + 6), x + 4 + w, y + 1);
	if (pItem->dwFlags & GMF_SLIDER) {
		x += SLIDER_OFFSET;
		DrawColorTextBox(x, y - 10 - 32 + 1, SLIDER_BOX_WIDTH, 32, COL_GOLD);
		x += SLIDER_BORDER;

		gmEventHandler(GME_GET_VALUE_INT, i, (void*)&pos);
		pos *= SLIDER_INNER_WIDTH / SLIDER_PRECISION;

		gmenu_draw_rectangle(x, y - 10 - SLIDER_BORDER, pos + SLIDER_BUTTON_WIDTH / 2, SLIDER_BOX_HEIGHT - 2 * SLIDER_BORDER);
		CelDraw(x + pos, y - 10 - SLIDER_BORDER, gpOptionCel, 1);
	}
}

void gmenu_draw()
{
	int nCel, i, y;

#ifdef HELLFIRE
	// nCel = GetAnimationFrame(32, 16);
	nCel = ((SDL_GetTicks() / 32) % 16) + 1;
#else
	nCel = 1;
#endif
	y = SCREEN_Y + GAMEMENU_TOP;
	CelDraw(SCREEN_CENTERX(LOGO_WIDTH), y - GAMEMENU_HEADER_OFF, gpLogoCel, nCel);
	const TMenuItem* sItem = &gpCurrentMenu[guSelectedItem];
	const TMenuItem* hItem = current_menu_item(false);
	for (i = 0; i <= guSelectedItemMax; i++) {
		y += HUGE_FONT_HEIGHT;
		gmenu_draw_menu_item(i, y, hItem, sItem);
	}
}

void gmenu_presskey(int vkey)
{
	// assert(gpCurrentMenu != NULL);
	switch (vkey) {
	case DVL_VK_LBUTTON:
		gmenu_left_mouse(true);
		break;
	case DVL_VK_RETURN:
		gmenu_enter();
		break;
	case DVL_VK_XBUTTON1:
	case DVL_VK_ESCAPE:
	case DVL_VK_SPACE:
		gamemenu_off(); // TODO: add gmCloseFunc?
		break;
	case DVL_VK_LEFT:
		gmenu_left_right(false);
		break;
	case DVL_VK_RIGHT:
		gmenu_left_right(true);
		break;
	case DVL_VK_UP:
		gmenu_up_down(-1);
		break;
	case DVL_VK_DOWN:
		gmenu_up_down(1);
		break;
	case DVL_VK_PRIOR:
		gmenu_up_down(-GAMEMENU_MAXENTRIES);
		break;
	case DVL_VK_NEXT:
		gmenu_up_down(GAMEMENU_MAXENTRIES);
		break;
	}
}

static void gmenu_mouse_slider()
{
	int offset;

	offset = MousePos.x - (SCREEN_MIDX(SLIDER_ROW_WIDTH) + SLIDER_OFFSET + SLIDER_BORDER + SLIDER_BUTTON_WIDTH / 2);
	if (offset < 0) {
		if (offset < -(SLIDER_BUTTON_WIDTH / 2))
			return;
		offset = 0;
	}
	if (offset > SLIDER_INNER_WIDTH) {
		if (offset > SLIDER_INNER_WIDTH + SLIDER_BUTTON_WIDTH / 2)
			return;
		offset = SLIDER_INNER_WIDTH;
	}
	_gbMouseNavigation = true;
	static_assert((SLIDER_PRECISION / SLIDER_INNER_WIDTH) * SLIDER_INNER_WIDTH == SLIDER_PRECISION, "gmenu_mouse_slider lose slider offset");
	gmEventHandler(GME_SET_VALUE, guSelectedItem, (void*)(uintptr_t)(offset * (SLIDER_PRECISION / SLIDER_INNER_WIDTH)));
}

void gmenu_on_mouse_move()
{
	if (_gbMouseNavigation) {
		gmenu_mouse_slider();
		// return TRUE;
	}
	// return FALSE;
}

void gmenu_left_mouse(bool isDown)
{
	TMenuItem* pItem;

	// assert(gpCurrentMenu != NULL);
	if (!isDown) {
		//if (_gbMouseNavigation) {
			_gbMouseNavigation = false;
		//}
		return;
	}
#if HAS_GAMECTRL || HAS_JOYSTICK || HAS_KBCTRL || HAS_DPAD
	if (sgbControllerActive) {
		gmenu_enter();
		return;
	}
#endif
	pItem = current_menu_item(true);
	if (pItem != NULL) {
		if (pItem->dwFlags & GMF_SLIDER) {
			gmenu_mouse_slider();
		} else {
			gmEventHandler(GME_SELECT, guSelectedItem, NULL);
		}
	}
}

DEVILUTION_END_NAMESPACE
