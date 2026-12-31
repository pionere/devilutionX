/**
 * @file dungeon.h
 *
 * Interface of general dungeon code.
 */
#ifndef __DUNGEON_H__
#define __DUNGEON_H__

DEVILUTION_BEGIN_NAMESPACE

extern BYTE dPlayer[MAXDUNX][MAXDUNY];
extern int dMonster[MAXDUNX][MAXDUNY];
extern BYTE dObject[MAXDUNX][MAXDUNY];

void InitDunMap();

void AddMonToMap(int mnum, POS32 pos);
void RemoveMonFromMap(int mnum);

/* Calculate direction (DIR_) from (x1;y1) to (x2;y2) */
int GetDirection(int x1, int y1, int x2, int y2);
/* Calculate direction (DIR_) from p1 to p2 */
int GetDirection(POS32 p1, POS32 p2);
/* calculate the distance(square) between two dungeon-positions. */
int GetDunDistance2(POS32 dp1, POS32 dp2);
/* calculate the center between two dungeon-positions. */
POS32 GetPosBetween(POS32 p1, POS32 p2);
/* calculate a dungeon-position shifted with half of a subtile. */
POS32 GetPosShifted(POS32 p1, int dir);

bool PosOkActor(int x, int y);
bool PosOkPlayer(int pnum, int x, int y);

/*
 * find a place in r-radius from dp with DUN_SHIFT resolution using the func-function to test whether a given position fits
 * @param sp: argument to pass to the func-function
 * @param r: radius to check (DUN_WIDTH)
 * @param func: the test function-callback
 * @param dp: the starting position and the found position in case of a success
 * @return whether a position could be found 
 */
bool FindPlace(const POS32 sp, int r, bool(*func)(POS32, POS32), POS32& dp);

bool FindActorPlace(const POS32 sp, POS32& dp);

DEVILUTION_END_NAMESPACE

#endif /* __DUNGEON_H__ */
