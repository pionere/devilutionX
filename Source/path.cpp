/**
 * @file path.cpp
 *
 * Implementation of the path finding algorithms.
 */
#include "all.h"

DEVILUTION_BEGIN_NAMESPACE

#define MAXPATHNODES            128
#define MAXPATH_HEALTH          254

/** Pre-allocated memory to store nodes used by the path finding algorithm. */
static PATHNODE path_nodes[std::min(MAXPATHNODES, UCHAR_MAX)];
/** The index of last used node in path_nodes. */
static unsigned gnLastNodeIdx;
/** A linked list of freed nodes. */
static PATHNODE* pathFreedNodes;
/** A linked list of the A* frontier. */
static PATHNODE* pathFrontNodes;

static DunPathWay dPathWay[MAXDUNX][MAXDUNY] = { };

/** For iterating over the 8 possible movement directions. */
//                       PDIR_N   W   E   S  NW  NE  SE  SW
const int8_t pathxdir[8] = { -1, -1,  1,  1, -1,  0,  1,  0 };
const int8_t pathydir[8] = { -1,  1, -1,  1,  0, -1,  0,  1 };

/** The source and destination subtiles. */
static int gnSx, gnSy;
static int gnDx, gnDy;
/** Maps from facing direction to path-direction. */
const uint8_t dir2pdir[NUM_DIRS] = { PDIR_S, PDIR_SW, PDIR_W, PDIR_NW, PDIR_N, PDIR_NE, PDIR_E, PDIR_SE };

static const int8_t pdir2dir[NUM_DIRS] = { DIR_N, DIR_W, DIR_E, DIR_S, DIR_NW, DIR_NE, DIR_SE, DIR_SW };

/**
 * each step direction is assigned a number like this:
 *       dx
 *     -1 0 1
 *     +-----
 *   -1|5 1 6
 * dy 0|2 0 3
 *    1|8 4 7
 */
//int8_t path_directions[9] = { WALK_N, WALK_NE, WALK_E, WALK_NW, 0, WALK_SE, WALK_W, WALK_SW, WALK_S };
//static int8_t path_directions[9] = { DIR_N, DIR_NE, DIR_E, DIR_NW, DIR_NONE, DIR_SE, DIR_W, DIR_SW, DIR_S };

static void ClearPathWay(int x, int y)
{
	int i;
	if (dPathWay[x][y].pwHealth == 0) return;
	dPathWay[x][y] = { 0, 0, 0 };
	static_assert(lengthof(pathxdir) == lengthof(pathydir), "Mismatching pathdir tables.");
	for (i = 0; i < lengthof(pathxdir); i++) {
		ClearPathWay(x + pathxdir[i], y + pathydir[i]);
	}
}

/**
 * @brief lower bound of the cost to travel from (x,y) to (gnSx,gnSy)
 */
static int PathRemainingCost(int x, int y)
{
	int delta_x = abs(x - gnSx);
	int delta_y = abs(y - gnSy);
#if 0
	if (delta_x < delta_y) {
		std::swap(delta_x, delta_y);
	}
	return std::max(2 * delta_x, 3 * delta_y);
#else
	if (delta_x < delta_y)
		delta_x = delta_y;

	return 2 * delta_x;
#endif
}

static void explore_node(bool (*PosOk)(int, int, int), int PosOkArg, PATHNODE* pPath)
{
	int cx, cy;
	int nx, ny;
	int wc, i;

	cx = pPath->nx;
	cy = pPath->ny;
	wc = pPath->nWalkCost;
	// release the node
	dPathWay[cx][cy].pwNodeRef = 0;
	pPath->nNext = pathFreedNodes;
	pathFreedNodes = pPath;
	// check the neighbours of the node
	static_assert(lengthof(pathxdir) == lengthof(pathydir), "Mismatching pathdir tables.");
	for (i = 0; i < lengthof(pathxdir); i++) {
		nx = cx + pathxdir[i];
		ny = cy + pathydir[i];
		DunPathWay &np = dPathWay[nx][ny];
		int nextWalkCost = wc + (i < 4 ? 3 : 2); // approximate cost (diagonal steps 3, straight steps 2)
		{
			int ps = MAXPATH_HEALTH - nextWalkCost;
			if (ps <= 0 || np.pwHealth >= ps) {
				continue; // cost is too high (underflow or the previous path is better/blocked) -> skip
			}
			// if ((cx != gnDx || cy != gnDy) && !PathWalkable(cx, cy, i)) {
			if (wc != 0 && !PathWalkable(cx, cy, i)) {
				continue; // not coming from the destination and the path is not walkable -> skip
			}
			if (np.pwHealth == 0 && /*(nx != gnSx || ny != gnSy) &&*/ !PosOk(PosOkArg, nx, ny)) {
				// assert(nx != gnSx || ny != gnSy);
				np.pwHealth = 0xFFFF; // not tested(, not going to the source) and the subtile is not accessible -> keep this info and skip
				continue;
			}
			np.pwHealth = ps;
		}
		np.pwDir = i;
		PATHNODE* nNode;
		if (np.pwNodeRef != 0) {
			// node is on the frontier -> update if necessary
			nNode = &path_nodes[np.pwNodeRef - 1];
			// assert(nextWalkCost < nNode->nWalkCost);
			nNode->nPathCost += nextWalkCost - nNode->nWalkCost;
		} else {
			// new (or revisited) node -> add new entry to the frontier
			nNode = pathFreedNodes;
			if (nNode == NULL) {
				// no available node for reuse -> 'allocate' a new one
				if (gnLastNodeIdx == lengthof(path_nodes) - 1) {
					break;
				}
				nNode = &path_nodes[++gnLastNodeIdx];
			} else {
				// reuse previous node
				pathFreedNodes = nNode->nNext;
			}
			np.pwNodeRef = (((size_t)nNode - (size_t)&path_nodes[0]) / sizeof(path_nodes[0])) + 1;
			nNode->nx = nx;
			nNode->ny = ny;
			nNode->nPathCost = nextWalkCost + PathRemainingCost(nx, ny);
			// insert pPath into the frontier
			nNode->nNext = pathFrontNodes;
			pathFrontNodes = nNode;
		}
		nNode->nWalkCost = nextWalkCost;
	}
}

