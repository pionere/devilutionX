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
/** The index of currently active menu item. */
static int gnActiveItem;
/** The index of the active entry in the dropdown. */
static int gnSelectedDropdownItem;
/** The index of the first visible menu item. */
static int guListOffset;
/** The number of visible menu items. */
static int guListViewportSize;

void FreeGMenu()
{
	MemFreeDbg(gpLogoCel);
	MemFreeDbg(gpOptionCel);
}

void InitGMenu()
{
	// gpCurrentMenu = NULL;
	// gmEventHandler = NULL;
	// guSelectedItem = 0;
	// guSelectedItemMax = 0;
	// guListOffset = 0;
	// guListViewportSize = 0;
	// gnSelectedDropdownItem = -1;
	// gnActiveItem = -1;
	// _gbMouseNavigation = false;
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

	if (gnSelectedDropdownItem >= 0) {
		if (abs(dn) > 1)
			dn = dn < 0 ? -GAMEMENU_DROPDOWN_ENTRIES : GAMEMENU_DROPDOWN_ENTRIES;
		n = gnSelectedDropdownItem;
		n += dn;
		// move to the new position
		if (n < 0)
			n = 0;
		if (n >= NUM_ACTS)
			n = NUM_ACTS - 1;
		gnSelectedDropdownItem = n;
		return;
	}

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
	// scroll into view
	if (n < guListOffset) {
		guListOffset = n;
	} else if (n >= guListOffset + guListViewportSize) {
		guListOffset = n - (guListViewportSize - 1);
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
	TMenuItem* pItem = &gpCurrentMenu[guSelectedItem];

	if (pItem->dwFlags & GMF_ENABLED) {
		if (gnSelectedDropdownItem >= 0) {
			gmEventHandler(GME_SET_VALUE, gnActiveItem, (void*)(uintptr_t)(gnSelectedDropdownItem));
			gnActiveItem = -1;
			gnSelectedDropdownItem = -1;
		} else if (pItem->dwFlags & (GMF_DROPDOWN | GMF_BINDING)) {
			gnActiveItem = guSelectedItem;
			if (pItem->dwFlags & GMF_DROPDOWN)
				gmEventHandler(GME_GET_VALUE_INT, guSelectedItem, &gnSelectedDropdownItem);
		} else {
			gmEventHandler(GME_SELECT, guSelectedItem, NULL);
		}
	}
}

static void gmenu_left_right(bool isRight)
{
	TMenuItem* pItem = &gpCurrentMenu[guSelectedItem];

	if (!(pItem->dwFlags & GMF_SLIDER)) {
		if (gnActiveItem >= 0) {
			gnActiveItem = -1;
			gnSelectedDropdownItem = -1;
		} else if (isRight) {
			gmenu_enter();
		} else {
			gamemenu_back();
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
	gnActiveItem = -1;
	gnSelectedDropdownItem = -1;
	guListOffset = 0;
	guListViewportSize = std::min(GAMEMENU_MAXENTRIES, nItems);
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
	if (pItem->dwFlags & (GMF_SLIDER | GMF_BINDING | GMF_DROPDOWN))
		return SLIDER_ROW_WIDTH;
	return GetHugeStringWidth(pItem->pszStr);
}

static int current_dropdown_item()
{
	int i, w;

	i = MousePos.y - SCREEN_MIDY(GAMEMENU_DROPDOWN_ENTRIES * BIG_FONT_HEIGHT);
	if (i < 0) {
		return -1;
	}
	i /= BIG_FONT_HEIGHT;
	w = GAMEMENU_DROPDOWN_ENTRY_WIDTH / 2u;
	if (i < 0 || i >= GAMEMENU_DROPDOWN_ENTRIES || abs(MousePos.x - (int)(SCREEN_WIDTH / 2u)) > w)
		return -1;

	w = gnSelectedDropdownItem - GAMEMENU_DROPDOWN_ENTRIES / 2;
	if (w < 0)
		w = 0;
	if (w > NUM_ACTS - GAMEMENU_DROPDOWN_ENTRIES)
		w = NUM_ACTS - GAMEMENU_DROPDOWN_ENTRIES;
	return i + w;
}

static TMenuItem* current_menu_item(bool activate)
{
	int i, w;
	TMenuItem* pItem;

	i = MousePos.y - GAMEMENU_TOP;
	if (i < 0) {
		return NULL;
	}
	bool medium = gpCurrentMenu != NULL && (gpCurrentMenu[0].dwFlags & (GMF_BINDING | GMF_DROPDOWN)) != 0;
	i /= medium ? BIG_FONT_HEIGHT : HUGE_FONT_HEIGHT;
	if (i > guSelectedItemMax) {
		return NULL;
	}
	i += guListOffset;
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

static void gmenu_draw_large_menu_item(int i, int y, const TMenuItem* hItem, const TMenuItem* sItem)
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

static void gmenu_draw_medium_menu_item(int i, int y, const TMenuItem* hItem, const TMenuItem* sItem)
{
	TMenuItem* pItem = &gpCurrentMenu[i];
	unsigned w, x;

	w = SLIDER_ROW_WIDTH; // gmenu_get_lfont(pItem);
	x = SCREEN_CENTERX(w);
	y -= (BIG_FONT_HEIGHT - 4);
	PrintString(AFT_BIG | AFF_LEFT | (pItem == hItem ? UIS_GOLD : UIS_LIGHT), pItem->pszStr, x, y, 0, 0);
	if (pItem == sItem)
		DrawSmallPentSpn(x - (FOCUS_MINI + 6), x + w + 6 - 1 - FOCUS_MINI_OFFSET, y + ((BIG_FONT_HEIGHT - 4) + FOCUS_MINI) / 2);
	const char* txt;
	gmEventHandler(GME_GET_VALUE_STRPTR, i, (void*)&txt);
	if (txt != NULL)
		PrintString(AFT_BIG | AFF_RIGHT | (i == gnActiveItem ? UIS_SILVER : (pItem == hItem ? UIS_GOLD : UIS_LIGHT)), txt, x, y, w, 0);
}

void gmenu_draw()
{
	int nCel, listEnd, i, y;

#ifdef HELLFIRE
	// nCel = GetAnimationFrame(32, 16);
	nCel = ((SDL_GetTicks() / 32) % 16) + 1;
#else
	nCel = 1;
#endif
	y = SCREEN_Y + GAMEMENU_TOP;
	CelDraw(SCREEN_CENTERX(LOGO_WIDTH), y - GAMEMENU_HEADER_OFF, gpLogoCel, nCel);
	bool medium = gpCurrentMenu != NULL && (gpCurrentMenu[0].dwFlags & (GMF_BINDING | GMF_DROPDOWN)) != 0;
	const TMenuItem* sItem = gnSelectedDropdownItem < 0 ? &gpCurrentMenu[guSelectedItem] : NULL;
	const TMenuItem* hItem = gnSelectedDropdownItem < 0 ? current_menu_item(false) : NULL;
	listEnd = guListOffset + guListViewportSize;
	for (i = guListOffset; i < listEnd; i++) {
		if (!medium) {
			y += HUGE_FONT_HEIGHT;
			gmenu_draw_large_menu_item(i, y, hItem, sItem);
		} else {
			y += BIG_FONT_HEIGHT;
			gmenu_draw_medium_menu_item(i, y, hItem, sItem);
		}
	}

	if (gnSelectedDropdownItem >= 0) {
		int startIdx = gnSelectedDropdownItem - GAMEMENU_DROPDOWN_ENTRIES / 2;
		int value;
		int x = SCREEN_CENTERX(GAMEMENU_DROPDOWN_ENTRY_WIDTH);
		y = SCREEN_CENTERY(GAMEMENU_DROPDOWN_ENTRIES * BIG_FONT_HEIGHT);
		int py = y + (GAMEMENU_DROPDOWN_ENTRIES / 2) * BIG_FONT_HEIGHT;
		if (startIdx < 0) {
			py -= (0 - startIdx) * BIG_FONT_HEIGHT;
			startIdx = 0;
		}
		int endIdx = startIdx + GAMEMENU_DROPDOWN_ENTRIES;
		if (endIdx > NUM_ACTS) {
			py += (endIdx - NUM_ACTS) * BIG_FONT_HEIGHT;
			startIdx = NUM_ACTS - GAMEMENU_DROPDOWN_ENTRIES;
		}
		DrawColorTextBox(x - (FOCUS_MINI + 4 + 3 - FOCUS_MINI_OFFSET + BOXBORDER_WIDTH), y - BOXBORDER_WIDTH, GAMEMENU_DROPDOWN_WIDTH, GAMEMENU_DROPDOWN_HEIGHT, COL_GOLD);
		DrawSmallPentSpn(x - (FOCUS_MINI + 4), x + GAMEMENU_DROPDOWN_ENTRY_WIDTH + 4 - 1 - FOCUS_MINI_OFFSET, py + ((BIG_FONT_HEIGHT - 4) + FOCUS_MINI) / 2);

		int mi = current_dropdown_item();
		gmEventHandler(GME_GET_VALUE_INT, gnActiveItem, &value);
		for (i = startIdx; i < startIdx + GAMEMENU_DROPDOWN_ENTRIES; i++) {
			const char* txt;
			gmEventHandler(GME_GET_OPTION_STRPTR, i, (void*)&txt);
			assert(txt != NULL);
			PrintString(AFT_BIG | AFF_HCENTER | (i == value ? UIS_SILVER : (i == mi ? UIS_GOLD : UIS_LIGHT)), txt, x, y, GAMEMENU_DROPDOWN_ENTRY_WIDTH, 0);
			y += BIG_FONT_HEIGHT;
		}
	}
}

static void gmenu_escape()
{
	if (gnActiveItem >= 0) {
		gnActiveItem = -1;
		gnSelectedDropdownItem = -1;
	} else {
		gamemenu_back(); // TODO: add gmCloseFunc?
	}
}

void gmenu_presskey(int vkey)
{
	// assert(gpCurrentMenu != NULL);
	if (gnActiveItem >= 0 && (gpCurrentMenu[gnActiveItem].dwFlags & GMF_BINDING)) {
		gmEventHandler(GME_SET_VALUE, gnActiveItem, (void*)(uintptr_t)(vkey));
		gnActiveItem = -1;
		return;
	}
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
		gmenu_escape();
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
	if (gnSelectedDropdownItem >= 0) {
		int i = current_dropdown_item();
		if (i >= 0)
			gmEventHandler(GME_SET_VALUE, gnActiveItem, (void*)(uintptr_t)(i));
		gnActiveItem = -1;
		gnSelectedDropdownItem = -1;
		return;
	}
	pItem = current_menu_item(true);
	if (pItem != NULL) {
		if (pItem->dwFlags & GMF_SLIDER) {
			gmenu_mouse_slider();
		} else if (pItem->dwFlags & (GMF_DROPDOWN | GMF_BINDING)) {
			gnActiveItem = guSelectedItem;
			if (pItem->dwFlags & GMF_DROPDOWN)
				gmEventHandler(GME_GET_VALUE_INT, guSelectedItem, &gnSelectedDropdownItem);
		} else {
			gmEventHandler(GME_SELECT, guSelectedItem, NULL);
		}
	}
}

DEVILUTION_END_NAMESPACE
