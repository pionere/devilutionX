/**
 * @file dungeon.h
 *
 * Interface of general dungeon code.
 */
#ifndef __DUNGEON_H__
#define __DUNGEON_H__

DEVILUTION_BEGIN_NAMESPACE

#ifdef __cplusplus
extern "C" {
#endif

extern BYTE dPlayer[MAXDUNX][MAXDUNY];
extern int dMonster[MAXDUNX][MAXDUNY];
extern int8_t dObject[MAXDUNX][MAXDUNY];

void InitDunMap();

#ifdef __cplusplus
}
#endif

DEVILUTION_END_NAMESPACE

#endif /* __DUNGEON_H__ */