/**
 * @brief get the next node on the A* frontier to explore (estimated to be closest to the goal)
 */
static PATHNODE* PathPopNode()
{
	PATHNODE* prevNode = NULL;
	PATHNODE* result = pathFrontNodes;
	if (result != NULL) {
		PATHNODE* res = result;
		PATHNODE* pNode;
		while (true) {
			pNode = res;
			res = res->nNext;
			if (res == NULL) {
				break;
			}
			if (res->nPathCost < result->nPathCost) {
				result = res;
				prevNode = pNode;
			}
		}

		if (prevNode == NULL) {
			pathFrontNodes = result->nNext;
		} else {
			prevNode->nNext = result->nNext;
		}
	}
	return result;
}

/**
 * find the shortest path from (sp) to (dp), using PosOk(PosOkArg,x,y) to
 * check that each step is a valid position. Store the step direction in path.
 * @return the length of the path or -1 if there is none and the direction to go
 */
PathResult FindPath(bool (*PosOk)(int, int, int), int PosOkArg, POS32 sp, POS32 dp, bool endspace)
{
	PATHNODE* currNode;
	int sx, sy, dx, dy, i, pathDir;

	sx = (unsigned)sp.x / DUN_WIDTH;
	sy = (unsigned)sp.y / DUN_WIDTH;
	dx = (unsigned)dp.x / DUN_WIDTH;
	dy = (unsigned)dp.y / DUN_WIDTH;

	gnSx = sx;
	gnSy = sy;
	gnDx = dx;
	gnDy = dy;
	i = PathRemainingCost(dx, dy);
	// handle simple case
	if (i == 0 || (!endspace && i <= 3)) {
		return { 0, DIR_NONE }; // target and the destination is the same
	}
	if (endspace && !(PosOk(PosOkArg, dx, dy ))) {
		return { -1, 0 }; // target is not reachable
	}
	currNode = &path_nodes[0];
	currNode->nx = dx;
	currNode->ny = dy;
	currNode->nWalkCost = 0;
//	currNode->nPathCost = i; -- unused
//	currNode->nNext = NULL;  -- unused
	dPathWay[dx][dy] = { MAXPATH_HEALTH, 1, 0 };
	// A* search until we find (sx,sy) or fail
	while (true) {
		explore_node(PosOk, PosOkArg, currNode);
		currNode = PathPopNode();
		if (currNode == NULL) {
			i = -1; // frontier is empty, no path!
			break;
		}
		//if (currNode->nx == gnSx && currNode->ny == gnSy) {
		if (currNode->nPathCost == currNode->nWalkCost) {
			// reached the end, success!
			// assert(currNode->nx == sx && currNode->ny == sy);
			pathDir = OPPOSITE(pdir2dir[dPathWay[currNode->nx][currNode->ny].pwDir]);
			i = currNode->nWalkCost;
			break;
		}
	}
	// cleanup the memory
	ClearPathWay(dx, dy);
	pathFreedNodes = NULL;
	pathFrontNodes = NULL;
	gnLastNodeIdx = 0;

	return { i, pathDir };
}

/**
 * @brief check if stepping from (sx,sy) to (dx,dy) cuts a corner.
 *
 * If you step from A to B, both Xs need to be clear:
 *
 *  AX
 *  XB
 *
 *  @return true if step is allowed
 */
/*bool PathWalkable(int sx, int sy, int dx, int dy)
{
	bool rv = true;

	switch (path_directions[3 * (dy - sy) + 3 - sx + 1 + dx]) {
	case WALK_N:
		rv = !nSolidTable[dPiece[dx][dy + 1]] && !nSolidTable[dPiece[dx + 1][dy]];
		break;
	case WALK_E:
		rv = !nSolidTable[dPiece[dx][dy + 1]] && !nSolidTable[dPiece[dx - 1][dy]];
		break;
	case WALK_S:
		rv = !nSolidTable[dPiece[dx][dy - 1]] && !nSolidTable[dPiece[dx - 1][dy]];
		break;
	case WALK_W:
		rv = !nSolidTable[dPiece[dx + 1][dy]] && !nSolidTable[dPiece[dx][dy - 1]];
		break;
	}
	return rv;
}*/
bool PathWalkable(int sx, int sy, int pdir)
{
	bool rv = true;
	static_assert(DBORDERX >= 1 && DBORDERY >= 1, "PathWalkable expects a large enough border.");
	switch (pdir) {
	case PDIR_N:
		rv = !(nSolidTable[dPiece[sx - 1][sy]] | nSolidTable[dPiece[sx][sy - 1]]);
		break;
	case PDIR_E:
		rv = !(nSolidTable[dPiece[sx + 1][sy]] | nSolidTable[dPiece[sx][sy - 1]]);
		break;
	case PDIR_S:
		rv = !(nSolidTable[dPiece[sx + 1][sy]] | nSolidTable[dPiece[sx][sy + 1]]);
		break;
	case PDIR_W:
		rv = !(nSolidTable[dPiece[sx][sy + 1]] | nSolidTable[dPiece[sx - 1][sy]]);
		break;
	}
	return rv;
}

DEVILUTION_END_NAMESPACE
