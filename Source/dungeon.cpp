/**
 * @file dungeon.cpp
 *
 * Implementation of general dungeon code.
 */
#include "all.h"

DEVILUTION_BEGIN_NAMESPACE

/**
 * Contains the player numbers (players array indices) of the map.
 *   pnum + 1 : the player is on the given location.
 */
BYTE dPlayer[MAXDUNX][MAXDUNY];
static_assert(MAX_PLRS <= UCHAR_MAX, "Index of a player might not fit to dPlayer.");
/**
 * Contains the NPC numbers of the map. The NPC number represents a
 * towner number (towners array index) in Tristram and a monster number
 * (monsters array index) in the dungeon.
 *   mnum + 1 : the NPC is on the given location.
 * -(mnum + 1): reserved for a moving NPC
 */
int dMonster[MAXDUNX][MAXDUNY];
/**
 * Contains the object numbers (objects array indices) of the map.
 *   oi + 1 : the object is on the given location.
 */
BYTE dObject[MAXDUNX][MAXDUNY];
static_assert(MAXOBJECTS <= UCHAR_MAX, "Index of an object might not fit to dObject.");

void InitDunMap()
{
	memset(dPlayer, 0, sizeof(dPlayer));
	memset(dMonster, 0, sizeof(dMonster));
	memset(dObject, 0, sizeof(dObject));
}

void AddMonToMap(int mnum, POS32 pos)
{
	int x, y;

	x = (unsigned)pos.x / DUN_WIDTH;
	y = (unsigned)pos.y / DUN_WIDTH;

	dMonster[x][y] = mnum + 1;
}

void RemoveMonFromMap(int mnum)
{
	MonsterStruct* mon;
	int m1, dx, dy, x, y;

	m1 = mnum + 1;
	mon = &monsters[mnum];
	dx = (unsigned)mon->_mpos.x / DUN_WIDTH;
	dy = (unsigned)mon->_mpos.y / DUN_WIDTH;
	assert(dx > 0 && dx < MAXDUNX - 1);
	assert(dy > 0 && dy < MAXDUNY - 1);
	static_assert(DBORDERX > 0 && DBORDERY > 0, "RemoveMonFromMap expects a large enough border.");
	for (x = dx - 1; x <= dx + 1; x++) {
		for (y = dy - 1; y <= dy + 1; y++) {
			if (dMonster[x][y] == m1) {
				dMonster[x][y] = 0;
			}
		}
	}
#if DEBUG_MODE || DEV_MODE
	for (x = 0; x < MAXDUNX; x++) {
		for (y = 0; y < MAXDUNY; y++) {
			if (abs(dMonster[x][y]) == m1)
				app_fatal("dMonster not cleared on %d:%d mode:%d ai:%d goal:%d", x, y, mon->_mmode, mon->_mAI.aiType, mon->_mgoal, dMonster[x][y], (unsigned)mon->_mpos.x / DUN_WIDTH, (unsigned)mon->_mpos.y / DUN_WIDTH, mon->_mdir);
		}
	}
#endif
}

