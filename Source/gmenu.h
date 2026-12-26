/**
 * @file gmenu.h
 *
 * Interface of the in-game navigation and interaction.
 */
#ifndef __GMENU_H__
#define __GMENU_H__

DEVILUTION_BEGIN_NAMESPACE

#ifdef __cplusplus
extern "C" {
#endif

#define SLIDER_PRECISION 256

extern TMenuItem* gpCurrentMenu;

void FreeGMenu();
void InitGMenu();
void gmenu_init_items(TMenuItem* pItem, int nItems, void (*gmEventHandler)(int, int, void*), void (*gmUpdFunc)());
void gmenu_draw();
void gmenu_presskey(int vkey);
void gmenu_on_mouse_move();
void gmenu_left_mouse(bool isDown);
void gmenu_enable(TMenuItem* pMenuItem, bool enable);
void gmenu_update();

/**
 * @brief Set the TMenuItem slider position based on the given value
 */
void gmenu_slider_setup(TMenuItem* pItem, int min, int max, int steps, int value);

/**
 * @brief Get the current value for the slider
 */
int gmenu_slider_get(TMenuItem* pItem, int min, int max);

#ifdef __cplusplus
}
#endif

DEVILUTION_END_NAMESPACE

#endif /* __GMENU_H__ */
