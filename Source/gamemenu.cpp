/**
 * @file gamemenu.cpp
 *
 * Implementation of the in-game menu functions.
 */
#include "all.h"
#include "controls/keyboard.h"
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
	//         pszStr,      dwFlags
/*settings*/ { "Settings",  GMF_ENABLED },
/*newgame*/  { "New Game",  GMF_ENABLED },
/*loadgame*///{ "Load Game", GMF_ENABLED },
/*savegame*/ { "Save Game", GMF_ENABLED },
/*exitgame*/ { "Exit Game", GMF_ENABLED },
	// clang-format on
};
/** Contains the game menu items of the multi player menu. */
static TMenuItem sgMultiMenu[] = {
	// clang-format off
	//         pszStr,            dwFlags
/*settings*/ { "Settings",        GMF_ENABLED },
/*newgame*/  { "New Game",        GMF_ENABLED },
/*openchat*/ { "Open Chat",       GMF_ENABLED },
/*restart*/  { "Restart In Town", GMF_ENABLED },
/*exitgame*/ { "Exit Game",       GMF_ENABLED },
	// clang-format on
};
/** Contains the menu items of the settings menu. */
static TMenuItem sgSettingsMenu[] = {
	// clang-format off
	//         pszStr,           dwFlags
/*actions*/  { "ActionsKey",     GMF_ENABLED },
/*keys*/     { "KeysAction",     GMF_ENABLED },
#ifdef NOSOUND
/*music*/    { "Music Disabled", 0 },
/*sound*/    { "Sound Disabled", 0 },
#else
/*music*/    { "Music",          GMF_ENABLED | GMF_SLIDER },
/*sound*/    { "Sound",          GMF_ENABLED | GMF_SLIDER },
#endif
/*gamma*/    { "Gamma",          GMF_ENABLED | GMF_SLIDER },
/*speed*/    { "Speed",          GMF_ENABLED | GMF_SLIDER },
/*previous*/ { "Previous Menu",  GMF_ENABLED },
	// clang-format on
};
/** Contains the menu items of the settings menu. */
static TMenuItem sgKeysActionMenu[256] = {
	//             pszStr           dwFlags
/*NONE*/         { "-",             GMF_ENABLED | GMF_DROPDOWN },
/*LBUTTON*/      { "left mb",       GMF_ENABLED | GMF_DROPDOWN },
/*RBUTTON*/      { "right mb",      GMF_ENABLED | GMF_DROPDOWN },
/*CANCEL*/       { "cancel",        GMF_ENABLED | GMF_DROPDOWN },
/*MBUTTON*/      { "middle",        GMF_ENABLED | GMF_DROPDOWN },
/*X1BUTTON*/     { "x1",            GMF_ENABLED | GMF_DROPDOWN },
/*X2BUTTON*/     { "x2",            GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "reserved",      GMF_ENABLED | GMF_DROPDOWN },
/*BACK*/         { "back",          GMF_ENABLED | GMF_DROPDOWN },
/*TAB*/          { "tab",           GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*CLEAR*/        { "clear",         GMF_ENABLED | GMF_DROPDOWN },
/*RETURN*/       { "return",        GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*SHIFT*/        { "shift",         GMF_ENABLED | GMF_DROPDOWN },
/*CONTROL*/      { "control",       GMF_ENABLED | GMF_DROPDOWN },
/*ALT*/          { "alt",           GMF_ENABLED | GMF_DROPDOWN },
/*PAUSE*/        { "pause",         GMF_ENABLED | GMF_DROPDOWN },
/*CAPS*/         { "caps",          GMF_ENABLED | GMF_DROPDOWN },
/*KANAH*/        { "kanah",         GMF_ENABLED | GMF_DROPDOWN },
/*IMEON*/        { "ime on",        GMF_ENABLED | GMF_DROPDOWN },
/*JUNJA*/        { "junja",         GMF_ENABLED | GMF_DROPDOWN },
/*FINAL*/        { "final",         GMF_ENABLED | GMF_DROPDOWN },
/*HANJA*/        { "hanja",         GMF_ENABLED | GMF_DROPDOWN },
/*IMEOFF*/       { "ime off",       GMF_ENABLED | GMF_DROPDOWN },
/*ESCAPE*/       { "escape",        GMF_ENABLED | GMF_DROPDOWN },
/*CONVERT*/      { "convert",       GMF_ENABLED | GMF_DROPDOWN },
/*NONCONV*/      { "nonconv",       GMF_ENABLED | GMF_DROPDOWN },
/*ACCEPT*/       { "accept",        GMF_ENABLED | GMF_DROPDOWN },
/*CHANGE*/       { "change",        GMF_ENABLED | GMF_DROPDOWN },
/*SPACE*/        { "space",         GMF_ENABLED | GMF_DROPDOWN },
/*PGUP*/         { "pg up",         GMF_ENABLED | GMF_DROPDOWN },
/*PGDOWN*/       { "pg down",       GMF_ENABLED | GMF_DROPDOWN },
/*END*/          { "end",           GMF_ENABLED | GMF_DROPDOWN },
/*HOME*/         { "home",          GMF_ENABLED | GMF_DROPDOWN },
/*LEFT*/         { "left",          GMF_ENABLED | GMF_DROPDOWN },
/*UP*/           { "up",            GMF_ENABLED | GMF_DROPDOWN },
/*RIGHT*/        { "right",         GMF_ENABLED | GMF_DROPDOWN },
/*DOWN*/         { "down",          GMF_ENABLED | GMF_DROPDOWN },
/*SELECT*/       { "select",        GMF_ENABLED | GMF_DROPDOWN },
/*PRINT*/        { "print",         GMF_ENABLED | GMF_DROPDOWN },
/*EXEC*/         { "exec",          GMF_ENABLED | GMF_DROPDOWN },
/*PRINTSCRN*/    { "print screen",  GMF_ENABLED | GMF_DROPDOWN },
/*INSERT*/       { "insert",        GMF_ENABLED | GMF_DROPDOWN },
/*DELETE*/       { "delete",        GMF_ENABLED | GMF_DROPDOWN },
/*HELP*/         { "help",          GMF_ENABLED | GMF_DROPDOWN },
/*0*/            { "0",             GMF_ENABLED | GMF_DROPDOWN },
/*1*/            { "1",             GMF_ENABLED | GMF_DROPDOWN },
/*2*/            { "2",             GMF_ENABLED | GMF_DROPDOWN },
/*3*/            { "3",             GMF_ENABLED | GMF_DROPDOWN },
/*4*/            { "4",             GMF_ENABLED | GMF_DROPDOWN },
/*5*/            { "5",             GMF_ENABLED | GMF_DROPDOWN },
/*6*/            { "6",             GMF_ENABLED | GMF_DROPDOWN },
/*7*/            { "7",             GMF_ENABLED | GMF_DROPDOWN },
/*8*/            { "8",             GMF_ENABLED | GMF_DROPDOWN },
/*9*/            { "9",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*A*/            { "a",             GMF_ENABLED | GMF_DROPDOWN },
/*B*/            { "b",             GMF_ENABLED | GMF_DROPDOWN },
/*C*/            { "c",             GMF_ENABLED | GMF_DROPDOWN },
/*D*/            { "d",             GMF_ENABLED | GMF_DROPDOWN },
/*E*/            { "e",             GMF_ENABLED | GMF_DROPDOWN },
/*F*/            { "f",             GMF_ENABLED | GMF_DROPDOWN },
/*G*/            { "g",             GMF_ENABLED | GMF_DROPDOWN },
/*H*/            { "h",             GMF_ENABLED | GMF_DROPDOWN },
/*I*/            { "i",             GMF_ENABLED | GMF_DROPDOWN },
/*J*/            { "j",             GMF_ENABLED | GMF_DROPDOWN },
/*K*/            { "k",             GMF_ENABLED | GMF_DROPDOWN },
/*L*/            { "l",             GMF_ENABLED | GMF_DROPDOWN },
/*M*/            { "m",             GMF_ENABLED | GMF_DROPDOWN },
/*N*/            { "n",             GMF_ENABLED | GMF_DROPDOWN },
/*O*/            { "o",             GMF_ENABLED | GMF_DROPDOWN },
/*P*/            { "p",             GMF_ENABLED | GMF_DROPDOWN },
/*Q*/            { "q",             GMF_ENABLED | GMF_DROPDOWN },
/*R*/            { "r",             GMF_ENABLED | GMF_DROPDOWN },
/*S*/            { "s",             GMF_ENABLED | GMF_DROPDOWN },
/*T*/            { "t",             GMF_ENABLED | GMF_DROPDOWN },
/*U*/            { "u",             GMF_ENABLED | GMF_DROPDOWN },
/*V*/            { "v",             GMF_ENABLED | GMF_DROPDOWN },
/*W*/            { "w",             GMF_ENABLED | GMF_DROPDOWN },
/*X*/            { "x",             GMF_ENABLED | GMF_DROPDOWN },
/*Y*/            { "y",             GMF_ENABLED | GMF_DROPDOWN },
/*Z*/            { "z",             GMF_ENABLED | GMF_DROPDOWN },
/*LWIN*/         { "left win",      GMF_ENABLED | GMF_DROPDOWN },
/*RWIN*/         { "right win",     GMF_ENABLED | GMF_DROPDOWN },
/*APPS*/         { "apps",          GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*SLEEP*/        { "sleep",         GMF_ENABLED | GMF_DROPDOWN },
/*0*/            { "num 0",         GMF_ENABLED | GMF_DROPDOWN },
/*1*/            { "num 1",         GMF_ENABLED | GMF_DROPDOWN },
/*2*/            { "num 2",         GMF_ENABLED | GMF_DROPDOWN },
/*3*/            { "num 3",         GMF_ENABLED | GMF_DROPDOWN },
/*4*/            { "num 4",         GMF_ENABLED | GMF_DROPDOWN },
/*5*/            { "num 5",         GMF_ENABLED | GMF_DROPDOWN },
/*6*/            { "num 6",         GMF_ENABLED | GMF_DROPDOWN },
/*7*/            { "num 7",         GMF_ENABLED | GMF_DROPDOWN },
/*8*/            { "num 8",         GMF_ENABLED | GMF_DROPDOWN },
/*9*/            { "num 9",         GMF_ENABLED | GMF_DROPDOWN },
/*MULT*/         { "mult",          GMF_ENABLED | GMF_DROPDOWN },
/*ADD*/          { "add",           GMF_ENABLED | GMF_DROPDOWN },
/*SEP*/          { "sep",           GMF_ENABLED | GMF_DROPDOWN },
/*SUB*/          { "sub",           GMF_ENABLED | GMF_DROPDOWN },
/*DEC*/          { "dec",           GMF_ENABLED | GMF_DROPDOWN },
/*DIV*/          { "div",           GMF_ENABLED | GMF_DROPDOWN },
/*F1*/           { "f1",            GMF_ENABLED | GMF_DROPDOWN },
/*F2*/           { "f2",            GMF_ENABLED | GMF_DROPDOWN },
/*F3*/           { "f3",            GMF_ENABLED | GMF_DROPDOWN },
/*F4*/           { "f4",            GMF_ENABLED | GMF_DROPDOWN },
/*F5*/           { "f5",            GMF_ENABLED | GMF_DROPDOWN },
/*F6*/           { "f6",            GMF_ENABLED | GMF_DROPDOWN },
/*F7*/           { "f7",            GMF_ENABLED | GMF_DROPDOWN },
/*F8*/           { "f8",            GMF_ENABLED | GMF_DROPDOWN },
/*F9*/           { "f9",            GMF_ENABLED | GMF_DROPDOWN },
/*F10*/          { "f10",           GMF_ENABLED | GMF_DROPDOWN },
/*F11*/          { "f11",           GMF_ENABLED | GMF_DROPDOWN },
/*F12*/          { "f12",           GMF_ENABLED | GMF_DROPDOWN },
/*F13*/          { "f13",           GMF_ENABLED | GMF_DROPDOWN },
/*F14*/          { "f14",           GMF_ENABLED | GMF_DROPDOWN },
/*F15*/          { "f15",           GMF_ENABLED | GMF_DROPDOWN },
/*F16*/          { "f16",           GMF_ENABLED | GMF_DROPDOWN },
/*F17*/          { "f17",           GMF_ENABLED | GMF_DROPDOWN },
/*F18*/          { "f18",           GMF_ENABLED | GMF_DROPDOWN },
/*F19*/          { "f19",           GMF_ENABLED | GMF_DROPDOWN },
/*F20*/          { "f20",           GMF_ENABLED | GMF_DROPDOWN },
/*F21*/          { "f21",           GMF_ENABLED | GMF_DROPDOWN },
/*F22*/          { "f22",           GMF_ENABLED | GMF_DROPDOWN },
/*F23*/          { "f23",           GMF_ENABLED | GMF_DROPDOWN },
/*F24*/          { "f24",           GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*NUMLOCK*/      { "numlock",       GMF_ENABLED | GMF_DROPDOWN },
/*SCRLLOCK*/     { "scrlock",       GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*LSHIFT*/       { "left shift",    GMF_ENABLED | GMF_DROPDOWN },
/*RSHIFT*/       { "right shift",   GMF_ENABLED | GMF_DROPDOWN },
/*LCTRL*/        { "left control",  GMF_ENABLED | GMF_DROPDOWN },
/*RCTRL*/        { "right control", GMF_ENABLED | GMF_DROPDOWN },
/*LMENU*/        { "left menu",     GMF_ENABLED | GMF_DROPDOWN },
/*RMENU*/        { "right menu",    GMF_ENABLED | GMF_DROPDOWN },
/*BBACK*/        { "back",          GMF_ENABLED | GMF_DROPDOWN },
/*BFWD*/         { "forward",       GMF_ENABLED | GMF_DROPDOWN },
/*BREFRESH*/     { "refresh",       GMF_ENABLED | GMF_DROPDOWN },
/*BSTOP*/        { "stop",          GMF_ENABLED | GMF_DROPDOWN },
/*BSEARCH*/      { "search",        GMF_ENABLED | GMF_DROPDOWN },
/*BFAV*/         { "fav",           GMF_ENABLED | GMF_DROPDOWN },
/*BHOME*/        { "home",          GMF_ENABLED | GMF_DROPDOWN },
/*MUTE*/         { "mute",          GMF_ENABLED | GMF_DROPDOWN },
/*VOL_UP*/       { "volume up",     GMF_ENABLED | GMF_DROPDOWN },
/*VOL_DOWN*/     { "volume down",   GMF_ENABLED | GMF_DROPDOWN },
/*NTRACK*/       { "ntrack",        GMF_ENABLED | GMF_DROPDOWN },
/*PTRACK*/       { "ptrack",        GMF_ENABLED | GMF_DROPDOWN },
/*STOP*/         { "stop",          GMF_ENABLED | GMF_DROPDOWN },
/*PLAYP*/        { "play",          GMF_ENABLED | GMF_DROPDOWN },
/*MAIL*/         { "mail",          GMF_ENABLED | GMF_DROPDOWN },
/*MSEL*/         { "msel",          GMF_ENABLED | GMF_DROPDOWN },
/*APP1*/         { "app1",          GMF_ENABLED | GMF_DROPDOWN },
/*APP2*/         { "app2",          GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*OEM_1*/        { "oem1",          GMF_ENABLED | GMF_DROPDOWN },
/*OEM_PLUS*/     { "oem+",          GMF_ENABLED | GMF_DROPDOWN },
/*OEM_COMMA*/    { "comma",         GMF_ENABLED | GMF_DROPDOWN },
/*OEM_MINUS*/    { "minus",         GMF_ENABLED | GMF_DROPDOWN },
/*OEM_PERIOD*/   { "period",        GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
#if HAS_GAMECTRL || HAS_JOYSTICK || HAS_KBCTRL || HAS_DPAD
/*CONTROLLER_1*/ { "controller 1",  GMF_ENABLED | GMF_DROPDOWN },
/*CONTROLLER_2*/ { "controller 2",  GMF_ENABLED | GMF_DROPDOWN },
/*CONTROLLER_3*/ { "controller 3",  GMF_ENABLED | GMF_DROPDOWN },
/*CONTROLLER_4*/ { "controller 4",  GMF_ENABLED | GMF_DROPDOWN },
#else
/*CONTROLLER_1*/ { "controller 1",  GMF_ENABLED | GMF_DROPDOWN },
/*CONTROLLER_2*/ { "controller 2",  GMF_ENABLED | GMF_DROPDOWN },
/*CONTROLLER_3*/ { "controller 3",  GMF_ENABLED | GMF_DROPDOWN },
/*CONTROLLER_4*/ { "controller 4",  GMF_ENABLED | GMF_DROPDOWN },
#endif
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*OEM_4*/        { "oem 4",         GMF_ENABLED | GMF_DROPDOWN },
/*OEM_5*/        { "oem 5",         GMF_ENABLED | GMF_DROPDOWN },
/*OEM_6*/        { "oem 6",         GMF_ENABLED | GMF_DROPDOWN },
/*OEM_7*/        { "oem 7",         GMF_ENABLED | GMF_DROPDOWN },
/*OEM_8*/        { "oem 8",         GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*OEM_102*/      { "oem 102",       GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*PROC*/         { "proc",          GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*PACKET*/       { "",              GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*ATTN*/         { "attn",          GMF_ENABLED | GMF_DROPDOWN },
/*CRSEL*/        { "crsel",         GMF_ENABLED | GMF_DROPDOWN },
/*EREOF*/        { "exsel",         GMF_ENABLED | GMF_DROPDOWN },
/*PLAY*/         { "play",          GMF_ENABLED | GMF_DROPDOWN },
/*ZOOM*/         { "zoom",          GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
/*PA1*/          { "pa1",           GMF_ENABLED | GMF_DROPDOWN },
/*OCLEAR*/       { "clear",         GMF_ENABLED | GMF_DROPDOWN },
/*UNDEF*/        { "?",             GMF_ENABLED | GMF_DROPDOWN },
};
/** Contains the menu items of the settings menu. */
static_assert(ACT_NONE == 0, "sgActionsKeyMenu skips the wrong action");
static TMenuItem sgActionsKeyMenuEntries[NUM_ACTS] = {
	//                 pszStr,           dwFlags
/*ACT_NONE*/         { "-",              GMF_ENABLED | GMF_BINDING },
/*ACT_ACT*/          { "action",         GMF_ENABLED | GMF_BINDING }, // base action (LMB)
/*ACT_ALTACT*/       { "alt action",     GMF_ENABLED | GMF_BINDING }, // alt action (RMB)
/*ACT_W_S*/          { "walk s",         GMF_ENABLED | GMF_BINDING }, // walk actions
/*ACT_W_SW*/         { "walk sw",        GMF_ENABLED | GMF_BINDING },
/*ACT_W_W*/          { "walk w",         GMF_ENABLED | GMF_BINDING },
/*ACT_W_NW*/         { "walk nw",        GMF_ENABLED | GMF_BINDING },
/*ACT_W_N*/          { "walk n",         GMF_ENABLED | GMF_BINDING },
/*ACT_W_NE*/         { "walk ne",        GMF_ENABLED | GMF_BINDING },
/*ACT_W_E*/          { "walk e",         GMF_ENABLED | GMF_BINDING },
/*ACT_W_SE*/         { "walk se",        GMF_ENABLED | GMF_BINDING },
/*ACT_STOP*/         { "stop",           GMF_ENABLED | GMF_BINDING },
/*ACT_MODACT*/       { "action mod",     GMF_ENABLED | GMF_BINDING }, // action modifier (attack in place, etc...)
/*ACT_MODCTX*/       { "action ctx",     GMF_ENABLED | GMF_BINDING }, // context modifier (show tooltip, etc...)
/*ACT_SKL0*/         { "skill 1",        GMF_ENABLED | GMF_BINDING }, // skill selection
/*ACT_SKL1*/         { "skill 2",        GMF_ENABLED | GMF_BINDING },
/*ACT_SKL2*/         { "skill 3",        GMF_ENABLED | GMF_BINDING },
/*ACT_SKL3*/         { "skill 4",        GMF_ENABLED | GMF_BINDING },
/*ACT_SKL4*/         { "skill 5",        GMF_ENABLED | GMF_BINDING },
/*ACT_SKL5*/         { "skill 6",        GMF_ENABLED | GMF_BINDING },
/*ACT_SKL6*/         { "skill 7",        GMF_ENABLED | GMF_BINDING },
/*ACT_SKL7*/         { "skill 8",        GMF_ENABLED | GMF_BINDING },
/*ACT_SWAP*/         { "skill swap",     GMF_ENABLED | GMF_BINDING }, // skill-set swap
/*ACT_TGT*/          { "target mode",    GMF_ENABLED | GMF_BINDING }, // change targeting mode
/*ACT_INV*/          { "inventory",      GMF_ENABLED | GMF_BINDING }, // toggle inventory
/*ACT_CHAR*/         { "char sheet",     GMF_ENABLED | GMF_BINDING }, // toggle character sheet
/*ACT_SKLBOOK*/      { "skill book",     GMF_ENABLED | GMF_BINDING }, // toggle skill book
/*ACT_SKLLIST*/      { "skill list",     GMF_ENABLED | GMF_BINDING }, // toggle skill list
/*ACT_ITEM0*/        { "item 1",         GMF_ENABLED | GMF_BINDING }, // use item
/*ACT_ITEM1*/        { "item 2",         GMF_ENABLED | GMF_BINDING },
/*ACT_ITEM2*/        { "item 3",         GMF_ENABLED | GMF_BINDING },
/*ACT_ITEM3*/        { "item 4",         GMF_ENABLED | GMF_BINDING },
/*ACT_ITEM4*/        { "item 5",         GMF_ENABLED | GMF_BINDING },
/*ACT_ITEM5*/        { "item 6",         GMF_ENABLED | GMF_BINDING },
/*ACT_ITEM6*/        { "item 7",         GMF_ENABLED | GMF_BINDING },
/*ACT_ITEM7*/        { "item 8",         GMF_ENABLED | GMF_BINDING },
/*ACT_AUTOMAP*/      { "map",            GMF_ENABLED | GMF_BINDING }, // toggle automap
/*ACT_MAPZ_IN*/      { "zoom in map",    GMF_ENABLED | GMF_BINDING }, // zoom in the automap
/*ACT_MAPZ_OUT*/     { "zoom out map",   GMF_ENABLED | GMF_BINDING }, // zoom out the automap
/*ACT_CLEARUI*/      { "clear ui",       GMF_ENABLED | GMF_BINDING }, // close the 'windows'
/*ACT_UP*/           { "up",             GMF_ENABLED | GMF_BINDING }, // navigate in the current context
/*ACT_DOWN*/         { "down",           GMF_ENABLED | GMF_BINDING },
/*ACT_LEFT*/         { "left",           GMF_ENABLED | GMF_BINDING },
/*ACT_RIGHT*/        { "right",          GMF_ENABLED | GMF_BINDING },
/*ACT_RETURN*/       { "return",         GMF_ENABLED | GMF_BINDING },
/*ACT_TEAM*/         { "team book",      GMF_ENABLED | GMF_BINDING }, // toggle team book
/*ACT_QUESTS*/       { "quest book",     GMF_ENABLED | GMF_BINDING }, // toggle quest book
/*ACT_SPREV*/        { "prev skill",     GMF_ENABLED | GMF_BINDING }, // prev skill selection
/*ACT_SNEXT*/        { "next skill",     GMF_ENABLED | GMF_BINDING }, // next skill selection
/*ACT_SAPREV*/       { "prev alt skill", GMF_ENABLED | GMF_BINDING }, // prev alt-skill selection
/*ACT_SANEXT*/       { "next alt skill", GMF_ENABLED | GMF_BINDING }, // next alt-skill selection
/*ACT_MSG0*/         { "msg 1",          GMF_ENABLED | GMF_BINDING }, // send quick message
/*ACT_MSG1*/         { "msg 2",          GMF_ENABLED | GMF_BINDING },
/*ACT_MSG2*/         { "msg 3",          GMF_ENABLED | GMF_BINDING },
/*ACT_MSG3*/         { "msg 4",          GMF_ENABLED | GMF_BINDING },
/*ACT_ZOOM*/         { "zoom",           GMF_ENABLED | GMF_BINDING }, // toggle the zoom
/*ACT_VER*/          { "version",        GMF_ENABLED | GMF_BINDING }, // print the game version
/*ACT_HELP*/         { "help",           GMF_ENABLED | GMF_BINDING }, // open the help text
/*ACT_SCRN*/         { "screenshot",     GMF_ENABLED | GMF_BINDING }, // make a screenshot
/*ACT_PAUSE*/        { "pause",          GMF_ENABLED | GMF_BINDING }, // pause the game
/*ACT_ESCAPE*/       { "escape",         GMF_ENABLED | GMF_BINDING },
/*ACT_TOOLTIP*/      { "tooltip",        GMF_ENABLED | GMF_BINDING }, // toggle the permanency of the tooltips
#if HAS_GAMECTRL || HAS_JOYSTICK || HAS_KBCTRL || HAS_DPAD
/*ACT_CTRL_ALTACT*/  { "alt action",     GMF_ENABLED | GMF_BINDING },
/*ACT_CTRL_CASTACT*/ { "cast action",    GMF_ENABLED | GMF_BINDING },
/*ACT_CTRL_USE_HP*/  { "use hp",         GMF_ENABLED | GMF_BINDING },
/*ACT_CTRL_USE_MP*/  { "use mp",         GMF_ENABLED | GMF_BINDING },
#endif
};
static_assert(ACT_NONE == 0, "sgActionsKeyMenu skips the wrong action");
static TMenuItem* sgActionsKeyMenu = &sgActionsKeyMenuEntries[1];

/** The update function to enable/disable the menu items. */
static void (*gmUpdateFunc)();

/** The number of options in the small-menu. */
static unsigned gnNumSubmenus;
/** Currently selected entry in the small-menu */
static unsigned gnCurrSubmenu;
/** Specifies whether the cursor should be moved to the current small-menu */
static bool gbMoveCursor;

static void gamemenu_enable(TMenuItem* pMenuItem, bool enable)
{
#if 0
	if (enable)
		pMenuItem->dwFlags |= GMF_ENABLED;
	else
		pMenuItem->dwFlags &= ~GMF_ENABLED;
#else
	pMenuItem->dwFlags = enable ? GMF_ENABLED : 0;
#endif
}

static void gamemenu_update_single()
{
	bool enable;

	// disable saving in case the player died, the player is changing the level, or diablo is dying
	enable = /*pcursicon == CURSOR_HAND &&*/ gbDeathflag == MDM_ALIVE && !myplr._pLvlChanging;
	// TODO: disable saving if there is a live turn in transit? (SNetGetLiveTurnsInTransit)
	gamemenu_enable(&sgSingleMenu[2], enable); // savegame
}

static void gamemenu_update_multi()
{
	// disable new game in case the player is dying or dead
	gamemenu_enable(&sgMultiMenu[1], gbDeathflag == MDM_ALIVE); // newgame
	// disable start chat in case of local games
	gamemenu_enable(&sgMultiMenu[2], !IsLocalGame);             // openchat
	// disable restart in town in case the player is not dead
	gamemenu_enable(&sgMultiMenu[3], gbDeathflag == MDM_DEAD);  // restart
}

static void gamemenu_update_settings()
{
}

#ifndef NOSOUND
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
	PlaySfx(IS_TITLEMOV);
}

static void gamemenu_music_toggle()
{
	gamemenu_music_volume(gbMusicOn ? VOLUME_MIN : VOLUME_MAX);
}

static void gamemenu_music_change(int param)
{
	int volume;

	volume = gnMusicVolume;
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
	PlaySfx(IS_TITLEMOV);
}

static void gamemenu_sound_toggle()
{
	gamemenu_sound_volume(gbSoundOn ? VOLUME_MIN : VOLUME_MAX);
}

static void gamemenu_sound_change(int param)
{
	int volume;

	volume = gnSoundVolume;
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
static void gamemenu_gamma(int gamma)
{
	SetGamma(gamma);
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

	gamma = GetGamma();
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
	TMenuItem* pItem = &sgSettingsMenu[5]; // speed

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

	speed = gnTicksRate;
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

static void setInputButton(int i, int value)
{
	WMButtonInputTransTbl[i] = value;
	char button[12];
	snprintf(button, sizeof(button), "Button%d", i);

	setIniInt("Controls", button, value);
}

// return value of the item
static void gamemenu_key_get(int i, int* param)
{
	*param = WMButtonInputTransTbl[i];
}
// return text of a value
static void gamemenu_key_option(int i, const char** param)
{
	*param = sgActionsKeyMenuEntries[i].pszStr;
}
// return text of an item
static void gamemenu_key_get(int i, const char** param)
{
	i = WMButtonInputTransTbl[i];
	*param = NULL;
	if (i != ACT_NONE)
		gamemenu_key_option(i, param);
}

static void gamemenu_key_set(int i, int param)
{
	setInputButton(i, param);

}

static void event_handler_keys(int eventType, int itemIdx, void* param)
{
	switch (eventType) {
	case GME_GET_VALUE_INT:
		gamemenu_key_get(itemIdx, (int*)param);
		break;
	case GME_GET_VALUE_STRPTR: // text of the item
		gamemenu_key_get(itemIdx, (const char**)param);
		break;
	case GME_GET_OPTION_STRPTR:
		gamemenu_key_option(itemIdx, (const char**)param);
		break;
	case GME_SET_VALUE:
		gamemenu_key_set(itemIdx, static_cast<int>(reinterpret_cast<uintptr_t>(param)));
		break;
	default:
		ASSUME_UNREACHABLE;
		break;
	}
}

static void gamemenu_keys()
{
	// assert(gmUpdateFunc == gamemenu_update_settings);
	gmenu_init_items(sgKeysActionMenu, lengthof(sgKeysActionMenu), event_handler_keys);
	PlaySfx(IS_TITLEMOV);
}

static int gamemenu_action_get(int i)
{
	int n = lengthof(WMButtonInputTransTbl) - 1;
	for ( ; n > 0; n--) {
		if (WMButtonInputTransTbl[n] == i) {
			break;
		}
	}
	return n;
}

static void gamemenu_action_get(int i, const char** param)
{
	int n = gamemenu_action_get(i + 1);
	*param = n == 0 ? NULL : sgKeysActionMenu[n].pszStr;
}

static void gamemenu_action_set(int i, int param)
{
	int n = gamemenu_action_get(i + 1);
	setInputButton(n, ACT_NONE);
	setInputButton(param, i + 1);
}

static void event_handler_actions(int eventType, int itemIdx, void* param)
{
	switch (eventType) {
	case GME_GET_VALUE_STRPTR:
		gamemenu_action_get(itemIdx, (const char**)param);
		break;
	case GME_SET_VALUE:
		gamemenu_action_set(itemIdx, static_cast<int>(reinterpret_cast<uintptr_t>(param)));
		break;
	default:
		ASSUME_UNREACHABLE;
		break;
	}
}

static void gamemenu_actions()
{
	// assert(gmUpdateFunc == gamemenu_update_settings);
	gmenu_init_items(sgActionsKeyMenu, lengthof(sgActionsKeyMenuEntries) - 1, event_handler_actions);
	PlaySfx(IS_TITLEMOV);
}

static void event_handler_settings(int eventType, int itemIdx, void* param)
{
	switch (eventType) {
	case GME_SELECT:
		switch (itemIdx) {
/*actions*/  case 0: gamemenu_actions();      break;
/*keys*/     case 1: gamemenu_keys();         break;
#ifndef NOSOUND
/*music*/    case 2: gamemenu_music_toggle(); break;
/*sound*/    case 3: gamemenu_sound_toggle(); break;
#endif
/*gamma*/    case 4: gamemenu_gamma_toggle(); break;
/*speed*/    case 5: gamemenu_speed_toggle(); break;
/*previous*/ case 6: gamemenu_previous();     break;
             default: ASSUME_UNREACHABLE;     break;
		}
		break;
	case GME_CHANGE_VALUE:
		switch (itemIdx) {
#ifndef NOSOUND
/*music*/    case 2: gamemenu_music_change(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
/*sound*/    case 3: gamemenu_sound_change(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
#endif
/*gamma*/    case 4: gamemenu_gamma_change(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
/*speed*/    case 5: gamemenu_speed_change(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
             default: ASSUME_UNREACHABLE;                                                         break;
		}
		break;
	case GME_SET_VALUE:
		switch (itemIdx) {
#ifndef NOSOUND
/*music*/    case 2: gamemenu_music_set(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
/*sound*/    case 3: gamemenu_sound_set(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
#endif
/*gamma*/    case 4: gamemenu_gamma_set(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
/*speed*/    case 5: gamemenu_speed_set(static_cast<int>(reinterpret_cast<uintptr_t>(param))); break;
             default: ASSUME_UNREACHABLE;                                                      break;
		}
		break;
	case GME_GET_VALUE_INT:
		switch (itemIdx) {
#ifndef NOSOUND
/*music*/    case 2: gamemenu_music_get((int*)param); break;
/*sound*/    case 3: gamemenu_sound_get((int*)param); break;
#endif
/*gamma*/    case 4: gamemenu_gamma_get((int*)param); break;
/*speed*/    case 5: gamemenu_speed_get((int*)param); break;
             default: ASSUME_UNREACHABLE;             break;
		}
		break;
	default: ASSUME_UNREACHABLE; break;
	}
}

static void gamemenu_settings()
{
	gmenu_init_items(sgSettingsMenu, lengthof(sgSettingsMenu), event_handler_settings);
	gmUpdateFunc = gamemenu_update_settings;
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
             default: ASSUME_UNREACHABLE;     break;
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
	gmenu_init_items(NULL, 0, NULL);
	// gmUpdateFunc = NULL;
	gamemenu_free();
}

bool gamemenu_is_active()
{
	return gpCurrentMenu != NULL;
}

bool gamemenu_in_settings()
{
	return gpCurrentMenu == sgSettingsMenu || gpCurrentMenu == sgKeysActionMenu || gpCurrentMenu == sgActionsKeyMenu;
}

static void gamemenu_large()
{
	gnNumSubmenus = 0;
	if (IsMultiGame) {
		gmenu_init_items(sgMultiMenu, lengthof(sgMultiMenu), event_handler_multi);
		gmUpdateFunc = gamemenu_update_multi;
	} else {
		gmenu_init_items(sgSingleMenu, lengthof(sgSingleMenu), event_handler_single);
		gmUpdateFunc = gamemenu_update_single;
	}
	gmUpdateFunc();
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

void gamemenu_back()
{
	if (gpCurrentMenu == sgKeysActionMenu || gpCurrentMenu == sgActionsKeyMenu) {
		gamemenu_settings();
	} else {
		gamemenu_off();
	}
}

void gamemenu_off()
{
	gmenu_init_items(NULL, 0, NULL);
	// gmUpdateFunc = NULL;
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
		gmUpdateFunc();
	}
}

DEVILUTION_END_NAMESPACE