/**
 * @brief Returns the direction a vector from p1(x1, y1) to p2(x2, y2) is pointing to.
 *
 *      W    SW     S
 *            ^
 *            |	
 *     NW ----+---> SE
 *            |
 *            |
 *      N    NE     E
 *
 * @param x1 the x coordinate of p1
 * @param y1 the y coordinate of p1
 * @param x2 the x coordinate of p2
 * @param y2 the y coordinate of p2
 * @return the direction of the p1->p2 vector
*/
int GetDirection(int x1, int y1, int x2, int y2)
{
#if SIMPLE_DIRECTION
#if UNOPTIMIZED_DIRECTION
	int mx, my;
	int md;

	mx = x2 - x1;
	my = y2 - y1;

	if (mx >= 0) {
		if (my >= 0) {
			md = DIR_S;
			if (2 * mx < my)
				return DIR_SW;
		} else {
			my = -my;
			md = DIR_E;
			if (2 * mx < my)
				return DIR_NE;
		}
		if (2 * my < mx)
			md = DIR_SE;
	} else {
		mx = -mx;
		if (my >= 0) {
			md = DIR_W;
			if (2 * mx < my)
				return DIR_SW;
		} else {
			my = -my;
			md = DIR_N;
			if (2 * mx < my)
				return DIR_NE;
		}
		if (2 * my < mx)
			md = DIR_NW;
	}

	return md;
#else
	int dx = x2 - x1;
	int dy = y2 - y1;
	unsigned adx = abs(dx);
	unsigned ady = abs(dy);
	//                        SE  NE  SW  NW
	const int BaseDirs[4] = {  7,  5,  1,  3 };
	int dir = BaseDirs[2 * (dx < 0) + (dy < 0)];
	//const int DeltaDir[2][4] = { { 0, 1, 2 }, { 2, 1, 0 } };
	const int DeltaDirs[2][4] = { { 1, 0, 2 }, { 1, 2, 0 } };
	const int(&DeltaDir)[4] = DeltaDirs[(dx < 0) ^ (dy < 0)];
	//dir += DeltaDir[2 * adx < ady ? 2 : (2 * ady < adx ? 0 : 1)];
	dir += DeltaDir[2 * adx < ady ? 2 : (2 * ady < adx ? 1 : 0)];
	return dir & 7;
#endif
#else
#if UNOPTIMIZED_DIRECTION
	int mx, my, md;

	mx = x2 - x1;
	my = y2 - y1;
	if (mx >= 0) {
		if (my >= 0) {
			if (5 * mx <= (my << 1)) // mx/my <= 0.4, approximation of tan(22.5)
				return 1;            // DIR_SW
			md = 0;                  // DIR_S
		} else {
			my = -my;
			if (5 * mx <= (my << 1))
				return 5; // DIR_NE
			md = 6;       // DIR_E
		}
		if (5 * my <= (mx << 1)) // my/mx <= 0.4
			md = 7;              // DIR_SE
	} else {
		mx = -mx;
		if (my >= 0) {
			if (5 * mx <= (my << 1))
				return 1; // DIR_SW
			md = 2;       // DIR_W
		} else {
			my = -my;
			if (5 * mx <= (my << 1))
				return 5; // DIR_NE
			md = 4;       // DIR_N
		}
		if (5 * my <= (mx << 1))
			md = 3; // DIR_NW
	}
	return md;
#else
	int dx = x2 - x1;
	int dy = y2 - y1;
	unsigned adx = abs(dx);
	unsigned ady = abs(dy);
	//                        SE  NE  SW  NW
	const int BaseDirs[4] = {  7,  5,  1,  3 };
	int dir = BaseDirs[2 * (dx < 0) + (dy < 0)];
	//const int DeltaDirs[2][4] = { {0, 1, 2}, {2, 1, 0} };
	const int DeltaDirs[2][4] = { { 1, 0, 2 }, { 1, 2, 0 } };
	const int(&DeltaDir)[4] = DeltaDirs[(dx < 0) ^ (dy < 0)];
	//dir += DeltaDir[5 * adx <= (ady << 1) ? 2 : (5 * ady <= (adx << 1) ? 0 : 1)];
	dir += DeltaDir[5 * adx <= (ady << 1) ? 2 : (5 * ady <= (adx << 1) ? 1 : 0)];
	return dir & 7; // % NUM_DIRS
#endif
#endif
}

/* Calculate direction (DIR_) from p1 to p2 */
int GetDirection(POS32 p1, POS32 p2)
{
	return GetDirection(p1.x, p1.y, p2.x, p2.y);
}

int GetDunDistance2(POS32 dp1, POS32 dp2)
{
	int ddx = (dp1.x - dp2.x);
	int ddy = (dp1.y - dp2.y);

	ddx >>= DUN_SHIFT;
	ddy >>= DUN_SHIFT;

	return ddx * ddx + ddy * ddy;
}

POS32 GetPosBetween(POS32 p1, POS32 p2)
{
	int cx = (p1.x + p2.x) / 2u;
	int cy = (p1.y + p2.y) / 2u;
	return { cx, cy };
}

POS32 GetPosShifted(POS32 p1, int dir)
{
	return { p1.x + offset_x[dir] * (DUN_WIDTH / 2), p1.y + offset_y[dir] * (DUN_WIDTH / 2) };
}

