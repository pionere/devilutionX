/**
 * @file dun_render.h
 *
 * Interface of functionality for rendering the level tiles.
 */
#ifndef __DUN_RENDER_H__
#define __DUN_RENDER_H__

#include "all.h"

DEVILUTION_BEGIN_NAMESPACE

#define MICRO_WIDTH  32
#define MICRO_HEIGHT 32

#ifdef __cplusplus
extern "C" {
#endif

/*
 * @brief Render the floor micros of a subtile.
 * @param sx Target buffer coordinate
 * @param sy Target buffer coordinate
 * @param pn the subtile index to render
 */
void RenderSubtileFloor(int sx, int sy, int pn);
/*
 * @brief Render micros of a subtile in the range [from, to).
 * @param sx Target buffer coordinate
 * @param sy Target buffer coordinate
 * @param pn the subtile index to render
 * @param from starting micro-index of the subtile
 * @param to ending micro-index of the subtile (exclusive)
 * @param trans whether transparency should be applied
 */
void RenderSubtileWall(int sx, int sy, int pn, int from, int to, bool trans);

#ifdef __cplusplus
}
#endif

DEVILUTION_END_NAMESPACE

#endif /* __DUN_RENDER_H__ */
