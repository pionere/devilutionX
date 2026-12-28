/**
 * @file gameui.h
 *
 * Constants and values which might depend on the logical size of the screen.
 */
#ifndef __GAMEUI_H__
#define __GAMEUI_H__

DEVILUTION_BEGIN_NAMESPACE

#ifdef __cplusplus
extern "C" {
#endif

//////////////////////////////////////////////////
// COMMON UI
//////////////////////////////////////////////////

#define FOCUS_MINI   12
#define FOCUS_SMALL  20
#define FOCUS_MEDIUM 30
#define FOCUS_BIG    42
#define FOCUS_HUGE   48

#define SMALL_FONT_HEIGHT 11
#define BIG_FONT_HEIGHT   22
#define HUGE_FONT_HEIGHT  46

#define BOXBORDER_WIDTH   2
#define BOXTEMPLATE_WIDTH 256
#define BORDERBMP_WIDTH   (BOXBORDER_WIDTH + BOXTEMPLATE_WIDTH + BOXBORDER_WIDTH)
#define BORDERBMP_HEIGHT  BORDERBMP_WIDTH

//////////////////////////////////////////////////
// IN-GAME UI
//////////////////////////////////////////////////

#define TILE_WIDTH     (64 * ASSET_MPL)
#define TILE_HEIGHT    (32 * ASSET_MPL)

#define BORDER_LEFT    TILE_WIDTH
// maximum of
//  1. min(height of a player, CEL_BLOCK_HEIGHT) + 1 (outline)  = (~80 * ASSET_MPL, 32) + 1  = 33 -- cl2_render
//  2. min(height of a monster, CEL_BLOCK_HEIGHT) + 1 (outline) = (160 * ASSET_MPL, 32) + 1  = 33 -- cl2_render
//  3. min(height of a towner, CEL_BLOCK_HEIGHT) + 1 (outline)  = (160 * ASSET_MPL, 32) + 1  = 33 -- cel_render
//  4. min(height of a missile, CEL_BLOCK_HEIGHT)               = (~100 * ASSET_MPL, 32)     = 32 -- cl2_render
//  5. min(height of a object, CEL_BLOCK_HEIGHT) + 1 (outline)  = (~110 * ASSET_MPL, 32) + 1 = 33 -- cel_render
//  6. min(height of a item, CEL_BLOCK_HEIGHT) + 1 (outline)    = (160 * ASSET_MPL, 32) + 1  = 32 -- cel_render
//  7. min(height of a special tile, CEL_BLOCK_HEIGHT)          = (224 * ASSET_MPL, 32)      = 32 -- cel_render
//  7. (MAP_SCALE_MAX * TILE_HEIGHT) / 128 / 2 = 128 * 32 * ASSET_MPL / 128 / 2 = 16 * ASSET_MPL  -- automap_render
//  8. TILE_HEIGHT = (32 * ASSET_MPL)                                                             -- scrollrt
//  9. BAR_HEIGHT = 22 * ASSET_MPL
#define BORDER_TOP     (ASSET_MPL == 1 ? 36 : (32 * ASSET_MPL))
#define BORDER_BOTTOM  (ASSET_MPL == 1 ? 36 : (32 * ASSET_MPL))

#define SCREEN_X       BORDER_LEFT
#define SCREEN_Y       BORDER_TOP

#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH   dvl::screenWidth
#define BUFFER_WIDTH   dvl::gnBufferWidth
#else
#define BUFFER_WIDTH   (BORDER_LEFT + SCREEN_WIDTH + BORDER_LEFT)
#endif
#ifndef SCREEN_HEIGHT
#define SCREEN_HEIGHT  dvl::screenHeight
#endif

#define BUFFER_HEIGHT (BORDER_TOP + SCREEN_HEIGHT + BORDER_BOTTOM)

#define SCREEN_MIDX(x)    ((SCREEN_WIDTH - (x)) >> 1)
#define SCREEN_MIDY(y)    ((SCREEN_HEIGHT - (y)) >> 1)
#define SCREEN_CENTERX(x) (SCREEN_X + SCREEN_MIDX(x))
#define SCREEN_CENTERY(y) (SCREEN_Y + SCREEN_MIDY(y))

#define PANEL_WIDTH      640
#define PANEL_HEIGHT     480
#define PANEL_LEFT       ((int)((unsigned)SCREEN_WIDTH / 2 - PANEL_WIDTH / 2))
#define PANEL_RIGHT      ((int)((unsigned)SCREEN_WIDTH / 2 + PANEL_WIDTH / 2))
#define PANEL_TOP        ((int)((unsigned)SCREEN_HEIGHT / 2 - PANEL_HEIGHT / 2))
#define PANEL_X          (SCREEN_X + PANEL_LEFT)
#define PANEL_Y          (SCREEN_Y + PANEL_TOP)

#define SPANEL_WIDTH  294
#define SPANEL_HEIGHT 298

#define RIGHT_PANEL   (SCREEN_WIDTH - SPANEL_WIDTH)
#define RIGHT_PANEL_X (SCREEN_X + RIGHT_PANEL)

#define CHRBTN_WIDTH   40
#define CHRBTN_HEIGHT  21
#define CHRBTN_LEFT    132
#define CHRBTN_ALT     85
#define CHRBTN_TOP(x)  (104 + (CHRBTN_HEIGHT + 7) * x)
#if ASSET_MPL == 1
#define SPLICON_WIDTH  37
#define SPLICON_HEIGHT 38
#define SPLICON_OVERX  1
#define SPLICON_OVERY  1
#else
#define SPLICON_WIDTH  56
#define SPLICON_HEIGHT 56
#define SPLICON_OVERX  4
#define SPLICON_OVERY  4
#endif
#define SPLICONLAST    47

#define INV_SLOT_SIZE_PX 28
#define BELT_WIDTH       60
#define BELT_HEIGHT      118
#define BELT_LEFT        PANEL_LEFT
#define BELT_TOP         (SCREEN_HEIGHT - BELT_HEIGHT)

#define LIFE_FLASK_WIDTH   118
#define LIFE_FLASK_X       (PANEL_X + BELT_WIDTH - LIFE_FLASK_WIDTH / 14)
#define MANA_FLASK_WIDTH   93
#define MANA_FLASK_X       (PANEL_X + PANEL_WIDTH - (SPLICON_WIDTH + MANA_FLASK_WIDTH - MANA_FLASK_WIDTH / 20))
#define FLASK_TOTAL_HEIGHT 95
#define FLASK_BULB_HEIGHT  82

#define LVLUP_LEFT   (PANEL_LEFT + 175)
#define LVLUP_OFFSET 24

#define CAMICON_WIDTH  37
#define CAMICON_HEIGHT 38
#define CAMICONLAST    7

#define LTPANEL_WIDTH 591
#define STPANEL_WIDTH 271
#define TPANEL_HEIGHT 303

#define LTPANEL_X SCREEN_CENTERX(LTPANEL_WIDTH)
#define LTPANEL_Y (SCREEN_CENTERY(TPANEL_HEIGHT) - 64)

#define STORE_PNL_X        (SCREEN_CENTERX(0) + 24)
#define STORE_PNL_X_OFFSET 7
#define STORE_PNL_Y_OFFSET 8
#define STORE_LINE_HEIGHT  12
#define STORE_LINES        24

#define BUFFERXY(x, y) ((x) + (y) * BUFFER_WIDTH)
#define SCREENXY(x, y) BUFFERXY((x) + SCREEN_X, (y) + SCREEN_Y)

#define QPNL_LINE_SPACING 24
#define QPNL_BORDER       10
#define QPNL_MAXENTRIES   ((SPANEL_HEIGHT - 2 * QPNL_BORDER) / QPNL_LINE_SPACING)
#define QPNL_LINE_WIDTH   (SPANEL_WIDTH - 2 * QPNL_BORDER)
#define QPNL_TEXT_HEIGHT  12

#define PLRMSG_COUNT        32
#define PLRMSG_PANEL_BORDER 3
#define PLRMSG_TEXT_HEIGHT  12
#define PLRMSG_TEXT_X       (PANEL_X + 10)
#define PLRMSG_TEXT_BOTTOM  (SCREEN_Y + SCREEN_HEIGHT - 140)
#define PLRMSG_TEXT_TOP     (SCREEN_Y + 30)

#define SBOOK_CELWIDTH    37
#define SBOOK_CELHEIGHT   38
// #define SBOOK_PNL_WIDTH (2 * BOXBORDER_WIDTH + 140 + 2 * SBOOK_CELWIDTH)
#define SBOOK_PNL_WIDTH	  SPANEL_WIDTH
#define SBOOK_X_OFFSET    4
#define SBOOK_LINE_HEIGHT 12

#define TBOOK_CELWIDTH    SBOOK_CELWIDTH
#define TBOOK_CELHEIGHT   SBOOK_CELHEIGHT
#define TBOOK_CELBORDER   1
#define TBOOK_TOP_BORDER  1
#define TBOOK_LEFT_BORDER 1
#define TBOOK_LINE_BORDER 10
#define TBOOK_LINE_LENGTH (SPANEL_WIDTH - 2 * TBOOK_LEFT_BORDER - TBOOK_CELBORDER - TBOOK_CELWIDTH - 2 * TBOOK_LINE_BORDER)
#define TBOOK_LINE_TAB    (TBOOK_CELWIDTH + TBOOK_CELBORDER + TBOOK_LINE_BORDER)
#define TBOOK_PAGER_WIDTH 56
#define TBOOK_BTN_WIDTH   60

#define DURICON_WIDTH  32
#define GOLDDROP_WIDTH 261
//#define DOOM_WIDTH   640
//#define DOOM_HEIGHT  352

#ifdef HELLFIRE
#define LOGO_DATA  "Data\\hf_logo3.CEL"
#define LOGO_WIDTH 430
#else
#define LOGO_DATA  "Data\\Diabsmal.CEL"
#define LOGO_WIDTH 296
#endif
#define LOGO_HEIGHT 100

#define BACKGROUND_ART_WIDTH  (640 * ASSET_MPL)
#define BACKGROUND_ART_HEIGHT (480 * ASSET_MPL)
#define BACKGROUND_ART_LEFT   SCREEN_MIDX(BACKGROUND_ART_WIDTH)
#define BACKGROUND_ART_TOP    SCREEN_MIDY(BACKGROUND_ART_HEIGHT)

#define GAMEMENU_ITEM_HEIGHT 45
#define GAMEMENU_HEADER_OFF  14
#define GAMEMENU_HEIGHT      (LOGO_HEIGHT + GAMEMENU_HEADER_OFF + GAMEMENU_ITEM_HEIGHT * 8)
#define GAMEMENU_TOP         (SCREEN_MIDY(GAMEMENU_HEIGHT) + LOGO_HEIGHT + GAMEMENU_HEADER_OFF)

#define SLIDER_ROW_WIDTH    490
#define SLIDER_BOX_WIDTH    287
#define SLIDER_BOX_HEIGHT   32
#define SLIDER_OFFSET       186
#define SLIDER_BORDER       2
#define SLIDER_BUTTON_WIDTH 27
#define SLIDER_INNER_WIDTH  (SLIDER_BOX_WIDTH - SLIDER_BUTTON_WIDTH - 2 * SLIDER_BORDER)

#define ERRORMSG_WIDTH      432

#define SMALL_SCROLL_WIDTH  12
#define SMALL_SCROLL_HEIGHT 12

#define SCROLLBAR_BG_WIDTH       25
#define SCROLLBAR_BG_HEIGHT      100
#define SCROLLBAR_THUMB_WIDTH    18
#define SCROLLBAR_THUMB_HEIGHT   19
#define SCROLLBAR_THUMB_OFFSET_X 3
#define SCROLLBAR_ARROW_WIDTH    25
#define SCROLLBAR_ARROW_HEIGHT   22

#define SMALL_POPUP_WIDTH      280
#define SMALL_POPUP_HEIGHT     144
#define LARGE_POPUP_WIDTH      385
#define LARGE_POPUP_HEIGHT     280
#define LARGE_POPUP_TEXT_WIDTH 346

#define SML_BUTTON_WIDTH  110
#define SML_BUTTON_HEIGHT 28

#define HELP_PANEL_WIDTH  591
#define HELP_PANEL_OFF_Y  20
#define HELP_PANEL_HEIGHT (SCREEN_HEIGHT - 2 * HELP_PANEL_OFF_Y)
#define HELP_PANEL_X      SCREEN_CENTERX(HELP_PANEL_WIDTH)
#define HELP_PANEL_Y      (SCREEN_Y + HELP_PANEL_OFF_Y)
#define HELP_LINE_HEIGHT  12
#define HELP_FOOTER_OFF_Y 3
#define HELP_LINES        ((HELP_PANEL_HEIGHT - (BOXBORDER_WIDTH + 3 * HELP_LINE_HEIGHT + BOXBORDER_WIDTH + HELP_FOOTER_OFF_Y + HELP_LINE_HEIGHT + HELP_FOOTER_OFF_Y)) / HELP_LINE_HEIGHT)
#define HELP_PNL_X_OFFSET 7

#define MINITEXT_LINE_HEIGHT  38
#define MINITEXT_PNL_X_OFFSET 24
#define MINITEXT_PNL_Y_OFFSET 18
#define MINITEXT_PANEL_WIDTH  591
#define MINITEXT_PANEL_HEIGHT (MINITEXT_LINE_HEIGHT * 6 + 2 * MINITEXT_PNL_Y_OFFSET)
#define MINITEXT_PANEL_X      SCREEN_CENTERX(MINITEXT_PANEL_WIDTH)
#define MINITEXT_PANEL_Y      (SCREEN_CENTERY(MINITEXT_PANEL_HEIGHT + BELT_HEIGHT))

#define ITEMDETAILS_LINE_HEIGHT  12
#define ITEMDETAILS_PNL_WIDTH    271
#define ITEMDETAILS_POPUP_OFFSET INV_SLOT_SIZE_PX

#define SKILLDETAILS_LINE_HEIGHT  12
#define SKILLDETAILS_PNL_WIDTH    140
#define SKILLDETAILS_POPUP_OFFSET INV_SLOT_SIZE_PX

//////////////////////////////////////////////////
// DIABLO UI (MENU)
//////////////////////////////////////////////////

#define SMALL_LOGO_WIDTH            390
#define SMALL_LOGO_HEIGHT           154
#define SMALL_LOGO_TOP              (SCREEN_MIDY(PANEL_HEIGHT))
#define SMALL_LOGO_PAGE_CONTENT_TOP (SMALL_LOGO_TOP + (SMALL_LOGO_HEIGHT + 7))

#define BIG_LOGO_WIDTH  550
#define BIG_LOGO_HEIGHT 216
#define BIG_LOGO_TOP    (SCREEN_MIDY(BIG_LOGO_HEIGHT) + 50)

#define MAINMENU_WIDTH       (416 + 2 * FOCUS_HUGE)
#define MAINMENU_ITEM_HEIGHT 43
#ifndef HOSTONLY
#define MAINMENU_HEIGHT      (MAINMENU_ITEM_HEIGHT * 6)
#else
#define MAINMENU_HEIGHT	     (MAINMENU_ITEM_HEIGHT * 5)
#endif /* HOSTONLY */
#define MAINMENU_TOP         (SCREEN_MIDY(SMALL_LOGO_HEIGHT + MAINMENU_HEIGHT) + SMALL_LOGO_HEIGHT)

#define CREDITS_HEIGHT (280 * ASSET_MPL)
#define CREDITS_TOP    (SCREEN_MIDY(CREDITS_HEIGHT))
#define CREDITS_LEFT   (SCREEN_MIDX(620 * ASSET_MPL))
#define CREDITS_LINE_H 22

#define SELCONN_TITLE_TOP     SMALL_LOGO_PAGE_CONTENT_TOP
#define SELCONN_PNL_TOP       (SELCONN_TITLE_TOP + 50)
#define SELCONN_HEADER_HEIGHT 34
#define SELCONN_CONTENT_TOP   (SELCONN_PNL_TOP + SELCONN_HEADER_HEIGHT)
#define SELCONN_LPANEL_LEFT   (SCREEN_MIDX(PANEL_WIDTH - 25 * 2))
#define SELCONN_LPANEL_WIDTH  (228)
#define SELCONN_RPANEL_LEFT   (SCREEN_MIDX(PANEL_WIDTH - 280 * 2))
#define SELCONN_RPANEL_WIDTH  (334)
#define SELCONN_RPANEL_HEIGHT (178)
#define SELCONN_LIST_TOP      (SELCONN_CONTENT_TOP + 11)
#define SELCONN_RBUTTON_TOP   (SELCONN_CONTENT_TOP + SELCONN_RPANEL_HEIGHT + 4)

#define SELHERO_TITLE_TOP      SMALL_LOGO_PAGE_CONTENT_TOP
#define SELHERO_PNL_TOP        (SELHERO_TITLE_TOP + 50)
#define SELHERO_HEROS_WIDTH    (180)
#define SELHERO_HEROS_HEIGHT   (76)
#define SELHERO_HEROS_LEFT     (SCREEN_MIDX(PANEL_WIDTH - 30 * 2))
#define SELHERO_LPANEL_HEIGHT  (161)
#define SELHERO_LPANEL_TOP     (SELHERO_PNL_TOP + SELHERO_HEROS_HEIGHT + 14)
#define SELHERO_LCONTENT_TOP   (SELHERO_LPANEL_TOP + (SELHERO_LPANEL_HEIGHT - (35 + 4 * 21)) / 2)
#define SELHERO_RHEADER_HEIGHT 34
#define SELHERO_RPANEL_WIDTH   (370)
#define SELHERO_RPANEL_HEIGHT  (178)
#define SELHERO_RPANEL_LEFT    (SCREEN_MIDX(PANEL_WIDTH - 240 * 2))
#define SELHERO_RPANEL_TOP     (SELHERO_PNL_TOP + SELHERO_RHEADER_HEIGHT)
#define SELHERO_LIST_TOP       (SELHERO_RPANEL_TOP + 11)
#define SELHERO_RBUTTON_TOP    (SELHERO_RPANEL_TOP + SELHERO_RPANEL_HEIGHT + 4)

#define SELGAME_TITLE_TOP     SMALL_LOGO_PAGE_CONTENT_TOP
#define SELGAME_PNL_TOP       (SELGAME_TITLE_TOP + 50)
#define SELGAME_HEADER_HEIGHT 34
#define SELGAME_CONTENT_TOP   (SELGAME_PNL_TOP + SELGAME_HEADER_HEIGHT)
#define SELGAME_LPANEL_LEFT   (SCREEN_MIDX(PANEL_WIDTH - 25 * 2))
#define SELGAME_LPANEL_WIDTH  (228)
#define SELGAME_LPANEL_HEIGHT (219)
#define SELGAME_LPANEL_BOTTOM (SELGAME_CONTENT_TOP + SELGAME_LPANEL_HEIGHT)
#define SELGAME_RPANEL_LEFT   (SCREEN_MIDX(PANEL_WIDTH - 280 * 2))
#define SELGAME_RPANEL_WIDTH  (334)
#define SELGAME_RPANEL_HEIGHT (178)
#define SELGAME_LIST_TOP      (SELGAME_CONTENT_TOP + 11)
#define SELGAME_RBUTTON_TOP   (SELGAME_CONTENT_TOP + SELGAME_RPANEL_HEIGHT + 4)

#define SELYNOK_TITLE_TOP      SMALL_LOGO_PAGE_CONTENT_TOP
#define SELYNOK_CONTENT_HEIGHT 168
#define SELYNOK_CONTENT_TOP    SCREEN_MIDY(22)
#define SELYNOK_BUTTON_TOP     (SELYNOK_CONTENT_TOP + SELYNOK_CONTENT_HEIGHT)

#define PRBAR_WIDTH  228
#define PRBAR_HEIGHT 38

/** The width of the progress bar. */
#define BAR_WIDTH    (534 * ASSET_MPL)
#define BAR_HEIGHT   (22 * ASSET_MPL)
#define TOP_BAR_Y    (37 * ASSET_MPL)
#define BOTTOM_BAR_Y (421 * ASSET_MPL)

extern int gnWndBeltX, gnWndBeltY;
extern int gnWndInvX, gnWndInvY;
extern int gnWndCharX, gnWndCharY;
extern int gnWndBookX, gnWndBookY;
extern int gnWndTeamX, gnWndTeamY;
extern int gnWndQuestX, gnWndQuestY;

void InitGameUI();
bool MoveWndPos(BYTE wnd, int dx, int dy);

#ifdef __cplusplus
}
#endif

DEVILUTION_END_NAMESPACE

#endif /* __GAMEUI_H__ */