bool PosOkActor(int x, int y)
{
	int oi;

	if ((nSolidTable[dPiece[x][y]] | dPlayer[x][y] | dMonster[x][y]) != 0)
		return false;

	oi = dObject[x][y];
	if (oi != 0) {
		oi = oi >= 0 ? oi - 1 : -(oi + 1);
		// assert(objects[oi]._oSolidFlag);
		if (objects[oi]._oSolidFlag)
			return false;
	}

	return true;
}

bool PosOkPlayer(int pnum, int x, int y)
{
	int mpo;

	if (IN_DUNGEON_AREA(x, y) && /*dPiece[x][y] != 0 &&*/ !nSolidTable[dPiece[x][y]]) {
		mpo = dMonster[x][y];
		if (mpo != 0) {
			// additional checks commented out because a player (or a charging monster)
			// should not walk over a dying monster
			// (AddDead does not check dMonster before reseting its value)
			//if (monsters[mpo - 1]._mhitpoints != 0) {
				return false;
			//}
			//if (currLvl._dLevelIdx == DLV_TOWN) {
			//	return false;
			//}
		}
		mpo = dObject[x][y];
		if (mpo != 0) {
			mpo = mpo >= 0 ? mpo - 1 : -(mpo + 1);
			// assert(objects[mpo]._oSolidFlag);
			if (objects[mpo]._oSolidFlag) {
				return false;
			}
		}
		mpo = dPlayer[x][y];
		if (mpo != 0) {
			mpo = mpo - 1;
			// check commented out because a player should not walk over a dying player (looks bad)
			return mpo == pnum /*|| plx(mpo)._pHitPoints == 0*/;
		}

		return true;
	}

	return false;
}

/*
 * find a place in r-radius from dp with DUN_SHIFT resolution using the func-function to test whether a given position fits
 * @param sp: argument to pass to the func-function
 * @param r: radius to check (DUN_WIDTH)
 * @param func: the test function-callback
 * @param dp: the starting position and the found position in case of a success
 * @return whether a position could be found 
 */
bool FindPlace(const POS32 sp, int r, bool (*func)(POS32, POS32), POS32& dp)
{
	int i, dx, dy, sx, sy, tx, ty;
	dx = dp.x;
	dy = dp.y;
	for (i = 0; i < r * ((DUN_WIDTH >> DUN_SHIFT) / 2); i++) {
		for (sx = 0; sx <= 2 * i; sx++) {
			for (sy = 0; sy <= 2 * i; sy++) {
				// if (sx != 0 && sx != 2 * i && sy != 0 && sy != 2 * i) continue;
				if (sx > 0 && sx < 2 * i && sy > 0 && sy < 2 * i) continue; // already tested
				tx = dx + ((sx - i) << DUN_SHIFT);
				ty = dy + ((sy - i) << DUN_SHIFT);
				if (func({ tx, ty }, sp)) {
					dp = { tx, ty };
					return true;
				}
			}
		}
	}
	return false;
}

bool FindActorPlace(const POS32 sp, POS32& dp)
{
	int dx, dy, i, j, tx, ty;
	const int8_t* cr;
	dx = (unsigned)dp.x / DUN_WIDTH;
	dy = (unsigned)dp.y / DUN_WIDTH;
	static_assert(DBORDERX >= 5 && DBORDERY >= 5, "FindActorPlace expects a large enough border.");
	static_assert(lengthof(CrawlNum) > 5, "FindActorPlace uses CrawlTable/CrawlNum up to radius 5.");
	for (i = 0; i <= 5; i++) {
		cr = &CrawlTable[CrawlNum[i]];
		for (j = (BYTE)*cr; j > 0; j--) {
			tx = dx + *++cr;
			ty = dy + *++cr;
			assert(IN_DUNGEON_AREA(tx, ty));
			if (!PosOkActor(tx, ty) || !PosOkPortal(tx, ty) || !PosOkTrig(tx, ty))
				continue;
			POS32 tp = DungeonToDunPos(tx, ty);
			if (!LineClearPos(sp, tp))
				continue;
			dp = tp;
			return true;
		}
	}
	return false;
}

DEVILUTION_END_NAMESPACE
