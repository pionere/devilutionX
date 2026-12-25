/**
 * @file monstdat.h
 *
 * Interface of all monster data.
 */
#ifndef __MONSTDAT_H__
#define __MONSTDAT_H__

DEVILUTION_BEGIN_NAMESPACE

#ifdef __cplusplus
extern "C" {
#endif

/** Base monster level to calculate hp, xp and damage of the monster. */
#define MON_BASE_LEVEL 32

/** Base minion level. */
#define MINION_BASE_LEVEL 12

extern const MonsterData monsterdata[NUM_MTYPES];
extern const MonFileData monfiledata[NUM_MOFILE];
extern const BYTE MonstConvTbl[128];
extern const UniqMonData uniqMonData[NUM_UMTYPES];
extern const MinionMonData minionMonData[NUM_MMTYPES];

#ifdef __cplusplus
}
#endif

DEVILUTION_END_NAMESPACE

#endif /* __MONSTDAT_H__ */
