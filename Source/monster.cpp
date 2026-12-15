/**
 * @file monster.cpp
 *
 * Implementation of monster functionality, AI, actions, spawning, loading, etc.
 */
#include "all.h"
#include "monstai.h"

DEVILUTION_BEGIN_NAMESPACE

#define WORK_LVLMTYPE (MAX_LVLMTYPES - 1)

/* Limit the number of monsters to be placed. */
int totalmonsters;
/* Limit the number of (scattered) monster-types on the current level by the required resources (In CRYPT the values are not valid). */
static int monstimgtot;
/* Number of active monsters on the current level (minions are considered active). */
int nummonsters;
/* The data of the monsters on the current level. */
MonsterStruct monsters[MAXMONSTERS];
/* Monster types on the current level. */
MapMonData mapMonTypes[MAX_LVLMTYPES];
/* The number of monster types on the current level. */
int nummtypes;

static_assert(MAX_LVLMTYPES <= UCHAR_MAX, "Monster-type indices are stored in a BYTE fields.");
/* The number of monster types scattered on the current level. */
BYTE numScaTypes;
/* The number of skeleton-monster types on the current level. */
BYTE numSkelTypes;
/* The number of goat-monster types on the current level. */
BYTE numGoatTypes;
/* Scattered monster types on the current level. */
BYTE mapScaTypes[MAX_LVLMTYPES];
/* Skeleton-monster types on the current level. */
BYTE mapSkelTypes[MAX_LVLMTYPES];
/* Goat-monster types on the current level. */
BYTE mapGoatTypes[MAX_LVLMTYPES];

/* The animations of the unique monsters on the current level. */
static BYTE* uniqAnimData[MAX_LVLMUNIQS][NUM_MON_ANIM];
static MonAnimStruct uniqAnims[MAX_LVLMUNIQS][NUM_MON_ANIM];
/* The number of unique monsters on the current level. */
static BYTE numUniqAnims;

/** 'leader' of monsters without leaders. */
static_assert(MAXMONSTERS <= UCHAR_MAX, "Leader of monsters are stored in a BYTE field.");
#define MON_NO_LEADER MAXMONSTERS

/** Light radius of unique monsters */
#define MON_LIGHTRAD 7

/** Maximum distance of the pack-monster from its leader. */
#define MON_PACK_DISTANCE 3

/** Number of the monsters in packs. */
#define MON_PACK_SIZE 9

/** Minimum tick delay between steps if the walk is not continuous. */
#define MON_WALK_DELAY 20

/** Check if the monster just finished a WALK (STAND_PREV_MODE, STAND_TICK)*/
#define MON_JUST_WALKED (mon->_mVar1 == MM_WALK && mon->_mVar2 == 0)

/** Standard MAI check if the monster has other things to do. */
#define MON_ACTIVE (mon->_mmode != MM_STAND)
/** Standard MAI check if the monster is (not) 'disturbed'. */
#define MON_RELAXED (mon->_msquelch < SQUELCH_LOW)
/** Standard MAI check if the monster has a set enemy. */
#define MON_HAS_ENEMY (mon->_menemy != 0)

/** Maps from walking path step to facing direction. */
//const int8_t walk2dir[9] = { 0, DIR_NE, DIR_NW, DIR_SE, DIR_SW, DIR_N, DIR_E, DIR_S, DIR_W };

/* data */

/** Maps from monster action to monster animation letter. */
static const char animletter[NUM_MON_ANIM] = { 'n', 'w', 'a', 'h', 'd', 's' };
/** Maps from direction to delta X-offset. */
const int offset_x[NUM_DIRS] = { 1, 0, -1, -1, -1, 0, 1, 1 };
/** Maps from direction to delta Y-offset. */
const int offset_y[NUM_DIRS] = { 1, 1, 1, 0, -1, -1, -1, 0 };

/**
 * Maps from monster AI ID to monster AI function.
 * Notable quirks of MAI functions:
 * - lastx/y must be set when a monster is 'alerted' the first time (squelch is set from zero to non-zero)
 * - if the monster is active, the function/monster must do something otherwise the enemy might not get updated
 * - can not rely on dLight, because it might not be in sync in multiplayer games
 */
static void (*const AiProc[])(int i) = {
	// clang-format off
/*AI_ZOMBIE*/       &MAI_Zombie,
/*AI_FAT*/          &MAI_Fat,
/*AI_SKELSD*/       &MAI_SkelSd,
/*AI_SKELBOW*/      &MAI_SkelBow,
/*AI_SCAV*/         &MAI_Scav,
/*AI_RHINO*/        &MAI_Rhino,
/*AI_ROUND*/        &MAI_Round,
/*AI_RANGED*/       &MAI_Ranged,
/*AI_FALLEN*/       &MAI_Fallen,
/*AI_ROUNDRANGED*/  &MAI_RoundRanged,
/*AI_SKELKING*/     &MAI_SkelKing,
/*AI_BAT*/          &MAI_Bat,
/*AI_GARG*/         &MAI_Garg,
/*AI_CLEAVER*/      &MAI_Cleaver,
/*AI_SNEAK*/        &MAI_Sneak,
/*AI_FIREMAN*///    &MAI_Fireman,
/*AI_GARBUD*/       &MAI_Garbud,
/*AI_FOLLOW*/       &MAI_Follow,
/*AI_GOLUM*/        &MAI_Golem,
/*AI_BLDGOLUM*/     &MAI_BldGolem,
/*AI_MINIONAX*/     &MAI_MinionAx,
/*AI_MINIONBW*/     &MAI_MinionBw,
/*AI_ZHAR*/         &MAI_Zhar,
/*AI_SNOTSPIL*/     &MAI_SnotSpil,
/*AI_SNAKE*/        &MAI_Snake,
/*AI_COUNSLR*/      &MAI_Counselor,
/*AI_MAGE*/         &MAI_Mage,
/*AI_ROUNDRANGED2*/ &MAI_RoundRanged2,
/*AI_LAZARUS*/      &MAI_Lazarus,
/*AI_LAZHELP*/      &MAI_Lazhelp,
/*AI_LACHDAN*/      &MAI_Lachdanan,
/*AI_WARLORD*/      &MAI_Warlord,
/*AI_CLOSER*/       &MAI_Closer,
#ifdef HELLFIRE
/*AI_HORKDMN*/      &MAI_Horkdemon,
#endif
	// clang-format on
};

static inline void InitMonsterTRN(MonAnimStruct (&anims)[NUM_MON_ANIM], BYTE transFile)
{
	int i, j;
	const MonAnimStruct* as;
	BYTE trn[NUM_COLORS];

	if (LoadTrnWithMem(transFile, trn)) {
		for (i = 0; i < NUM_MON_ANIM; i++) {
			as = &anims[i];
			if (as->maFrames > 0) {
				for (j = 0; j < lengthof(as->maAnimData); j++) {
					if (j != 0 && (as->maAnimData[j] == as->maAnimData[0])) continue; // apply trn only once to unidirectional/incomplete animations
					Cl2ApplyTrans(as->maAnimData[j], trn);
				}
			}
		}
	}
}

static void InitMonsterGFX(int midx)
{
	MapMonData* cmon;
	const MonFileData* mfdata;
	int mtype, anim, i;
	char strBuff[DATA_ARCHIVE_MAX_PATH];
	BYTE* celBuf;

	cmon = &mapMonTypes[midx];
	mfdata = &monfiledata[cmon->cmFileNum];
	cmon->cmAFNum = mfdata->moAFNum;
	cmon->cmAFNum2 = mfdata->moAFNum2;
	cmon->cmAFLen = mfdata->moAFLen;
	cmon->cmAFLen2 = mfdata->moAFLen2;

	mtype = cmon->cmType;
	auto& monAnims = cmon->cmAnims;
	// static_assert(lengthof(animletter) == lengthof(monsterdata[0].maFrames), "");
	for (anim = 0; anim < NUM_MON_ANIM; anim++) {
		monAnims[anim].maFrames = monAnims[anim].maFrameLen = mfdata->moAnimFrameLen[anim];
		if (mfdata->moAnimFrameLen[anim] > 0) {
			snprintf(strBuff, sizeof(strBuff), mfdata->moGfxFile, animletter[anim]);

			celBuf = LoadFileInMem(strBuff);
			assert(cmon->cmAnimData[anim] == NULL);
			cmon->cmAnimData[anim] = celBuf;

			LoadFrameGroups(celBuf, const_cast<const BYTE*(&)[8]>(monAnims[anim].maAnimData));
			auto animLen = LOAD_LE32(monAnims[anim].maAnimData[0]);
			for (i = 1; i < lengthof(monAnims[anim].maAnimData); i++) {
				if (LOAD_LE32(monAnims[anim].maAnimData[i]) != animLen) {
					// overwrite unidirectional/incomplete animations
					monAnims[anim].maAnimData[i] = monAnims[anim].maAnimData[0];
				}
			}
			monAnims[anim].maFrames = animLen;
#if !USE_PATCH
			if (cmon->cmFileNum == MOFILE_ACID && anim == MA_DEATH) {
				monAnims[anim].maFrames = 24 - 8;
			}
			if (cmon->cmFileNum == MOFILE_MAGMA && anim == MA_WALK) {
				monAnims[anim].maFrames = 14 - 4;
			}
			if (cmon->cmFileNum == MOFILE_SCAV && anim == MA_GOTHIT) {
				monAnims[anim].maFrames =  8 - 2;
			}
			if (cmon->cmFileNum == MOFILE_SKING && anim == MA_SPECIAL) {
				monAnims[anim].maFrames = 12 - 6;
			}
			if (cmon->cmFileNum == MOFILE_SKING && anim == MA_WALK) {
				monAnims[anim].maFrames =  8 - 2;
			}
			if (cmon->cmFileNum == MOFILE_SNAKE && anim == MA_GOTHIT) {
				monAnims[anim].maFrames =  6 - 1;
			}
			if (cmon->cmFileNum == MOFILE_SKELBW && anim == MA_DEATH) {
				monAnims[anim].maFrames = 16 - 3;
			}
#ifdef HELLFIRE
			if (cmon->cmFileNum == MOFILE_UNRAV && anim == MA_ATTACK) {
				monAnims[anim].maFrames = 18 - 6;
			}
#endif
#endif
		}
	}

	//if (monsterdata[mtype].mTransFile != NULL) {
		InitMonsterTRN(monAnims, monsterdata[mtype].mTransFile);
	//}
	// assert(monAnims[MA_WALK].maFrameLen == 1);
	i = monAnims[MA_WALK].maFrames;
	cmon->cmMaxVelo = i != 0 ? DUN_WIDTH / i : 0;
	// assert(monAnims[0].maFrameLen != 0);
	cmon->cmAnimWidth = Cl2Width(monAnims[0].maAnimData[0]);
	// cmon->cmXOffset = (cmon->cmAnimWidth - TILE_WIDTH) >> 1;
}

static void InitMonsterMis(int type, const MonsterAI ai)
{
	static_assert(sizeof(ai) <= sizeof(size_t), "Pass ai by reference to InitMonsterMis");
#ifdef HELLFIRE
	if ((type >= MT_NACID && type <= MT_XACID) || type == MT_SPIDLORD)
#else
	if (type >= MT_NACID && type <= MT_XACID)
#endif
		InitMissileGFX(MIS_ACIDPUD);
	if (ai.aiType == AI_RANGED || ai.aiType == AI_ROUNDRANGED || ai.aiType == AI_ROUNDRANGED2 || ai.aiType == AI_COUNSLR || ai.aiType == AI_MAGE) {
		if (ai.aiType == AI_MAGE) {
			InitMissileGFX(MIS_MAGE);
		}
		// if (ai.aiType == AI_COUNSLR || ai.aiType == AI_MAGE) {
		//	InitMissileGFX(MIS_FLASH);
		// }
		InitMissileGFX(ai.aiParam1);
	// } else if (ai.aiType == AI_SKELBOW) {
	//	InitMissileGFX(MIS_ARROW);
	// } else if (ai.aiType == AI_FALLEN) {
	//	InitMissileGFX(MIS_CTA);
	// } else if (ai.aiType == AI_BAT) {
	//	InitMissileGFX(MIS_LIGHTNING);
	// } else if (ai.aiType == AI_FIREMAN) {
	//	InitMissileGFX(MIS_KRULL);
#ifdef HELLFIRE
	} else if (ai.aiType == AI_HORKDMN) {
		InitMissileGFX(MIS_HORKDMN);
#endif
	}
}

static void InitMonsterStats(int midx)
{
	MapMonData* cmon;
	const MonsterData* mdata;
	unsigned baseLvl, lvlBonus, monLvl;

	cmon = &mapMonTypes[midx];

	mdata = &monsterdata[cmon->cmType];

	cmon->cmName = mdata->mName;
	cmon->cmFileNum = mdata->moFileNum;
	cmon->cmLevel = mdata->mLevel;
	cmon->cmSelFlag = mdata->mSelFlag;
	cmon->cmAI = mdata->mAI;
	cmon->cmFlags = mdata->mFlags;
	cmon->cmHit = mdata->mHit;
	cmon->cmMinDamage = mdata->mMinDamage;
	cmon->cmMaxDamage = mdata->mMaxDamage;
	cmon->cmHit2 = mdata->mHit2;
	cmon->cmMinDamage2 = mdata->mMinDamage2;
	cmon->cmMaxDamage2 = mdata->mMaxDamage2;
	cmon->cmMagic = mdata->mMagic;
	cmon->cmArmorClass = mdata->mArmorClass;
	cmon->cmEvasion = mdata->mEvasion;
	cmon->cmMagicRes = mdata->mMagicRes;
	cmon->cmExp = mdata->mExp;
	cmon->cmMinHP = mdata->mMinHP;
	cmon->cmMaxHP = mdata->mMaxHP;

	lvlBonus = currLvl._dLevelBonus;
	cmon->cmAI.aiInt += lvlBonus / 16;

	cmon->cmHit += lvlBonus * 5 / 2;
	cmon->cmHit2 += lvlBonus * 5 / 2;
	cmon->cmMagic += lvlBonus * 5 / 2;
	cmon->cmEvasion += lvlBonus * 5 / 2;
	cmon->cmArmorClass += lvlBonus * 5 / 2;

	baseLvl = cmon->cmLevel;
	monLvl = baseLvl + lvlBonus;
	cmon->cmLevel = monLvl;
	cmon->cmMinHP = monLvl * cmon->cmMinHP / baseLvl;
	cmon->cmMaxHP = monLvl * cmon->cmMaxHP / baseLvl;
	cmon->cmExp = monLvl * cmon->cmExp / baseLvl;
	cmon->cmMinDamage = monLvl * cmon->cmMinDamage / baseLvl;
	cmon->cmMaxDamage = monLvl * cmon->cmMaxDamage / baseLvl;
	cmon->cmMinDamage2 = monLvl * cmon->cmMinDamage2 / baseLvl;
	cmon->cmMaxDamage2 = monLvl * cmon->cmMaxDamage2 / baseLvl;

	if (gnDifficulty == DIFF_NIGHTMARE) {
		/*cmon->cmMinHP = 3 * cmon->cmMinHP / 2;
		cmon->cmMaxHP = 3 * cmon->cmMaxHP / 2;
		cmon->cmExp = 3 * cmon->cmExp / 2;
		cmon->cmMinDamage = 3 * cmon->cmMinDamage / 2;
		cmon->cmMaxDamage = 3 * cmon->cmMaxDamage / 2;
		cmon->cmMinDamage2 = 3 * cmon->cmMinDamage2 / 2;
		cmon->cmMaxDamage2 = 3 * cmon->cmMaxDamage2 / 2;
		cmon->cmHit += NIGHTMARE_TO_HIT_BONUS;
		cmon->cmMagic += NIGHTMARE_MAGIC_BONUS;
		cmon->cmHit2 += NIGHTMARE_TO_HIT_BONUS;
		cmon->cmArmorClass += NIGHTMARE_AC_BONUS;
		cmon->cmEvasion += NIGHTMARE_EVASION_BONUS;*/
	} else if (gnDifficulty == DIFF_HELL) {
		/*cmon->cmMinHP *= 2;
		cmon->cmMaxHP *= 2;
		cmon->cmExp *= 2;
		cmon->cmMinDamage2 *= 2;
		cmon->cmMaxDamage2 *= 2;
		cmon->cmHit += HELL_TO_HIT_BONUS;
		cmon->cmMagic += HELL_MAGIC_BONUS;
		cmon->cmHit2 += HELL_TO_HIT_BONUS;
		cmon->cmArmorClass += HELL_AC_BONUS;
		cmon->cmEvasion += HELL_EVASION_BONUS;*/
		cmon->cmMagicRes = monsterdata[cmon->cmType].mMagicRes2;
	}

	int mpl = currLvl._dLevelPlyrs;
	// assert(mpl != 0);
	mpl++;
	cmon->cmMinHP = (cmon->cmMinHP * mpl) >> 1;
	cmon->cmMaxHP = (cmon->cmMaxHP * mpl) >> 1;
	cmon->cmExp = (cmon->cmExp * mpl) >> 1;

	InitMonsterMis(cmon->cmType, cmon->cmAI);
}

static bool IsSkel(int mt)
{
	return (mt >= MT_WSKELAX && mt <= MT_XSKELAX)
	    || (mt >= MT_WSKELBW && mt <= MT_XSKELBW)
	    || (mt >= MT_WSKELSD && mt <= MT_XSKELSD);
}

static bool IsGoat(int mt)
{
	return (mt >= MT_NGOATMC && mt <= MT_GGOATMC)
	    || (mt >= MT_NGOATBW && mt <= MT_GGOATBW);
}

static int AddMonsterType(int type, BOOL scatter)
{
	int i;

	for (i = 0; i < nummtypes && mapMonTypes[i].cmType != type; i++)
		;

	if (i == nummtypes) {
		nummtypes++;
		assert(nummtypes <= MAX_LVLMTYPES);
		if (IsGoat(type)) {
			mapGoatTypes[numGoatTypes] = i;
			numGoatTypes++;
		}
		if (IsSkel(type)) {
			mapSkelTypes[numSkelTypes] = i;
			numSkelTypes++;
		}
		mapMonTypes[i].cmType = type;
		mapMonTypes[i].cmPlaceScatter = FALSE;
		InitMonsterStats(i); // init stats first because InitMonsterGFX depends on it (cmFileNum)
		InitMonsterGFX(i);
		InitMonsterSFX(i);
	}

	if (scatter && !mapMonTypes[i].cmPlaceScatter) {
		mapScaTypes[numScaTypes] = i;
		numScaTypes++;
		mapMonTypes[i].cmPlaceScatter = TRUE;
		monstimgtot -= monfiledata[monsterdata[type].moFileNum].moImage;
	}

	return i;
}

void InitLvlMonsters()
{
	int i;

	nummtypes = 0;
	numScaTypes = 0;
	numSkelTypes = 0;
	numGoatTypes = 0;
	numUniqAnims = 0;
	monstimgtot = MAX_LVLMIMAGE;
	totalmonsters = MAXMONSTERS;

	// reset monsters
	for (i = 0; i < MAXMONSTERS; i++) {
		monsters[i]._mmode = i < MAX_MINIONS ? MM_RESERVED : MM_UNUSED;
		// reset squelch value to simplify MonFallenFear, sync_all_monsters and LevelDeltaExport
		monsters[i]._msquelch = 0;
		// reset _mMTidx value to simplify SyncMonsterAnim (loadsave.cpp)
		monsters[i]._mMTidx = 0;
		monsters[i]._mMType = 0;
		monsters[i]._mMLevel = 0;
		monsters[i]._mgoal = MGOAL_NORMAL;
		// reset _muniqtype value to simplify SyncMonsterAnim (loadsave.cpp)
		// reset _muniqanim to simplify InitTownerInfo (towner.cpp)
		// reset _mNameColor to simplify InitTownerInfo (towner.cpp)
		// reset _mlid value to simplify SyncMonstersLight (loadsave.cpp), DeltaLoadLevel, SummonMonster and InitTownerInfo (towner.cpp)
		monsters[i]._muniqtype = 0;
		monsters[i]._muniqanim = 0;
		monsters[i]._mNameColor = COL_WHITE;
		monsters[i]._mlid = NO_LIGHT;
		// reset _mleaderflag value to simplify GroupUnity
		// monsters[i]._mleader = MON_NO_LEADER;
		// monsters[i]._mleaderflag = MLEADER_NONE;
		// monsters[i]._mpacksize = 0;
		// monsters[i]._mvid = NO_VISION;
	}
	// skip minions
	nummonsters = MAX_MINIONS;
}

void GetLevelMTypes()
{
	int i, mtype;
	int montypes[lengthof(AllLevels[0].dMonTypes)];
	const LevelData* lds;
	BYTE lvl;

	int nt; // number of types

	lvl = currLvl._dLevelIdx;
	//if (!currLvl._dSetLvl) {
#ifdef HELLFIRE
		if (lvl == uniqMonData[UMT_HORKDMN].muLevelIdx - 1)
			AddMonsterType(MT_HORKSPWN, TRUE);
		if (lvl == uniqMonData[UMT_HORKDMN].muLevelIdx) {
			AddMonsterType(MT_HORKSPWN, TRUE);
			AddMonsterType(uniqMonData[UMT_HORKDMN].mtype, FALSE);
		}
		if (lvl == uniqMonData[UMT_DEFILER].muLevelIdx)
			AddMonsterType(uniqMonData[UMT_DEFILER].mtype, FALSE);
		if (lvl == DLV_CRYPT4) {
			// AddMonsterType(uniqMonData[UMT_NAKRUL].mtype, FALSE);
		}
#endif
		//if (QuestStatus(Q_BUTCHER))
		//	AddMonsterType(uniqMonData[UMT_BUTCHER].mtype, FALSE);
		if (lvl == uniqMonData[UMT_GARBUD].muLevelIdx && quests[Q_GARBUD]._qactive != QUEST_NOTAVAIL)
			AddMonsterType(uniqMonData[UMT_GARBUD].mtype, FALSE);
		if (lvl == uniqMonData[UMT_ZHAR].muLevelIdx && quests[Q_ZHAR]._qactive != QUEST_NOTAVAIL)
			AddMonsterType(uniqMonData[UMT_ZHAR].mtype, FALSE);
		if (lvl == uniqMonData[UMT_ZAMPHIR].muLevelIdx && quests[Q_MUSHROOM]._qactive != QUEST_NOTAVAIL)
			AddMonsterType(uniqMonData[UMT_ZAMPHIR].mtype, FALSE);
		//if (QuestStatus(Q_BANNER)) {
		//	AddMonsterType(uniqMonData[UMT_SNOTSPIL].mtype, FALSE);
		//	// AddMonsterType(MT_NFAT, FALSE);
		//}
		//if (QuestStatus(Q_ANVIL)) {
		//	AddMonsterType(MT_GGOATBW, FALSE);
		//	AddMonsterType(MT_DRHINO, FALSE);
		//}
		//if (QuestStatus(Q_BLIND)) {
		//	AddMonsterType(MT_YSNEAK, FALSE);
		//}
		//if (QuestStatus(Q_BLOOD)) {
		//	AddMonsterType(MT_NRHINO, FALSE);
		//}
		if (lvl == uniqMonData[UMT_LACHDAN].muLevelIdx && quests[Q_VEIL]._qactive != QUEST_NOTAVAIL)
			AddMonsterType(uniqMonData[UMT_LACHDAN].mtype, TRUE);
		if (lvl == questlist[Q_WARLORD]._qdlvl && quests[Q_WARLORD]._qactive != QUEST_NOTAVAIL)
			AddMonsterType(uniqMonData[UMT_WARLORD].mtype, TRUE);
		//if (QuestStatus(Q_BETRAYER) && IsMultiGame) {
		//if (currLvl._dLevelIdx == questlist[Q_BETRAYER]._qdlvl && IsMultiGame) {
		//	AddMonsterType(uniqMonData[UMT_LAZARUS].mtype, FALSE);
		//	AddMonsterType(uniqMonData[UMT_RED_VEX].mtype, FALSE);
		//  assert(uniqMonData[UMT_RED_VEX].mtype == uniqMonData[UMT_BLACKJADE].mtype);
		//}
		lvl = currLvl._dLevelNum;
		if (lvl == DLV_HELL4) {
			AddMonsterType(MT_BMAGE, TRUE);
			AddMonsterType(MT_GBLACK, TRUE);
			// AddMonsterType(MT_NBLACK, FALSE);
			// AddMonsterType(uniqMonData[UMT_DIABLO].mtype, FALSE);
			// return;
		}
#ifdef HELLFIRE
		if (lvl == DLV_CRYPT4) {
			AddMonsterType(MT_ARCHLICH, TRUE);
		}
#endif
		lds = &AllLevels[lvl];
		for (nt = 0; nt < lengthof(lds->dMonTypes); nt++) {
			mtype = lds->dMonTypes[nt];
			if (mtype == MT_INVALID)
				break;
			montypes[nt] = mtype;
		}

		while (monstimgtot > 0/* && nummtypes < MAX_LVLMTYPES*/) { // nummtypes test is pointless, because PlaceSetMapMonsters can break it anyway...
			for (i = 0; i < nt; ) {
				if (monfiledata[monsterdata[montypes[i]].moFileNum].moImage > monstimgtot) {
					montypes[i] = montypes[--nt];
					continue;
				}

				i++;
			}

			if (nt == 0)
				break;

			i = random_low(88, nt);
			AddMonsterType(montypes[i], TRUE);
			montypes[i] = montypes[--nt];
		}
	//} else {
	//	if (lvl == SL_SKELKING) {
	//		AddMonsterType(uniqMonData[UMT_SKELKING].mtype, FALSE);
	//	} else if (lvl == SL_VILEBETRAYER) {
	//		AddMonsterType(uniqMonData[UMT_LAZARUS].mtype, FALSE);
	//		AddMonsterType(uniqMonData[UMT_RED_VEX].mtype, FALSE);
	//		assert(uniqMonData[UMT_RED_VEX].mtype == uniqMonData[UMT_BLACKJADE].mtype);
	//	}
	//}
}

static void InitMonster(int mnum, int dir, int mtidx, POS32 pos)
{
	MapMonData* cmon = &mapMonTypes[mtidx];
	MonsterStruct* mon = &monsters[mnum];

	mon->_mMTidx = mtidx;
	mon->_mdir = dir;
	SetMonsterPos(mnum, pos);
	/*mon->_mType = cmon->cmType;
	mon->_mFileNum = cmon->cmFileNum;
	mon->_mLevel = cmon->cmLevel;
	mon->_mSelFlag = cmon->cmSelFlag;
	mon->_mName = cmon->cmName;
	mon->_mAI = cmon->cmAI; // aiType, aiInt, aiParam1, aiParam2
	mon->_mBaseFlags = cmon->cmFlags;
	mon->_mHit = cmon->cmHit;
	mon->_mMinDamage = cmon->cmMinDamage;
	mon->_mMaxDamage = cmon->cmMaxDamage;
	mon->_mHit2 = cmon->cmHit2;
	mon->_mMinDamage2 = cmon->cmMinDamage2;
	mon->_mMaxDamage2 = cmon->cmMaxDamage2;
	mon->_mMagic = cmon->cmMagic;
	mon->_mArmorClass = cmon->cmArmorClass;
	mon->_mEvasion = cmon->cmEvasion;
	mon->_mMagicRes = cmon->cmMagicRes;
	mon->_mAlign_1 = cmon->cmAlign_1;
	mon->_mExp = cmon->cmExp;
	mon->_mAFNum = cmon->cmAFNum;
	mon->_mAFNum2 = cmon->cmAFNum2;
	mon->_mAFLen = cmon->cmAFLen;
	mon->_mAFLen2 = cmon->cmAFLen2;
	mon->_mMaxVelo = cmon->cmMaxVelo;
	mon->_mAnimWidth = cmon->cmAnimWidth;
	mon->_mAnimXOffset = cmon->cmXOffset;*/
	static_assert(offsetof(MapMonData, cmAnimWidth) > offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance I.");
	static_assert(((offsetof(MapMonData, cmAnimWidth) - offsetof(MapMonData, cmType) + sizeof(cmon->cmAnimWidth)) % 4) == 0, "InitMonster uses DWORD-memcpy to optimize performance III.");
	static_assert(offsetof(MonsterStruct, _mFileNum) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmFileNum) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance IV.");
	static_assert(offsetof(MonsterStruct, _mLevel) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmLevel) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance Va.");
	static_assert(offsetof(MonsterStruct, _mSelFlag) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmSelFlag) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance Vb.");
	static_assert(offsetof(MonsterStruct, _mName) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmName) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance IIIb.");
	static_assert(offsetof(MonsterStruct, _mAI) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAI) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance VI.");
	static_assert(offsetof(MonsterStruct, _mBaseFlags) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmFlags) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance VII.");
	static_assert(offsetof(MonsterStruct, _mHit) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmHit) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance VIII.");
	static_assert(offsetof(MonsterStruct, _mMinDamage) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMinDamage) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance IX.");
	static_assert(offsetof(MonsterStruct, _mMaxDamage) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMaxDamage) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance X.");
	static_assert(offsetof(MonsterStruct, _mHit2) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmHit2) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XI.");
	static_assert(offsetof(MonsterStruct, _mMinDamage2) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMinDamage2) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XII.");
	static_assert(offsetof(MonsterStruct, _mMaxDamage2) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMaxDamage2) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XIII.");
	static_assert(offsetof(MonsterStruct, _mMagic) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMagic) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XIV.");
	static_assert(offsetof(MonsterStruct, _mArmorClass) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmArmorClass) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XVI.");
	static_assert(offsetof(MonsterStruct, _mEvasion) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmEvasion) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XVII.");
	static_assert(offsetof(MonsterStruct, _mMagicRes) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmMagicRes) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XVIII.");
	static_assert(offsetof(MonsterStruct, _mExp) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmExp) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XX.");
	static_assert(offsetof(MonsterStruct, _mAFNum) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAFNum) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXIVa.");
	static_assert(offsetof(MonsterStruct, _mAFNum2) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAFNum2) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXIVb.");
	static_assert(offsetof(MonsterStruct, _mAFLen) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAFLen) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXVa.");
	static_assert(offsetof(MonsterStruct, _mAFLen2) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAFLen2) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXVb.");
	static_assert(offsetof(MonsterStruct, _mAnimWidth) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmAnimWidth) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXII.");
	// static_assert(offsetof(MonsterStruct, _mAnimXOffset) - offsetof(MonsterStruct, _mType) == offsetof(MapMonData, cmXOffset) - offsetof(MapMonData, cmType), "InitMonster uses DWORD-memcpy to optimize performance XXIII.");
	memcpy(&mon->_mType, &cmon->cmType, offsetof(MapMonData, cmAnimWidth) - offsetof(MapMonData, cmType) + sizeof(cmon->cmAnimWidth));
	mon->_mFlags = mon->_mBaseFlags;
	mon->_mhitpoints = mon->_mmaxhp = RandRange(cmon->cmMinHP, cmon->cmMaxHP) << 6;
	mon->_mAnims = cmon->cmAnims;
	mon->_mAnimData = cmon->cmAnims[MA_STAND].maAnimData[dir];
	mon->_mAnimFrameLen = cmon->cmAnims[MA_STAND].maFrameLen;
	mon->_mAnimCnt = random_low(88, mon->_mAnimFrameLen);
	mon->_mAnimLen = cmon->cmAnims[MA_STAND].maFrames;
	mon->_mAnimFrame = mon->_mAnimLen == 0 ? 1 : RandRangeLow(1, mon->_mAnimLen);
	mon->_mmode = MM_STAND;
	mon->_mVar1 = MM_STAND;           // STAND_PREV_MODE
	mon->_mVar2 = MON_WALK_DELAY + 1; // STAND_TICK
	//mon->_mVar3 = 0;	-- should be set before use
	//mon->_mVar4 = 0;
	//mon->_mVar5 = 0;
	//mon->_mVar6 = 0;
	//mon->_mVar7 = 0;
	//mon->_mVar8 = 0;
	mon->_msquelch = 0;
	//mon->_mMType = 0;	-- should be set before use
	//mon->_mMLevel = 0;
	mon->_mgoal = MGOAL_NORMAL;
	//mon->_mgoalvar1 = 0;	-- should be set before use
	//mon->_mgoalvar2 = 0;
	//mon->_mgoalvar3 = 0;
	mon->_menemy = 0;
	//mon->_menemyx = 0;
	//mon->_menemyy = 0;
	//mon->_mListener = 0;
	//mon->_mDelFlag = FALSE;
	mon->_mlastx = 0; // should be set before use (except for stone-rune)
	mon->_mlasty = 0;
	mon->_mRndSeed = NextRndSeed();
	// mon->_mAISeed = -- should be set before use

	mon->_muniqtype = 0;
	mon->_muniqanim = 0;
	mon->_mNameColor = COL_WHITE;
	mon->_mlid = NO_LIGHT;

	mon->_mleader = MON_NO_LEADER;
	mon->_mleaderflag = MLEADER_NONE;
	mon->_mpacksize = 0;
	mon->_mvid = NO_VISION;
}

/**
 * Check the location if a monster can be placed there in the init phase.
 * Must not consider the player's position, since it is already initialized
 * and messes up the pseudo-random generated dungeon.
 */
static bool MonstPlace(int xp, int yp)
{
	return (dMonster[xp][yp]/* | dPlayer[xp][yp] | dObject[xp][yp]*/
		 | nSolidTable[dPiece[xp][yp]] | (dFlags[xp][yp] & (BFLAG_ALERT | BFLAG_MON_PROTECT))) == 0;
}

#ifdef HELLFIRE
void WakeNakrul()
{
	MonsterStruct* mon;

	if (!deltaload)
		PlayMonSfx(MAX_MINIONS, MS_DEATH);
	mon = &monsters[MAX_MINIONS];
	// assert(mon->_mType == MT_NAKRUL);
	constexpr int targetRes = MORS_SLASH_PROTECTED | MORS_BLUNT_PROTECTED | MORS_PUNCTURE_PROTECTED | MORS_MAGIC_RESIST | MORS_FIRE_RESIST | MORS_LIGHTNING_RESIST | MORS_ACID_RESIST;
	if (mon->_mMagicRes == targetRes) {
		return;
	}
	mon->_mMagicRes = targetRes;
	mon->_mArmorClass -= 30;
	//mon->_mEvasion -= 10;
	mon->_mLevel -= 16;
	mon->_mmaxhp -= 400;
	if (mon->_mhitpoints > mon->_mmaxhp)
		mon->_mhitpoints = mon->_mmaxhp;
}
#endif

void InitSummonedMonster(int mnum, int dir, int mtidx, POS32 pos)
{
	static_assert(DLV_TOWN == 0, "InitSummonedMonster skips the first entry glSeedTbl assuming the 'dynamic' seed is stored there.");
	SetRndSeed(glSeedTbl[(mnum % (NUM_FIXLVLS - 1)) + 1]);
	InitMonster(mnum, dir, mtidx, pos);
	monsters[mnum]._mBaseFlags = monsters[mnum]._mFlags = monsters[mnum]._mBaseFlags | MFLAG_NOCORPSE | MFLAG_NODROP;
}

int SummonMonster(int x, int y, int dir, int mtidx)
{
	unsigned mnum;

	for (mnum = 0; mnum < MAXMONSTERS; mnum++) {
		if (monsters[mnum]._mmode != MM_UNUSED || monsters[mnum]._mlid != NO_LIGHT)
			continue;

		nummonsters++;
		dMonster[x][y] = mnum + 1;
		InitSummonedMonster(mnum, dir, mtidx, DungeonToDunPos(x, y));
		NetSendCmdMonstSummon(mnum);
		return mnum;
	}
	return -1;
}

static int PlaceMonster(int mtidx, int x, int y)
{
	int mnum, dir;

	mnum = nummonsters;
	nummonsters++;
	dMonster[x][y] = mnum + 1;

	dir = random_(90, NUM_DIRS);
	InitMonster(mnum, dir, mtidx, DungeonToDunPos(x, y));
	return mnum;
}

void AddMonster(int mtidx, int x, int y)
{
	if (nummonsters < MAXMONSTERS) {
		PlaceMonster(mtidx, x, y);
	}
}

static void PlaceGroup(int mtidx, int num, int leaderf, int leader)
{
	int placed, offset, try1, try2;
	int xp, yp, x1, y1, x2, y2, mnum;

	if (num + nummonsters > totalmonsters) {
		num = totalmonsters - nummonsters;
	}

	placed = 0;
	for (try1 = 0; try1 < 10; try1++) {
		while (placed != 0) {
			nummonsters--;
			placed--;
			// monsters[nummonsters]._mmode = MM_UNUSED; -- unnecessary assuming these are going to be overwritten...
			dMonster[monsters[nummonsters]._mx][monsters[nummonsters]._my] = 0;
		}

		if (leaderf) {
			// assert(leaderf & UMF_GROUP);
			x1 = monsters[leader]._mx;
			y1 = monsters[leader]._my;
		} else {
			do {
				x1 = random_(93, DSIZEX) + DBORDERX;
				y1 = random_(93, DSIZEY) + DBORDERY;
			} while (!MonstPlace(x1, y1));
		}

		static_assert(DBORDERX >= 1, "PlaceGroup expects a large enough border I.");
		static_assert(DBORDERY >= 1, "PlaceGroup expects a large enough border II.");
		xp = x1; yp = y1;
		for (try2 = 0; placed < num && try2 < 128; try2++) {
			offset = random_(94, NUM_DIRS);
			x2 = xp + offset_x[offset];
			y2 = yp + offset_y[offset];
			assert((unsigned)x2 < MAXDUNX);
			assert((unsigned)y2 < MAXDUNY);
			if ((leaderf & UMF_LEADER) && ((abs(x2 - x1) > MON_PACK_DISTANCE) || (abs(y2 - y1) > MON_PACK_DISTANCE))) {
				continue;
			}
			if (!MonstPlace(x2, y2)) {
				if (dMonster[x2][y2] != 0) {
					xp = x2;
					yp = y2;
				}
				continue;
			}
			xp = x2;
			yp = y2;
			if (random_(0, 2) != 0)
				continue;
			// assert(nummonsters < MAXMONSTERS);
			mnum = PlaceMonster(mtidx, xp, yp);
			if (leaderf) {
				// assert(leaderf & UMF_GROUP);
				monsters[mnum]._mNameColor = COL_BLUE;
				monsters[mnum]._mmaxhp *= 2;
				monsters[mnum]._mhitpoints = monsters[mnum]._mmaxhp;
				monsters[mnum]._mAI.aiInt = monsters[leader]._mAI.aiInt;

				if (leaderf & UMF_LEADER) {
					monsters[mnum]._mleader = leader;
					monsters[mnum]._mleaderflag = MLEADER_PRESENT;
					monsters[mnum]._mAI = monsters[leader]._mAI;
					//if (monsters[mnum]._mAI.aiType != AI_GARG)
					//	monsters[mnum]._mBaseFlags = monsters[mnum]._mFlags = monsters[mnum]._mBaseFlags & ~MFLAG_GARG_STONE;
				}
			}
			placed++;
		}

		if (placed >= num) {
			break;
		}
	}

	if (leaderf & UMF_LEADER) {
		monsters[leader]._mleaderflag = MLEADER_SELF;
		monsters[leader]._mpacksize = placed;
	}
}

static unsigned InitUniqueMonster(int mnum, int uniqindex)
{
	const UniqMonData* uniqm;
	MonsterStruct* mon;
	unsigned baseLvl, lvlBonus, monLvl;
	int anim;

	mon = &monsters[mnum];
	mon->_mNameColor = COL_GOLD;
	mon->_muniqtype = uniqindex + 1;

	uniqm = &uniqMonData[uniqindex];
	// initialize unique-gfx
	if (uniqm->muTrans != TRN_NONE) {
		mapMonTypes[WORK_LVLMTYPE].cmFileNum = mon->_mFileNum;
		mapMonTypes[WORK_LVLMTYPE].cmType = mon->_mType;
		InitMonsterGFX(WORK_LVLMTYPE);
		InitMonsterTRN(mapMonTypes[WORK_LVLMTYPE].cmAnims, uniqm->muTrans);
	} else {
		for (anim = 0; anim < NUM_MON_ANIM; anim++)
			mapMonTypes[WORK_LVLMTYPE].cmAnimData[anim] = mapMonTypes[mon->_mMTidx].cmAnimData[anim];
	}

	anim = numUniqAnims++;
	mon->_muniqanim = anim;
	BYTE* (&umAnimData)[NUM_MON_ANIM] = uniqAnimData[anim];
	MonAnimStruct* uam = uniqAnims[anim];

	for (anim = 0; anim < NUM_MON_ANIM; anim++) {
		BYTE* celBuf = mapMonTypes[WORK_LVLMTYPE].cmAnimData[anim];
		mapMonTypes[WORK_LVLMTYPE].cmAnimData[anim] = NULL;
		umAnimData[anim] = celBuf;
		uam[anim].maFrameLen = mon->_mAnims[anim].maFrameLen;
		uam[anim].maFrames = mon->_mAnims[anim].maFrames;
		if (celBuf != NULL)
			LoadFrameGroups(celBuf, const_cast<const BYTE*(&)[8]>(uam[anim].maAnimData));
	}
	mon->_mAnims = uam;
	// initialize unique-stats
	mon->_mLevel = uniqm->muLevel;

	mon->_mExp *= 2;
	mon->_mName = uniqm->mName;
	mon->_mmaxhp = uniqm->mmaxhp;

	mon->_mAI = uniqm->mAI;
	//if (mon->_mAI.aiType != AI_GARG)
	//	mon->_mBaseFlags = mon->_mFlags = mon->_mBaseFlags & ~MFLAG_GARG_STONE;
	mon->_mMinDamage = uniqm->mMinDamage;
	mon->_mMaxDamage = uniqm->mMaxDamage;
	mon->_mMinDamage2 = uniqm->mMinDamage2;
	mon->_mMaxDamage2 = uniqm->mMaxDamage2;
	mon->_mMagicRes = uniqm->mMagicRes;
	if (uniqm->mtalkmsg != TEXT_NONE) {
		mon->_mgoal = MGOAL_TALKING;
		mon->_mgoalvar1 = FALSE;           // TALK_INQUIRING
		mon->_mgoalvar2 = uniqm->mtalkmsg; // TALK_MESSAGE
	}

	mon->_mHit += uniqm->mUnqHit;
	mon->_mHit2 += uniqm->mUnqHit2;
	mon->_mMagic += uniqm->mUnqMag;
	mon->_mEvasion += uniqm->mUnqEva;
	mon->_mArmorClass += uniqm->mUnqAC;

	lvlBonus = currLvl._dLevelBonus;
	mon->_mAI.aiInt += lvlBonus / 16;

	/*mon->_mHit += lvlBonus * 5 / 2;
	mon->_mHit2 += lvlBonus * 5 / 2;
	mon->_mMagic += lvlBonus * 5 / 2;
	mon->_mEvasion += lvlBonus * 5 / 2;
	mon->_mArmorClass += lvlBonus * 5 / 2;*/

	baseLvl = mon->_mLevel;
	monLvl = baseLvl + lvlBonus;
	mon->_mLevel = monLvl;
	mon->_mmaxhp = monLvl * mon->_mmaxhp / baseLvl;
	// mon->_mExp = monLvl * mon->_mExp / baseLvl;
	mon->_mMinDamage = monLvl * mon->_mMinDamage / baseLvl;
	mon->_mMaxDamage = monLvl * mon->_mMaxDamage / baseLvl;
	mon->_mMinDamage2 = monLvl * mon->_mMinDamage2 / baseLvl;
	mon->_mMaxDamage2 = monLvl * mon->_mMaxDamage2 / baseLvl;

	if (gnDifficulty == DIFF_NIGHTMARE) {
		/*mon->_mmaxhp = 3 * mon->_mmaxhp / 2;
		mon->_mMinDamage = 3 * mon->_mMinDamage / 2;
		mon->_mMaxDamage = 3 * mon->_mMaxDamage / 2;
		mon->_mMinDamage2 = 3 * mon->_mMinDamage2 / 2;
		mon->_mMaxDamage2 = 3 * mon->_mMaxDamage2 / 2;*/
	} else if (gnDifficulty == DIFF_HELL) {
		/*mon->_mmaxhp *= 2;
		mon->_mMinDamage *= 2;
		mon->_mMaxDamage *= 2;
		mon->_mMinDamage2 *= 2;
		mon->_mMaxDamage2 *= 2;*/
		mon->_mMagicRes = uniqm->mMagicRes2;
	}

	int mpl = currLvl._dLevelPlyrs;
	// assert(mpl != 0);
	mpl++;
	/*mon->_mmaxhp = (mon->_mmaxhp * mpl) >> 1;
	// mon->_mExp = (mon->_mExp * mpl) >> 1;

	mon->_mmaxhp <<= 6;*/
	mon->_mmaxhp = (mon->_mmaxhp * mpl) << (6 - 1);

	mon->_mhitpoints = mon->_mmaxhp;

	unsigned flags = uniqm->mUnqFlags;
	if (flags & UMF_NODROP)
		mon->_mBaseFlags = mon->_mFlags = mon->_mBaseFlags | MFLAG_NODROP;
	static_assert(MAX_LIGHT_RAD >= MON_LIGHTRAD, "Light-radius of unique monsters are too high.");
	if (flags & UMF_LIGHT) {
		mon->_mlid = AddLight(mon->_mpos, MON_LIGHTRAD);
	}

	InitMonsterMis(mon->_mType, mon->_mAI);
	return flags;
}

#define MON_PACK_AREA (1 + 2 * MON_PACK_DISTANCE)
#define MON_PACK_SPACE 8
static_assert(MON_PACK_AREA <= MON_PACK_SPACE, "Not enough space to search for monster placement.");
static int MonPackSpace(int dx, int dy, int px, int py, bool (&visited)[MON_PACK_SPACE][MON_PACK_SPACE])
{
	int result = 0;

	if (!visited[px][py]) {
		visited[px][py] = true;
		if (MonstPlace(dx, dy)) {
			result = 1;
			if (px != 0)
				result += MonPackSpace(dx - 1, dy, px - 1, py, visited);
			if (px != MON_PACK_AREA - 1)
				result += MonPackSpace(dx + 1, dy, px + 1, py, visited);
			if (py != 0)
				result += MonPackSpace(dx, dy - 1, px, py - 1, visited);
			if (py != MON_PACK_AREA - 1)
				result += MonPackSpace(dx, dy + 1, px, py + 1, visited);
		}
	}
	return result;
}

static void PlaceUniqueMonst(int uniqindex, int mtidx)
{
	int xp, yp;
	int count2;
	int mnum, count;

	switch (uniqindex) {
	case UMT_ZHAR:
		if (zharlib == -1)
			return;
		xp = themes[zharlib]._tsx1 + 3;
		yp = themes[zharlib]._tsy1 + 3;
		break;
	default:
		count = 1000;
		while (true) {
			xp = random_(91, DSIZEX) + DBORDERX;
			yp = random_(91, DSIZEY) + DBORDERY;
			static_assert(DBORDERX >= MON_PACK_DISTANCE, "PlaceUniqueMonst does not check IN_DUNGEON_AREA but expects a large enough border I.");
			static_assert(DBORDERY >= MON_PACK_DISTANCE, "PlaceUniqueMonst does not check IN_DUNGEON_AREA but expects a large enough border II.");
			bool visited[MON_PACK_SPACE][MON_PACK_SPACE] = { 0 };
			count2 = MonPackSpace(xp, yp, MON_PACK_DISTANCE, MON_PACK_DISTANCE, visited);
			if (count2 < 2 * MON_PACK_SIZE) {
				if (count2 == 0 || --count != 0) {
					continue;
				}
			}
			break;
		}
	}
	// assert(nummonsters < MAXMONSTERS);
	mnum = PlaceMonster(mtidx, xp, yp);
	unsigned flags = InitUniqueMonster(mnum, uniqindex);
	if (flags & UMF_GROUP) {
		PlaceGroup(mtidx, MON_PACK_SIZE - 1, flags, mnum);
	}
}

static void PlaceUniques()
{
	int u, mt;

	for (u = 0; uniqMonData[u].mtype != MT_INVALID; u++) {
		if (numUniqAnims >= MAX_LVLMUNIQS)
			continue;
		/*if (uniqMonData[u].muLevelIdx != currLvl._dLevelIdx)
			continue;
		if (uniqMonData[u].mQuestId != Q_INVALID
		 && quests[uniqMonData[u].mQuestId]._qactive == QUEST_NOTAVAIL)
			continue;*/
		if (uniqMonData[u].muLevelIdx != currLvl._dLevelNum)
			continue;
		if (uniqMonData[u].mQuestId != Q_INVALID && !QuestStatus(uniqMonData[u].mQuestId))
			continue;
		for (mt = 0; mt < nummtypes; mt++) {
			if (mapMonTypes[mt].cmType == uniqMonData[u].mtype) {
				PlaceUniqueMonst(u, mt);
				break;
			}
		}
	}
}

static void SetMapMonsters(int idx)
{
	int startx = DBORDERX + pSetPieces[idx]._spx * 2;
	int starty = DBORDERY + pSetPieces[idx]._spy * 2;
	const BYTE* pMap = pSetPieces[idx]._spData;
	uint16_t rw, rh, *lm, mtype;
	int i, j;
	int mtidx, mnum;
	bool posOk;

	lm = (uint16_t*)pMap;
	rw = SwapLE16(*lm);
	lm++;
	rh = SwapLE16(*lm);
	lm++;
	lm += rw * rh; // skip dun
	rw <<= 1;
	rh <<= 1;
	lm += rw * rh; // skip items?

	rw += startx;
	rh += starty;
	for (j = starty; j < rh; j++) {
		for (i = startx; i < rw; i++) {
			if (*lm != 0) {
				mtype = SwapLE16(*lm);
				// assert(nummonsters < MAXMONSTERS);
				posOk = PosOkActor(i, j);
				if ((mtype & (1 << 15)) == 0) {
					mtidx = AddMonsterType(MonstConvTbl[mtype], FALSE);
					mnum = PlaceMonster(mtidx, i, j);
				} else {
					mtype = (mtype & INT16_MAX) - 1;
					mtidx = AddMonsterType(uniqMonData[mtype].mtype, FALSE);
					// assert(numUniqAnims < MAX_LVLMUNIQS);
					mnum = PlaceMonster(mtidx, i, j);
					InitUniqueMonster(mnum, mtype);
				}
				if (!posOk) {
					dMonster[i][j] = 0;
					monsters[mnum]._mmode = MM_RESERVED;
					// assert(monsters[mnum]._mlid == NO_LIGHT);
					//ChangeLightRadius(monsters[mnum]._mlid, 0);
				}
			}
			lm++;
		}
	}
}

static void PlaceSetMapMonsters()
{
	for (int i = lengthof(pSetPieces) - 1; i >= 0; i--) {
		if (pSetPieces[i]._spData != NULL) { // pSetPieces[i]._sptype != SPT_NONE
			SetMapMonsters(i);
		}
	}
}

void InitMonsters()
{
	unsigned na, numplacemonsters;
	int i, j, xx, yy;
	int mtidx;
	const int tdx[] = { 0 };
	const int tdy[] = { 0 };

#if DEBUG_MODE
	if (IsMultiGame)
		CheckDungeonClear();
#endif
	// reserve the entry area
	for (i = lengthof(pWarps) - 1; i >= 0; i--) {
		if (i == DWARP_EXIT) // && currLvl._dLevelIdx == DLV_HELL3)
			continue;
		if (i == DWARP_SIDE)
			continue;
		if (pWarps[i]._wx == 0)
			continue;
		const POS32 pos = TrigEntryPos(i);
		static_assert(MAX_LIGHT_RAD >= 15, "Subtile reservation in InitMonsters requires at least 15 light radius I.");
		for (j = lengthof(tdx) - 1; j >= 0; j--)
			DoVision(pos.x + tdx[j], pos.y + tdy[j], 15, false);
	}
	// if (currLvl._dLevelIdx == DLV_HELL3) {
	//	DoVision(quests[Q_BETRAYER]._qtx + 2, quests[Q_BETRAYER]._qty + 2, 4, false);
	// }
	// place the setmap/setpiece monsters
	PlaceSetMapMonsters();
	// if (!currLvl._dSetLvl) {
		// calculate the available space for monsters
		na = 0;
		for (xx = DBORDERX; xx < DSIZEX + DBORDERX; xx++)
			for (yy = DBORDERY; yy < DSIZEY + DBORDERY; yy++)
				if ((nSolidTable[dPiece[xx][yy]] | (dFlags[xx][yy] & (BFLAG_ALERT | BFLAG_MON_PROTECT))) == 0)
					na++;
		na = na * AllLevels[currLvl._dLevelNum].dMonDensity / 32;

		numplacemonsters = na / 32;
		totalmonsters = nummonsters + numplacemonsters;
		if (totalmonsters > MAXMONSTERS - 10)
			totalmonsters = MAXMONSTERS - 10;
		// place quest/unique monsters
		PlaceUniques();
		// assert(numScaTypes != 0 || na == 0);
		i = currLvl._dLevelIdx;
		while (nummonsters < totalmonsters) {
			mtidx = mapScaTypes[random_low(95, numScaTypes)];
			if (i == DLV_CATHEDRAL1 || random_(95, 2) == 0)
				na = 1;
#ifdef HELLFIRE
			else if (i == DLV_CATHEDRAL2 || (i >= DLV_CRYPT1 && i <= DLV_CRYPT4))
#else
			else if (i == DLV_CATHEDRAL2)
#endif
				na = RandRange(2, 3);
			else
				na = RandRange(2, 5);
			PlaceGroup(mtidx, na, 0, 0);
		}
	// }
	// revert entry/exit area reservation
	for (i = lengthof(pWarps) - 1; i >= 0; i--) {
		if (i == DWARP_EXIT) // && currLvl._dLevelIdx == DLV_HELL3)
			continue;
		if (i == DWARP_SIDE)
			continue;
		if (pWarps[i]._wx == 0)
			continue;
		const POS32 pos = TrigEntryPos(i);
		static_assert(MAX_LIGHT_RAD >= 15, "Subtile reservation in InitMonsters requires at least 15 light radius II.");
		for (j = lengthof(tdx) - 1; j >= 0; j--)
			DoUnVision(pos.x + tdx[j], pos.y + tdy[j], 15);
	}
	// if (currLvl._dLevelIdx == DLV_HELL3) {
	//	DoUnVision(quests[Q_BETRAYER]._qtx + 2, quests[Q_BETRAYER]._qty + 2, 4, false);
	// }
}

void MonChangeMap()
{
	int mnum;

	for (mnum = MAX_MINIONS; mnum < MAXMONSTERS; mnum++) {
		if (monsters[mnum]._mmode == MM_RESERVED
		 && PosOkActor(monsters[mnum]._mx, monsters[mnum]._my)) {
			dMonster[monsters[mnum]._mx][monsters[mnum]._my] = mnum + 1;
			monsters[mnum]._mmode = MM_STAND;
			// assert(monsters[mnum]._mlid == NO_LIGHT);
			//ChangeLightRadius(monsters[mnum]._mlid, MON_LIGHTRAD);
		}
	}
}

static bool CheckAllowMissile(int x, int y)
{
	int oi;

	if (nMissileTable[dPiece[x][y]])
		return false;

	oi = dObject[x][y];
	if (oi != 0) {
		oi = oi >= 0 ? oi - 1 : -(oi + 1);
		return objects[oi]._oMissFlag;
	}

	return true;
}

static bool CheckVisible(int x, int y)
{
	return !nMissileTable[dPiece[x][y]];
}

static int _gnCheckMnum;
static bool CheckMonMissile(int x, int y)
{
	return PosOkMonst(_gnCheckMnum, x, y);
}

/**
 * Walks from (x1; y1) to (x2; y2) and calls the Clear check for 
 * every position inbetween.
 * The target and source positions are NOT checked.
 * @return TRUE if the Clear checks succeeded.
 */
static bool LineClearF(bool (*Clear)(int, int), int x1, int y1, int x2, int y2)
{
	int dx, dy;
	int tmp, d, xyinc;

	dx = x2 - x1;
	dy = y2 - y1;
	if (abs(dx) >= abs(dy)) {
		if (dx == 0)
			return true;
		// alway proceed from lower to higher x
		if (dx < 0) {
			tmp = x1;
			x1 = x2;
			x2 = tmp;
			tmp = y1;
			y1 = y2;
			y2 = tmp;
			dx = -dx;
			dy = -dy;
			// shift start/end positions to account for the missile trajectory
			// (starting from the back of the tile, ending at the front of the tile)
			x1++;
			y1 += dy < 0 ? -1 : (dy != 0 ? 1 : 0);
			if (dx == 1) // x1 == x2
				return true;
			if (!Clear(x1, y1))
				return false; // dy == 0 && dx == 1;
		}
		// find out step size and direction on the y coordinate
		if (dy >= 0) {
			xyinc = 1;
		} else {
			dy = -dy;
			xyinc = -1;
		}
		// multiply by 2 so we round up -- keep in sync with MoveMissile + handle swap above!
		//dy *= 2;
		d = 0;
		do {
			d += dy;
			if (d >= dx) {
				d -= /*2 **/ dx; // multiply by 2 to support rounding
				y1 += xyinc;
				if (d != 0 && !Clear(x1, y1))
					break;
			}
			x1++;
			if (x1 == x2)
				return true;
		} while (Clear(x1, y1));
	} else {
		// alway proceed from lower to higher y
		if (dy < 0) {
			tmp = y1;
			y1 = y2;
			y2 = tmp;
			tmp = x1;
			x1 = x2;
			x2 = tmp;
			dy = -dy;
			dx = -dx;
			// shift start/end positions to account for the missile trajectory
			// (starting from the back of the tile, ending at the front of the tile)
			y1++;
			x1 += dx < 0 ? -1 : (dx != 0 ? 1 : 0);
			if (dy == 1) // y1 == y2
				return true;
			if (!Clear(x1, y1))
				return false; // dx == 0 && dy == 1;
		}
		// find out step size and direction on the x coordinate
		if (dx >= 0) {
			xyinc = 1;
		} else {
			dx = -dx;
			xyinc = -1;
		}
		// multiply by 2 so we round up
		//dx *= 2; -- keep in sync with MoveMissile + handle swap above!
		d = 0;
		do {
			d += dx;
			if (d >= dy) {
				d -= /*2 **/ dy; // multiply by 2 to support rounding
				x1 += xyinc;
				if (d != 0 && !Clear(x1, y1))
					break;
			}
			y1++;
			if (y1 == y2)
				return true;
		} while (Clear(x1, y1));
	}
	return false;
}

static bool LineClearF(bool (*Clear)(int, int), POS32 p1, POS32 p2)
{
	int dx, dy;
	POS32 pTmp;
	dx = p2.x - p1.x;
	dy = p2.y - p1.y;
	if (abs(dx) >= abs(dy)) {
		// if (dx == 0)
		//	return true;
		// alway proceed from lower to higher x
		if (dx < 0) {
			pTmp = p1;
			p1 = p2;
			p2 = pTmp;
			dx = -dx;
			dy = -dy;
		}
		if ((unsigned)p1.y / DUN_WIDTH == (unsigned)p2.y / DUN_WIDTH && (unsigned)p1.x / DUN_WIDTH + 1 >= (unsigned)p2.x / DUN_WIDTH)
			return true; // y1 == y2
		const int64_t bdx = ((int64_t)dx * p1.y - (int64_t)dy * p1.x);
		if (dy >= 0) {
			for (int i = (unsigned)p1.x / DUN_WIDTH; i <= (int)((unsigned)p2.x / DUN_WIDTH); i++) {
				for (int j = (unsigned)p1.y / DUN_WIDTH; j <= (int)((unsigned)p2.y / DUN_WIDTH); j++) {
					// test whether the subtile is on the line
					int x01 = i * DUN_WIDTH;
					int y01 = j * DUN_WIDTH + DUN_WIDTH;
					int x10 = i * DUN_WIDTH + DUN_WIDTH;
					int y10 = j * DUN_WIDTH;
					if ((int64_t)dy * x10 + bdx <= (int64_t)y10 * dx) continue;
					if ((int64_t)dy * x01 + bdx >= (int64_t)y01 * dx) continue;
					// ignore the first and last positions
					if ((i == (unsigned)p1.x / DUN_WIDTH && j == (unsigned)p1.y / DUN_WIDTH)
					 || (i == (unsigned)p2.x / DUN_WIDTH && j == (unsigned)p2.y / DUN_WIDTH))
						continue;
					if (!Clear(i, j))
						return false;
				}
			}
		} else {
			for (int i = (unsigned)p1.x / DUN_WIDTH; i <= (int)((unsigned)p2.x / DUN_WIDTH); i++) {
				for (int j = (unsigned)p2.y / DUN_WIDTH; j <= (int)((unsigned)p1.y / DUN_WIDTH); j++) {
					// test whether the subtile is on the line
					int x00 = i * DUN_WIDTH;
					int y00 = j * DUN_WIDTH;
					int x11 = i * DUN_WIDTH + DUN_WIDTH;
					int y11 = j * DUN_WIDTH + DUN_WIDTH;
					if ((int64_t)dy * x00 + bdx <= (int64_t)y00 * dx) continue;
					if ((int64_t)dy * x11 + bdx >= (int64_t)y11 * dx) continue;
					// ignore the first and last positions
					if ((i == (unsigned)p1.x / DUN_WIDTH && j == (unsigned)p1.y / DUN_WIDTH)
					 || (i == (unsigned)p2.x / DUN_WIDTH && j == (unsigned)p2.y / DUN_WIDTH))
						continue;
					if (!Clear(i, j))
						return false;
				}
			}
		}
	} else {
		// alway proceed from lower to higher y
		if (dy < 0) {
			pTmp = p1;
			p1 = p2;
			p2 = pTmp;
			dx = -dx;
			dy = -dy;
		}
		if ((unsigned)p1.x / DUN_WIDTH == (unsigned)p2.x / DUN_WIDTH && (unsigned)p1.y / DUN_WIDTH + 1 >= (unsigned)p2.y / DUN_WIDTH)
			return true; // x1 == x2
		const int64_t bdy = ((int64_t)dy * p1.x - (int64_t)dx * p1.y);
		if (dx >= 0) {
			for (int i = (unsigned)p1.x / DUN_WIDTH; i <= (int)((unsigned)p2.x / DUN_WIDTH); i++) {
				for (int j = (unsigned)p1.y / DUN_WIDTH; j <= (int)((unsigned)p2.y / DUN_WIDTH); j++) {
					// test whether the subtile is on the line
					int y01 = j * DUN_WIDTH;
					int x01 = i * DUN_WIDTH + DUN_WIDTH;
					int y10 = j * DUN_WIDTH + DUN_WIDTH;
					int x10 = i * DUN_WIDTH;
					if ((int64_t)dx * y10 + bdy <= (int64_t)x10 * dy) continue;
					if ((int64_t)dx * y01 + bdy >= (int64_t)x01 * dy) continue;
					// ignore the first and last positions
					if ((j == (unsigned)p1.y / DUN_WIDTH && i == (unsigned)p1.x / DUN_WIDTH)
					 || (j == (unsigned)p2.y / DUN_WIDTH && i == (unsigned)p2.x / DUN_WIDTH))
						continue;
					if (!Clear(i, j))
						return false;
				}
			}
		} else {
			for (int i = (unsigned)p2.x / DUN_WIDTH; i <= (int)((unsigned)p1.x / DUN_WIDTH); i++) {
				for (int j = (unsigned)p1.y / DUN_WIDTH; j <= (int)((unsigned)p2.y / DUN_WIDTH); j++) {
					// test whether the subtile is on the line
					int y00 = j * DUN_WIDTH;
					int x00 = i * DUN_WIDTH;
					int y11 = j * DUN_WIDTH + DUN_WIDTH;
					int x11 = i * DUN_WIDTH + DUN_WIDTH;
					if ((int64_t)dx * y00 + bdy <= (int64_t)x00 * dy) continue;
					if ((int64_t)dx * y11 + bdy >= (int64_t)x11 * dy) continue;
					// ignore the first and last positions
					if ((j == (unsigned)p1.y / DUN_WIDTH && i == (unsigned)p1.x / DUN_WIDTH)
					 || (j == (unsigned)p2.y / DUN_WIDTH && i == (unsigned)p2.x / DUN_WIDTH))
						continue;
					if (!Clear(i, j))
						return false;
				}
			}
		}
	}
	return true;
}

/**
 * Check if the destination (x2;y2) is 'visible' from the source (x1;y1)
 */
bool LineClear(int x1, int y1, int x2, int y2)
{
	return LineClearF(CheckVisible, x1, y1, x2, y2);
}

/**
 * Check if the destination (p2) is 'visible' from the source (p1)
 */
bool LineClearPos(POS32 p1, POS32 p2)
{
	return LineClearF(CheckVisible, p1, p2);
}

/**
 * Check if the enemy of the monster is in line for missiles
 */
static bool EnemyInLine(int mnum, const MonEnemyStruct &nmInfo)
{
	MonsterStruct* mon = &monsters[mnum];

	//if (!MON_HAS_ENEMY) -- does not really help. usually there is an enemy. If not the LineClearF supposed to fail.
	//	return false;
	return LineClearF(CheckAllowMissile, mon->_mpos, nmInfo._mePos);
}

/**
 * Check if the enemy of the monster is in line for the monster
 */
static bool EnemyInLineMon(int mnum, const MonEnemyStruct &nmInfo)
{
	MonsterStruct* mon = &monsters[mnum];

	_gnCheckMnum = mnum;
	return LineClearF(CheckMonMissile, mon->_mpos, nmInfo._mePos);
}

static void NewMonsterAnim(int mnum, int anim, int md)
{
	MonsterStruct* mon = &monsters[mnum];
	MonAnimStruct* as = &mon->_mAnims[anim];

	mon->_mdir = md;
	mon->_mAnimData = as->maAnimData[md];
	mon->_mAnimLen = as->maFrames;
	// assert(gbGameLogicMnum <= mnum || anim == MA_STAND);
	mon->_mAnimCnt = gbGameLogicProgress < GLP_MONSTERS_DONE ? -1 : 0;
	mon->_mAnimFrame = 1;
	mon->_mAnimFrameLen = as->maFrameLen;
	mon->_mFlags &= ~(MFLAG_REV_ANIMATION | MFLAG_LOCK_ANIMATION);
}

static void MonFindEnemy(int mnum)
{
	int i, tnum;
	int enemy;
	unsigned dist, best_dist;
	bool sameroom, bestsameroom;
	MonsterStruct *mon = &monsters[mnum], *tmon;
	const int mx = mon->_mx, my = mon->_my;
	const BYTE tv = dTransVal[mx][my];
	int x, y;

	enemy = 0;
	best_dist = UINT_MAX;
	bestsameroom = false;
	if ((dFlags[mx][my] & BFLAG_ALERT) == 0) {
		// enemy = 0;
	} else if (mnum >= MAX_MINIONS) {
		for (i = 0; i < MAX_PLRS; i++) {
			if (!plx(i)._pActive || currLvl._dLevelIdx != plx(i)._pDunLevel ||
				plx(i)._pInvincible/*plx(i)._pLvlChanging || plx(i)._pHitPoints == 0*/)
				continue;
			if (!LineClearPos(mon->_mpos, plx(i)._ppos))
				continue;
			dist = GetDunDistance2(mon->_mpos, plx(i)._ppos);
			x = (unsigned)plx(i)._ppos.x / DUN_WIDTH;
			y = (unsigned)plx(i)._ppos.y / DUN_WIDTH;
			sameroom = tv == dTransVal[x][y];
			if (sameroom == bestsameroom) {
				if (dist > best_dist)
					continue;
				if (dist == best_dist) {
					if (mon->_menemy != i + 1)
						continue;
				}
			} else if (!sameroom)
				continue;
			enemy = i + 1;
			best_dist = dist;
			bestsameroom = sameroom;
		}
		for (i = 0; i < MAX_MINIONS; i++) {
			tmon = &monsters[i];
			if (tmon->_mmode > MM_INGAME_LAST)
				continue;
			if (tmon->_mmode == MM_DEATH)
				continue;
			//if (tmon->_mFlags & MFLAG_HIDDEN)
			//	continue;
			if (!LineClearPos(mon->_mpos, tmon->_mpos))
				continue;
			dist = GetDunDistance2(mon->_mpos, tmon->_mpos);
			x = (unsigned)tmon->_mpos.x / DUN_WIDTH;
			y = (unsigned)tmon->_mpos.y / DUN_WIDTH;
			sameroom = tv == dTransVal[x][y];
			if (sameroom == bestsameroom) {
				if (dist > best_dist)
					continue;
				if (dist == best_dist) {
					if (mon->_menemy != -(i + 1))
						continue;
				}
			} else if (!sameroom)
				continue;
			enemy = -(i + 1);
			best_dist = dist;
			bestsameroom = sameroom;
		}
	} else {
		for (tnum = 0; tnum < MAXMONSTERS; tnum++) {
			if (tnum == mnum)
				continue;
			tmon = &monsters[tnum];
			if (tmon->_mmode > MM_INGAME_LAST)
				continue;
			if (tmon->_mmode == MM_DEATH)
				continue;
			if (tmon->_mFlags & MFLAG_HIDDEN)
				continue;
			if (tmon->_mgoal == MGOAL_TALKING) // CanTalkToMonst(tnum)
				continue;
			if (!LineClearPos(mon->_mpos, tmon->_mpos))
				continue;
			dist = GetDunDistance2(mon->_mpos, tmon->_mpos);
			x = (unsigned)tmon->_mpos.x / DUN_WIDTH;
			y = (unsigned)tmon->_mpos.y / DUN_WIDTH;
			// if (!(dFlags[x][y] & BFLAG_ALERT)) - stick to line of sight to prevent stuck golems in multiplayer games
			//	continue;
			sameroom = tv == dTransVal[x][y];
			if (sameroom == bestsameroom) {
				if (dist > best_dist)
					continue;
				if (dist == best_dist) {
					if (mon->_menemy != -(tnum + 1))
						continue;
				}
			} else if (!sameroom)
				continue;
			enemy = -(tnum + 1);
			best_dist = dist;
			bestsameroom = sameroom;
		}
	}
	mon->_menemy = enemy;
	// clear previous target-flags
	if (enemy != 0) {
		if (enemy > 0) {
			enemy--;
			x = plx(enemy)._px;
			y = plx(enemy)._py;
		} else {
			tnum = -(enemy + 1);
			x = monsters[tnum]._mx;
			y = monsters[tnum]._my;
		}
		mon->_mlastx = x;
		mon->_mlasty = y;
	// } else {
	//	x = 0;
	//	y = 0;
	}
	// mon->_menemyx = x;
	// mon->_menemyy = y;
}

static int MonEnemyLastDir(const MonsterStruct* mon)
{
	return GetDirection(mon->_mx, mon->_my, mon->_mlastx, mon->_mlasty);
}

static void MonEnemyInfo(int mnum, MonEnemyStruct &nmInfo)
{
	MonsterStruct* mon;
	int dir, dist, dx, dy;
	POS32 epos;

	mon = &monsters[mnum];

	nmInfo._meLastDir = MonEnemyLastDir(mon);

	epos = { 0, 0 };
	dir = 0;
	dist = INT_MAX;
	if (MON_HAS_ENEMY) {
		if (mon->_menemy >= 0) {
			epos = players[mon->_menemy - 1]._ppos;
		} else {
			epos = monsters[-(mon->_menemy + 1)]._mpos;
		}

		dx = (unsigned)epos.x / DUN_WIDTH - mon->_mx;
		dy = (unsigned)epos.y / DUN_WIDTH - mon->_my;

		dir = GetDirection(0, 0, dx, dy);
		dist = std::max(abs(dx), abs(dy));
	}
	nmInfo._mePos = epos;
	nmInfo._meRealDir = dir;
	nmInfo._meRealDist = dist;
}

// Set each location to the input location.
void SetMonsterLoc(int mnum, int x, int y)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	mon->_mx = x;
	mon->_my = y;
	mon->_mpos = DungeonToDunPos(x, y);
}

void SetMonsterPos(int mnum, POS32 pos)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	mon->_mpos = pos;
	mon->_mx = (unsigned)pos.x / DUN_WIDTH;
	mon->_my = (unsigned)pos.y / DUN_WIDTH;
}

static void FixMonLocation(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	SetMonsterLoc(mnum, mon->_mx, mon->_my);
}

static void AssertFixMonLocation(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	assert(mon->_mpos.x == ((mon->_mx * DUN_WIDTH) | (DUN_WIDTH / 2)));
	assert(mon->_mpos.y == ((mon->_my * DUN_WIDTH) | (DUN_WIDTH / 2)));
}

static void StartStand(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	AssertFixMonLocation(mnum);
	mon->_mVar4 = mon->_mAnimFrame; // WALK_LAST_FRAME
	mon->_mVar5 = mon->_mAnimCnt;   // WALK_LAST_CNT
	NewMonsterAnim(mnum, MA_STAND, mon->_mdir);
	mon->_mVar1 = mon->_mmode; // STAND_PREV_MODE : previous mode of the monster
	mon->_mVar2 = 0;           // STAND_TICK : the time spent on standing
	mon->_mmode = MM_STAND;
	// MonFindEnemy(mnum);
}

/*
 * Start the special standing of monsters.
 *
 * Golem: spawning
 * Skeleton: spawning
 * SkeletonKing: raising a skeleton

 * Scavengers: eating
 * Gravediggers: digging
 * Gargoyle: standing up

 * Fallen with spear: taunting
 * Fallen with sword: backflip
 */
static void MonStartSpStand(int mnum, int md)
{
	MonsterStruct* mon;

	AssertFixMonLocation(mnum);
	NewMonsterAnim(mnum, MA_SPECIAL, md);
	mon = &monsters[mnum];
	mon->_mmode = MM_SPSTAND;
}

static void MonStartAttack(int mnum, const MonEnemyStruct &nmInfo)
{
	int md = nmInfo._meRealDir;
	MonsterStruct* mon;

	AssertFixMonLocation(mnum);
	NewMonsterAnim(mnum, MA_ATTACK, md);
	mon = &monsters[mnum];
	mon->_mmode = MM_ATTACK;
	mon->_mVar4 = nmInfo._mePos.x; // ATTACK_TARGET_X
	mon->_mVar5 = nmInfo._mePos.y; // ATTACK_TARGET_Y
}

static void MonStartRAttack(int mnum, int mitype, const MonEnemyStruct &nmInfo)
{
	int md = nmInfo._meRealDir;
	MonsterStruct* mon;

	AssertFixMonLocation(mnum);
	NewMonsterAnim(mnum, MA_ATTACK, md);
	mon = &monsters[mnum];
	mon->_mmode = MM_RATTACK;
	mon->_mVar1 = mitype; // RATTACK_SKILL
	mon->_mVar4 = nmInfo._mePos.x; // RATTACK_TARGET_X
	mon->_mVar5 = nmInfo._mePos.y; // RATTACK_TARGET_Y
}

/*
 * Start the special ranged-attacks of monsters.
 * Used by: AI_FALLEN(Fallen), (AI_RANGED, AI_MINIONBW), AI_ROUNDRANGED(Acid, Magma, Thin, Moon Clan, Diablo, SpiderLord, Bone Demon), AI_ROUNDRANGED2(Mega), AI_HORKDMN(HorkDemon)
 * Not implemented for Nakrul.
 */
static void MonStartRSpAttack(int mnum, int mitype, const MonEnemyStruct &nmInfo)
{
	int md = nmInfo._meRealDir;
	MonsterStruct* mon;

	AssertFixMonLocation(mnum);
	NewMonsterAnim(mnum, MA_SPECIAL, md);
	mon = &monsters[mnum];
	mon->_mmode = MM_RSPATTACK;
	mon->_mVar1 = mitype; // RSPATTACK_SKILL
	mon->_mVar4 = nmInfo._mePos.x; // RSPATTACK_TARGET_X
	mon->_mVar5 = nmInfo._mePos.y; // RSPATTACK_TARGET_Y
}

/*
 * Start the special 'attack' of monsters.
 *
 * Goat with maces: roundkick
 * Toad(AI_FAT): punch
 * Defiler: scorpion-hit
 * Rhino: running effect
 */
static void MonStartSpAttack(int mnum, const MonEnemyStruct &nmInfo)
{
	MonsterStruct* mon = &monsters[mnum];

	AssertFixMonLocation(mnum);
	NewMonsterAnim(mnum, MA_SPECIAL, mon->_mdir);

	mon->_mmode = MM_SPATTACK;
	mon->_mVar4 = nmInfo._mePos.x; // RATTACK_TARGET_X
	mon->_mVar5 = nmInfo._mePos.y; // RATTACK_TARGET_Y
}

/*
 * Start fade in using the special effect of monsters.
 * Used by: Sneak, Fireman, Mage, DarkMage
 */
static void MonStartFadein(int mnum, bool backwards)
{
	MonsterStruct* mon = &monsters[mnum];

	AssertFixMonLocation(mnum);
	NewMonsterAnim(mnum, MA_SPECIAL, mon->_mdir);

	mon->_mmode = MM_FADEIN;
	mon->_mFlags &= ~MFLAG_HIDDEN;
	if (backwards) {
		mon->_mFlags |= MFLAG_REV_ANIMATION;
		mon->_mAnimFrame = mon->_mAnimLen;
		mon->_mVar8 = 1;              // FADE_END : target frame to end the fade mode
	} else {                          //
		mon->_mVar8 = mon->_mAnimLen; // FADE_END : target frame to end the fade mode
	}
}

static void MonStartFadeout(int mnum, bool backwards)
{
	MonsterStruct* mon = &monsters[mnum];

	AssertFixMonLocation(mnum);
	NewMonsterAnim(mnum, MA_SPECIAL, mon->_mdir);

	mon->_mmode = MM_FADEOUT;
	if (backwards) {
		mon->_mFlags |= MFLAG_REV_ANIMATION;
		mon->_mAnimFrame = mon->_mAnimLen;
		mon->_mVar8 = 1;              // FADE_END : target frame to end the fade mode
	} else {                          //
		mon->_mVar8 = mon->_mAnimLen; // FADE_END : target frame to end the fade mode
	}
}

static void MonStartHeal(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	AssertFixMonLocation(mnum);
	NewMonsterAnim(mnum, MA_SPECIAL, mon->_mdir);

	mon->_mAnimFrame = mon->_mAnimLen;
	mon->_mFlags |= MFLAG_REV_ANIMATION;
	mon->_mmode = MM_HEAL;
	static_assert((SQUELCH_MAX - SQUELCH_LOW) >= 16 * 8, "MonStartHeal might relax while healing.");
	// assert(mon->_msquelch == SQUELCH_MAX);
	// assert(mon->_mmaxhp >= 2 * 64);
	mon->_mVar1 = mon->_mmaxhp / (16 * RandRange(5, 8)); // HEAL_SPEED
}

static void MonStartGetHit(int mnum, int dir)
{
	MonsterStruct* mon = &monsters[mnum];
	// assert(mon->_mmode != MM_DEATH && mon->_mmode != MM_STONE && mon->_mType != MT_GOLEM);
	AssertFixMonLocation(mnum);
	NewMonsterAnim(mnum, MA_GOTHIT, dir);

	mon->_mmode = MM_GOTHIT;
}

static void MonStartDelay(int mnum, int len)
{
	MonsterStruct* mon = &monsters[mnum];

	mon->_mVar2 = len; // DELAY_TICK : length of the delay
	mon->_mmode = MM_DELAY;
}

/**
 * @brief Starting a move action
 */
static void MonStartWalk(int mnum, int dir)
{
	MonsterStruct* mon = &monsters[mnum];
	int animlen, vel, xvel, yvel, mx, my;

	animlen = mon->_mAnimLen;
	vel = mon->_mMaxVelo;

	if (vel != 0) {
		xvel = offset_x[dir] * vel;
		yvel = offset_y[dir] * vel;
		if (!(dir & 1)) {
			xvel = xvel * 181 / 256;
			yvel = yvel * 181 / 256;
			animlen = ((unsigned)animlen * 362 + 128) / 256;
		}
	} else {
		xvel = offset_x[dir] * DUN_WIDTH;
		yvel = offset_y[dir] * DUN_WIDTH;
		animlen = 0;
	}
	mon->_mVar1 = xvel * (animlen + 1); // WALK_XDIST
	mon->_mVar2 = yvel * (animlen + 1); // WALK_YDIST

	mon->_mVar6 = mon->_mVar4 = xvel; // WALK_XVEL_MAX, WALK_XVEL : velocity of the monster in the X-direction
	mon->_mVar7 = mon->_mVar5 = yvel; // WALK_YVEL_MAX, WALK_YVEL : velocity of the monster in the Y-direction
	//mon->_mVar8 = 0;                // Value used to measure progress for moving from one tile to another
	mon->_mmode = MM_WALK;

	mx = mon->_mx;
	my = mon->_my;
	assert(dMonster[mx][my] == mnum + 1);
	mx += offset_x[dir];
	my += offset_y[dir];
	mon->_mx = mx; // the Monster's x-coordinate after the movement
	mon->_my = my; // the Monster's y-coordinate after the movement
	dMonster[mx][my] = mnum + 1;
}

/*
 * Disconnect monster from its pack/leader temporarily.
 */
void MonLeaveLeader(int mnum)
{
	int ma;

	//if (monsters[mnum]._mleaderflag == MLEADER_NONE)
	//	return;
	if (monsters[mnum]._mleaderflag == MLEADER_PRESENT) {
		monsters[mnum]._mleaderflag = MLEADER_AWAY;
		monsters[monsters[mnum]._mleader]._mpacksize--;
	} else if (monsters[mnum]._mleaderflag == MLEADER_SELF) {
		monsters[mnum]._mpacksize = 0;
		// assert(mnum + MON_PACK_SIZE <= MAXMONSTERS);
		for (ma = mnum + 1; ma < mnum + MON_PACK_SIZE; ma++) {
			if (/*monsters[ma]._mleaderflag != MLEADER_NONE && */monsters[ma]._mleader == mnum) {
				monsters[ma]._mleaderflag = MLEADER_AWAY;
			}
		}
	}
}

/*
 * Disconnect monster from its pack/leader permanently.
 */
void MonUpdateLeader(int mnum)
{
	int ma;

	if ((unsigned)mnum >= MAXMONSTERS) {
		dev_fatal("MonUpdateLeader: Invalid monster %d", mnum);
	}
	if (monsters[mnum]._mleaderflag == MLEADER_NONE)
		return;
	if (monsters[mnum]._mleaderflag == MLEADER_SELF) {
		// assert(mnum + MON_PACK_SIZE <= MAXMONSTERS);
		for (ma = mnum + 1; ma < mnum + MON_PACK_SIZE; ma++) {
			if (/*monsters[ma]._mleaderflag != MLEADER_NONE && */monsters[ma]._mleader == mnum) {
				monsters[ma]._mleader = MON_NO_LEADER;
				monsters[ma]._mleaderflag = MLEADER_NONE;
			}
		}
	} else if (monsters[mnum]._mleaderflag == MLEADER_PRESENT) {
		monsters[monsters[mnum]._mleader]._mpacksize--;
	}
	monsters[mnum]._mleader = MON_NO_LEADER;
	monsters[mnum]._mleaderflag = MLEADER_NONE;
	monsters[mnum]._mpacksize = 0;
	// assert(monsters[mnum]._mvid == NO_VISION);
	monsters[mnum]._mvid = NO_VISION;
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

static void MonPlace(int mnum)
{
	MonsterStruct* mon;
	int mx, my;

	// set monster position to x/y with zero offset
	FixMonLocation(mnum);
	// move light/vision of the monster
	mon = &monsters[mnum];
	mx = mon->_mx;
	my = mon->_my;
	// assert(mon->_mlid == NO_LIGHT || (LightList[mon->_mlid]._lx == mx && LightList[mon->_mlid]._ly == my));
	//if (mon->_mlid != NO_LIGHT && !(mon->_mFlags & MFLAG_HIDDEN))
	//	ChangeLightXY(mon->_mlid, mon->_mpos);
	// if (mon->_mvid != NO_VISION)
		ChangeVisionXY(mon->_mvid, mon->_mpos);
	// place monster in the new position
	dMonster[mx][my] = mnum + 1;
}

static void MonStartStand(int mnum)
{
	RemoveMonFromMap(mnum);
	MonPlace(mnum);
	StartStand(mnum);
}

static void MonStopWalk(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	int x, y;

	// assert(mon->_mmode != MM_STONE);
	if (mon->_mmode != MM_WALK)
		return;

	x = (unsigned)mon->_mpos.x / DUN_WIDTH;
	y = (unsigned)mon->_mpos.y / DUN_WIDTH;
	mon->_mx = x;
	mon->_my = y;
	MonStartStand(mnum);
}

static int MonTeleport(int mnum, int tx, int ty, int dir)
{
	MonsterStruct* mon = &monsters[mnum];
	int i, oldx, oldy, newx, newy, rx;
	// assert(mon->_mmode != MM_DEATH && mon->_mmode != MM_STONE);
	AssertFixMonLocation(mnum);

	oldx = mon->_mx;
	oldy = mon->_my;
	rx = random_(100, NUM_DIRS);
	static_assert(DBORDERX >= 1, "MonTeleport expects a large enough border I.");
	static_assert(DBORDERY >= 1, "MonTeleport expects a large enough border II.");
	for (i = 0; i < lengthof(offset_x); i++, rx = (rx + 1) & 7) {
		newx = tx + offset_x[rx];
		newy = ty + offset_y[rx];
		// assert(IN_DUNGEON_AREA(newx, newy));
		if (newx != oldx && newy != oldy && PosOkMonst(mnum, newx, newy)) {
			mon->_mx = newx;
			mon->_my = newy;
			// assert(OPPOSITE(rx) == GetDirection(newx, newy, tx, ty));
			dir = rx;
			RemoveMonFromMap(mnum);
			MonPlace(mnum);
			MonLeaveLeader(mnum);
			break;
		}
	}
	return dir;
}

static void MonGetKnockback(int mnum, int dir)
{
	MonsterStruct* mon = &monsters[mnum];
	int oldx, oldy, newx, newy;
	// assert(mon->_mmode != MM_DEATH && mon->_mmode != MM_STONE);
	AssertFixMonLocation(mnum);

	oldx = mon->_mx;
	oldy = mon->_my;
	if (PathWalkable(oldx, oldy, dir2pdir[dir])) {
		newx = oldx + offset_x[dir];
		newy = oldy + offset_y[dir];
		if (PosOkMonster(mnum, newx, newy)) {
			mon->_mx = newx;
			mon->_my = newy;
			RemoveMonFromMap(mnum);
			MonPlace(mnum);
			MonLeaveLeader(mnum);
		}
	}
}

void MonHitByPlr(int mnum, int pnum, int dam, unsigned hitflags, int dir)
{
	MonsterStruct* mon;
	bool knockback, stun;

	if ((unsigned)mnum >= MAXMONSTERS) {
		dev_fatal("Invalid monster %d getting hit by player", mnum);
	}
	if ((unsigned)pnum >= MAX_PLRS) {
		dev_fatal("Invalid player %d hitting monster %d", pnum, mnum);
	}
	mon = &monsters[mnum];
	// assert(mon->_mmode != MM_DEATH);
	if (pnum == mypnum) {
		NetSendCmdMonstDamage(mnum, mon->_mhitpoints);
	}
	PlayMonSfx(mnum, MS_GOTHIT);
	if (mon->_mmode != MM_STONE) {
		if (mon->_mFlags & MFLAG_CAN_BLEED && (hitflags & ISPL_FAKE_CAN_BLEED)
		 && random_(47, 64) < (((hitflags & ISPL_BLEED)) ? 8 : 1))
			AddMissile({ 0, 0 }, { 0, 0 }, 0, MIS_BLEED, MST_PLAYER, pnum, mnum);
		if (!(mon->_mFlags & MFLAG_NOGETHIT)) {
			knockback = (hitflags & ISPL_KNOCKBACK) != 0;
			stun = (dam << ((hitflags & ISPL_STUN) ? 3 : 2)) >= mon->_mmaxhp;
			if (knockback || stun) {
				MonStopWalk(mnum);
				if (knockback)
					MonGetKnockback(mnum, dir);
				if (stun && mon->_mType == MT_NBAT)
					dir = MonTeleport(mnum, plr._px, plr._py, dir);
				MonStartGetHit(mnum, OPPOSITE(dir));
			}
		}
	}
}

void MonHitByMon(int defm, int offm, int dam, unsigned hitflags, int dir)
{
	MonsterStruct* dmon;
	bool knockback, stun;

	if ((unsigned)defm >= MAXMONSTERS) {
		dev_fatal("Invalid monster %d getting hit by monster/trap", defm);
	}
	dmon = &monsters[defm];
	// assert(dmon->_mmode != MM_DEATH);
	static_assert(MAX_MINIONS == MAX_PLRS, "MonHitByMon requires that owner of a monster has the same id as the monster itself.");
	if (/*defm >= MAX_MINIONS && (*/offm == mypnum/* || offm < 0)*/) {
		NetSendCmdMonstDamage(defm, dmon->_mhitpoints);
	}
	PlayMonSfx(defm, MS_GOTHIT);
	if (dmon->_mmode != MM_STONE) {
		if ((dmon->_mFlags & MFLAG_CAN_BLEED) && (hitflags & ISPL_FAKE_CAN_BLEED)
		 && random_(47, 64) < ((hitflags & ISPL_BLEED) ? 8 : 1))
			AddMissile({ 0, 0 }, { 0, 0 }, 0, MIS_BLEED, offm >= 0 ? MST_MONSTER : MST_OBJECT, offm, defm);
		if (!(dmon->_mFlags & MFLAG_NOGETHIT)) {
			knockback = (hitflags & ISPL_KNOCKBACK) != 0;
			stun = (dam << ((hitflags & ISPL_STUN) ? 3 : 2)) >= dmon->_mmaxhp;
			if (knockback || stun) {
				MonStopWalk(defm);
				if (knockback)
					MonGetKnockback(defm, dir);
				if (stun && dmon->_mType == MT_NBAT && offm >= 0)
					dir = MonTeleport(defm, monsters[offm]._mx, monsters[offm]._my, dir);
				MonStartGetHit(defm, OPPOSITE(dir));
			}
		}
	}
}

static void MonFallenFear(POS32 pos)
{
	MonsterStruct* mon;
	int i;

	for (i = 0; i < MAXMONSTERS; i++) {
		mon = &monsters[i];
		if (!MON_RELAXED // TODO: use LineClear instead to prevent retreat behind walls?
		 && mon->_mAI.aiType == AI_FALLEN
		 && abs(pos.x - mon->_mpos.x) < 5 * DUN_WIDTH
		 && abs(pos.y - mon->_mpos.y) < 5 * DUN_WIDTH
		 && mon->_mhitpoints != 0
		 && mon->_mAI.aiInt < 4) {
#if DEBUG
			assert(mon->_mAnims[MA_WALK].maFrames * mon->_mAnims[MA_WALK].maFrameLen * (8 - 2 * 0) < SQUELCH_MAX - SQUELCH_LOW);
			assert(mon->_mmode <= MM_INGAME_LAST);
#endif
			static_assert((8 - 2 * 0) * 12 < SQUELCH_MAX - SQUELCH_LOW, "MAI_Fallen might relax with retreat goal.");
			mon->_msquelch = SQUELCH_MAX; // prevent monster from getting in relaxed state
			mon->_mgoal = MGOAL_RETREAT;
			mon->_mgoalvar1 = 8 - 2 * mon->_mAI.aiInt; // RETREAT_DISTANCE
			mon->_mgoalvar2 = GetDirection(pos, mon->_mpos); // RETREAT_DIRECTION
		}
	}
}

static void MonDiabloDeath(int mnum)
{
	MonsterStruct* mon;
	int i;
	unsigned killLevel;

	for (i = 0; i < MAXMONSTERS; i++) {
		// commented out because this is a pointless complexity
		//if (i == mnum)
		//	continue;
		mon = &monsters[i];
		if (mon->_mmode > MM_INGAME_LAST)
			continue;
		mon->_mhitpoints = 0;
		RemoveMonFromMap(i);
		SetMonsterPos(i, mon->_mpos);
		//if (mon->_msquelch == 0)
		//	continue;
		// if (mnum < MAX_MINIONS)
			AddUnVision(mon->_mvid);
		if (mon->_mmode != MM_STONE) {
			NewMonsterAnim(i, MA_DEATH, mon->_mdir);
			mon->_mmode = MM_DEATH;
			dMonster[mon->_mx][mon->_my] = i + 1;
		}
	}
	mon = &monsters[mnum];
	mon->_mVar1 = 7 * gnTicksRate; // DIABLO_TICK
	PlaySfxLoc(USFX_DIABLOD, mon->_mpos);
	static_assert(MAX_LIGHT_RAD >= 8, "MonDiabloDeath needs at least light-radius of 8.");
	AddLight(mon->_mpos, 8);
	DoVision(mon->_mx, mon->_my, 8, true);

	// assert(currLvl._dLevelIdx == DLV_HELL4);
	killLevel = gnDifficulty + 1;
	for (i = 0; i < MAX_PLRS; i++) {
		// ensure the players are not processed and not sending level-delta
		// might produce a slight inconsistent state in case a player enters the level
		// while the diablo is still dying. TODO: find a better solution for hosted games?
		if (plx(i)._pActive && plx(i)._pDunLevel == DLV_HELL4) {
			plx(i)._pLvlChanging = TRUE;
			plx(i)._pInvincible = TRUE;
			// grant rank TODO: sync with other players?
			if (killLevel > plx(i)._pRank)
				plx(i)._pRank = killLevel;
		}
	}
}

static void SpawnLoot(int mnum, bool sendmsg)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	if (mon->_mFlags & MFLAG_NODROP) {
		return;
	}
	SetRndSeed(mon->_mRndSeed);
	switch (mon->_muniqtype - 1) {
	case UMT_GARBUD:
		// assert(QuestStatus(Q_GARBUD));
		SpawnTypeItem(mon->_mpos, CFDQ_GOOD, ITYPE_MACE, IMISC_NONE, sendmsg ? ICM_SEND_FLIP : ICM_DUMMY);
		return;
	case UMT_LAZARUS:
		//if (IsSfxStreaming(USFX_LAZ1)) // minitxtdata[TEXT_VILE13].sfxnr
			StopStreamSFX();
		break;
	case UMT_SKELKING:
	case UMT_BUTCHER:
		if (!IsMultiGame) {
			int idx = (mon->_muniqtype - 1 == UMT_BUTCHER) ? UITEM_CLEAVER : UITEM_SKCROWN;
			SpawnUnique(idx, mon->_mpos, sendmsg ? ICM_SEND_FLIP : ICM_DUMMY);
			return;
		}
		break;
	case UMT_ZAMPHIR:
		if (quests[Q_MUSHROOM]._qactive != QUEST_NOTAVAIL && currLvl._dLevelIdx == uniqMonData[UMT_ZAMPHIR].muLevelIdx) {
			SpawnQuestItemAt(IDI_BRAIN, mon->_mpos, sendmsg ? ICM_SEND_FLIP : ICM_DUMMY);
			return;
		}
		break;
#ifdef HELLFIRE
	case UMT_DEFILER:
		// assert(QuestStatus(Q_DEFILER));
		//if (IsSfxStreaming(USFX_DEFILER8)) // minitxtdata[TEXT_DEFILER5].sfxnr
			StopStreamSFX();
		// quests[Q_DEFILER]._qlog = FALSE;
		quests[Q_DEFILER]._qactive = QUEST_DONE;
		if (sendmsg)
			NetSendCmdQuest(Q_DEFILER, false); // recipient should not matter
		SpawnQuestItemAt(IDI_FANG, mon->_mpos, sendmsg ? ICM_SEND_FLIP : ICM_DUMMY);
		return;
	case UMT_NAKRUL:
		//    minitxtdata[TEXT_NAKRUL4].sfxnr   minitxtdata[TEXT_NAKRUL5].sfxnr   minitxtdata[TEXT_NAKRUL?].sfxnr
		//if (IsSfxStreaming(USFX_NAKRUL4) || IsSfxStreaming(USFX_NAKRUL5) || IsSfxStreaming(USFX_NAKRUL6))
			StopStreamSFX();
		quests[Q_NAKRUL]._qactive = QUEST_DONE;
		// quests[Q_NAKRUL]._qvar1 = quests[Q_NAKRUL]._qvar1 == QV_NAKRUL_BOOKOPEN ? QV_NAKRUL_DEADOPEN : QV_NAKRUL_DEAD; // set to new state so innocent monsters are not 'woke' -- does not sync if quest was done
		if (sendmsg)
			NetSendCmdQuest(Q_NAKRUL, false); // recipient should not matter
		/*SpawnMagicItem(ITYPE_SWORD, ICURS_GREAT_SWORD, mon->_mpos, sendmsg);
		SpawnMagicItem(ITYPE_STAFF, ICURS_WAR_STAFF, mon->_mpos, sendmsg);
		SpawnMagicItem(ITYPE_BOW, ICURS_LONG_WAR_BOW, mon->_mpos, sendmsg);*/
		SpawnMonItem(mnum, mon->_mpos, sendmsg); // double reward
		break;
#endif
	}
	SpawnMonItem(mnum, mon->_mpos, sendmsg);
}

static void MonInitKill(int mnum, int mpnum, bool sendmsg)
{
	MonsterStruct* mon;

	RemoveMonFromMap(mnum);

	mon = &monsters[mnum];
	SetMonsterPos(mnum, mon->_mpos);
	if (mon->_mmode != MM_STONE) {
		mon->_mmode = MM_DEATH;
		dMonster[mon->_mx][mon->_my] = mnum + 1;
		// TODO: might want to turn towards the offending enemy. Might not, though...
		NewMonsterAnim(mnum, MA_DEATH, mon->_mdir);
	}
	mon->_msquelch = SQUELCH_MAX; // prevent monster from getting in relaxed state
	mon->_mhitpoints = 0;
	// if (mnum < MAX_MINIONS) {
		AddUnVision(mon->_mvid);
	//} else {
		MonUpdateLeader(mnum);
		SpawnLoot(mnum, sendmsg);
	// }
	CheckQuestKill(mnum, sendmsg);
	if (sendmsg) {
		static_assert(MAXMONSTERS <= UCHAR_MAX, "MonInitKill uses mnum as pnum, which must fit to BYTE.");
		NetSendCmdMonstKill(mnum, mpnum);
	}

	if (mon->_mType == MT_DIABLO)
		MonDiabloDeath(mnum);
	else
		PlayMonSfx(mnum, MS_DEATH);

	MonFallenFear(mon->_mpos);
#ifdef HELLFIRE
	if ((mon->_mType >= MT_NACID && mon->_mType <= MT_XACID) || mon->_mType == MT_SPIDLORD)
#else
	if (mon->_mType >= MT_NACID && mon->_mType <= MT_XACID)
#endif
		AddMissile(mon->_mpos, { 0, 0 }, 0, MIS_ACIDPUD, MST_MONSTER, mnum, 1);
}

void MonKill(int mnum, int mpnum)
{
	bool sendmsg;

	if ((unsigned)mnum >= MAXMONSTERS) {
		dev_fatal("MonKill: Invalid monster %d", mnum);
	}
#if 0 // commented out because it seems to be an unnecessary complexity
	static_assert(MAX_MINIONS == MAX_PLRS, "MonKill requires that owner of a monster has the same id as the monster itself.");
	// check if it is a plr/golem vs. monster/golem -> the attacker('s owner) should send the message
	sendmsg = mpnum == mypnum;
	if (!sendmsg) {
		// not a kill by the local plr/golem -> check if the attacker is an active player on the level
		if ((unsigned)mpnum >= MAX_PLRS || !plx(mpnum)._pActive || plx(mpnum)._pLvlChanging || plx(mpnum)._pDunLevel != currLvl._dLevelIdx) {
			// select the first active player on the level
			for (int pnum = 0; pnum < MAX_PLRS; pnum++) {
				if (plr._pActive && !plr._pLvlChanging && plr._pDunLevel == currLvl._dLevelIdx) {
					sendmsg = pnum == mypnum;
					break;
				}
			}
		}
	}
#else
	sendmsg = true;
#endif

	MonInitKill(mnum, mpnum, sendmsg);
}

void MonSyncKill(int mnum, POS32 pos, int pnum)
{
	if ((unsigned)mnum >= MAXMONSTERS) {
		dev_fatal("MonSyncKill: Invalid monster %d", mnum);
	}
#if 0
	if (monsters[mnum]._mmode == MM_DEATH || monsters[mnum]._mmode > MM_INGAME_LAST
	 || (monsters[mnum]._mmode == MM_STONE && monsters[mnum]._mhitpoints == 0)) {
#else
	if (monsters[mnum]._mhitpoints == 0 || monsters[mnum]._mmode > MM_INGAME_LAST) {
#endif
		return;
	}
	if (monsters[mnum]._mpos.x != pos.x || monsters[mnum]._mpos.y != pos.y) {
		RemoveMonFromMap(mnum);
		// dMonster[(unsigned)pos.x / DUN_WIDTH][(unsigned)pos.y / DUN_WIDTH] = mnum + 1;
		// SetMonsterPos(mnum, pos);
		monsters[mnum]._mpos = pos;
	}

	MonInitKill(mnum, pnum, false);
}

static bool MonDoStand(int mnum)
{
	MonsterStruct* mon;

	//if (((gdwGameLogicTurn + mnum) % 16) == 0)
	//	MonFindEnemy(mnum);

	mon = &monsters[mnum];
	mon->_mAnimData = mon->_mAnims[MA_STAND].maAnimData[mon->_mdir];
	mon->_mVar2++; // STAND_TICK

	return false;
}

static void MonChangeOffset(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];

	mon->_mpos.x += mon->_mVar4; // WALK_XVEL
	mon->_mpos.y += mon->_mVar5; // WALK_YVEL

	mon->_mVar1 -= mon->_mVar4; // WALK_XDIST
	mon->_mVar2 -= mon->_mVar5; // WALK_YDIST

	mon->_mVar4 = mon->_mVar6; // WALK_XVEL <- WALK_XVEL_MAX
	mon->_mVar5 = mon->_mVar7; // WALK_YVEL <- WALK_YVEL_MAX

	// assert(mon->_mlid == NO_LIGHT);
	//if (mon->_mlid != NO_LIGHT && !(mon->_mFlags & MFLAG_HIDDEN))
	//	ChangeLightXY(mon->_mlid, mon->_mpos);
	// if (mon->_mvid != NO_VISION)
		ChangeVisionXY(mon->_mvid, mon->_mpos);
}

static bool MonDoWalk(int mnum)
{
	MonsterStruct* mon;
	bool rv;

	MonChangeOffset(mnum);

	mon = &monsters[mnum];
	// assert(mon->_mAnimFrameLen == 1);
#ifdef HELLFIRE
	if (mon->_mType == MT_FLESTHNG && mon->_mAnimFrame == 1/*&& mon->_mAnimCnt == mon->_mAnimFrameLen - 1*/)
		PlayMonSfx(mnum, MS_SPECIAL);
#endif
	if (mon->_mVar1 == 0 && mon->_mVar2 == 0) { // WALK_XDIST, WALK_YDIST
		// MonStartStand(mnum);
		RemoveMonFromMap(mnum);
		mon->_mx = (unsigned)mon->_mpos.x / DUN_WIDTH;
		mon->_my = (unsigned)mon->_mpos.y / DUN_WIDTH;
		MonPlace(mnum);
		StartStand(mnum);
		rv = true;
	} else {
		rv = false;
	}

	return rv;
}

static bool MonHitMon(int offm, int defm, int hper, int mind, int maxd)
{
	unsigned hitFlags;
	bool ret;

	if ((unsigned)defm >= MAXMONSTERS) {
		dev_fatal("MonHitMon: Invalid monster %d", defm);
	}
	if (defm == offm || (defm >= MAX_MINIONS && offm >= MAX_MINIONS)) {
		return false; // monster vs. monster
	}
	// if (defm < MAX_MINIONS && offm < MAX_MINIONS && plx(defm)._pTeam == plx(offm)._pTeam)
	//	return false; // minion vs. minion
	if (!CheckMonsterHit(defm, &ret))
		return false;

	hper += 30 + 2 * monsters[offm]._mLevel;
	hper -= monsters[defm]._mArmorClass;
	if (CheckHit(hper) || monsters[defm]._mmode == MM_STONE) {
		int dam = RandRange(mind, maxd) << 6;
		monsters[defm]._mhitpoints -= dam;
		if (monsters[defm]._mhitpoints < (1 << 6)) {
			MonKill(defm, offm);
		} else {
			hitFlags = (monsters[offm]._mFlags & ISPL_HITFLAGS_MASK) | ISPL_FAKE_CAN_BLEED;
			static_assert((int)MFLAG_KNOCKBACK == (int)ISPL_KNOCKBACK, "MonHitMon uses _mFlags as hitFlags.");
			MonHitByMon(defm, offm, dam, hitFlags, monsters[offm]._mdir);
		}
		return true;
	}
	return false;
}

static bool MonHitPlr(int mnum, int pnum, int hper, int MinDam, int MaxDam)
{
	MonsterStruct* mon;
	int dam;
	unsigned hitFlags;

	if (mnum < MAX_MINIONS && plx(mnum)._pTeam == plr._pTeam)
		return false; // player vs. minion
	mon = &monsters[mnum];

	if (plr._pInvincible)
		return false;

	hper += 30 + (2 * mon->_mLevel);
	hper -= plr._pIAC;
	if (!CheckHit(hper))
		return false;

	if (PlrCheckBlock(pnum, mon->_mLevel, OPPOSITE(mon->_mdir)))
		return false;

	if (mon->_mType == MT_YZOMBIE && pnum == mypnum) {
		NetSendCmd(CMD_DECHP);
	}
	/*if (plr._pIFlags & ISPL_THORNS) {
		dam = RandRange(1, 3) << 6;
		mon->_mhitpoints -= dam;
		if (mon->_mhitpoints < (1 << 6))
			MonKill(mnum, pnum);
		else
			MonHitByPlr(mnum, pnum, dam, OPPOSITE(mon->_mdir));
	}*/
	dam = RandRange(MinDam, MaxDam) << 6;
	dam -= plr._pIAbsAnyHit + plr._pIAbsPhyHit;
	if (dam <= 0) {
		dam = 1;
	}
	if (mon->_mFlags & MFLAG_LIFESTEAL) {
		mon->_mhitpoints += dam;
		if (mon->_mhitpoints > mon->_mmaxhp)
			mon->_mhitpoints = mon->_mmaxhp;
	}
	if (!PlrDecHp(pnum, dam, DMGTYPE_NPC)) {
		hitFlags = (mon->_mFlags & ISPL_HITFLAGS_MASK) | ISPL_FAKE_CAN_BLEED;
		static_assert((int)MFLAG_KNOCKBACK == (int)ISPL_KNOCKBACK, "MonHitPlr uses _mFlags as hitFlags.");
		PlrHitByAny(pnum, mnum, dam, hitFlags, mon->_mdir);
	}
	return true;
}

static bool MonHitCallback(int mponum, int mnumHit)
{
	MonsterStruct* mon;
	int mnum, mode, Hit, MinDam, MaxDam;
	bool result;
	static_assert(MAXMONSTERS <= (1 << 16), "Hit mode information can not propagated to MonHitCallback.");
	mnum = mnumHit & 0xFFFF;
	mode = mnumHit >> 16;
	mon = &monsters[mnum];
	Hit = mon->_mHit;
	MinDam = mon->_mMinDamage;
	MaxDam = mon->_mMaxDamage;
	switch (mode) {
	case MOH_NORMAL: break;
	case MOH_QUICK: Hit += 10; MinDam -= 2; MaxDam -= 2; break;
	case MOH_HEAVY: Hit -= 20; MinDam += 4; MaxDam += 4; break;
	case MOH_SPECIAL:
		Hit = mon->_mHit2; MinDam = mon->_mMinDamage2; MaxDam = mon->_mMaxDamage2;
		break;
	case MOH_CHARGE:
		// TODO: prevent bleeding if MonsterAI is AI_RHINO ?
		Hit = 8 * mon->_mHit2; MinDam = mon->_mMinDamage2; MaxDam = mon->_mMaxDamage2;
		break;
	default: ASSUME_UNREACHABLE; break;
	}
	if (mponum >= 0) {
		{
			result = MonHitMon(mnum, mponum, Hit, MinDam, MaxDam);
			if (!result && mode == MOH_CHARGE && mon->_mAI.aiType == AI_RHINO) { /* mon->_mType < MT_NSNAKE || mon->_mType > MT_GSNAKE */
				// TODO: use MonHitByMon ?
				PlayMonSfx(mponum, MS_GOTHIT);
			}
		}
	} else {
		mponum = -(mponum + 1);
		if (mponum < MAX_PLRS) {
			result = MonHitPlr(mnum, mponum, Hit, MinDam, MaxDam);
			if (!result && mode == MOH_CHARGE && mon->_mAI.aiType == AI_RHINO) { /* mon->_mType < MT_NSNAKE || mon->_mType > MT_GSNAKE */
				PlrHitByAny(mponum, mnum, 0, ISPL_KNOCKBACK, mon->_mdir);
			}
		} else {
			mponum -= MAX_PLRS;
			ObjHitByAny(mponum);
		}
	}
	// does not matter
	return false;
}

static void MonTryH2HHit(int mnum, int mode)
{
	MonsterStruct* mon;
	int mx, my;

	mon = &monsters[mnum];
	mx = mon->_mVar4 - DUN_WIDTH / 2; // ATTACK_TARGET_X, SPATTACK_TARGET_X
	my = mon->_mVar5 - DUN_WIDTH / 2; // ATTACK_TARGET_Y, SPATTACK_TARGET_Y
	CheckHRectAreaHit({ mx, my, DUN_WIDTH, DUN_WIDTH }, MonHitCallback, (mode << 16) | mnum);
}

static bool MonDoAttack(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	// assert(mon->_mAnimFrameLen == 1);
	if (mon->_mAnimFrame == mon->_mAFNum/*&& mon->_mAnimCnt == 0*/) {
		MonTryH2HHit(mnum, MOH_NORMAL);
		if (mon->_mAI.aiType != AI_SNAKE)
			PlayMonSfx(mnum, MS_ATTACK);
	} else if (mon->_mFileNum == MOFILE_MAGMA && mon->_mAnimFrame == 9/*&& mon->_mAnimCnt == 0*/) {
		// mon->_mType >= MT_NMAGMA && mon->_mType <= MT_WMAGMA
		MonTryH2HHit(mnum, MOH_QUICK);
		PlayMonSfx(mnum, MS_ATTACK);
	} else if (mon->_mFileNum == MOFILE_THIN && mon->_mAnimFrame == 13/*&& mon->_mAnimCnt == 0*/) {
		// mon->_mType >= MT_RTHIN && mon->_mType <= MT_GTHIN
		MonTryH2HHit(mnum, MOH_HEAVY);
		PlayMonSfx(mnum, MS_ATTACK);
	} else if (mon->_mFileNum == MOFILE_SNAKE && mon->_mAnimFrame == 1/*&& mon->_mAnimCnt == 0*/)
		PlayMonSfx(mnum, MS_ATTACK);

	if (mon->_mAnimFrame == mon->_mAnimLen/*&& mon->_mAnimCnt == mon->_mAnimFrameLen - 1*/) {
		StartStand(mnum);
		return true;
	}

	return false;
}

static bool MonDoRAttack(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	// assert(mon->_mAnimFrameLen == 1);
	if (mon->_mAnimFrame == mon->_mAFNum/*&& mon->_mAnimCnt == 0*/) {
		const POS32 dp = { mon->_mVar4, mon->_mVar5 }; // RATTACK_TARGET_X, RATTACK_TARGET_Y
		AddMissile(mon->_mpos, dp, mon->_mdir, mon->_mVar1, MST_MONSTER, mnum, 0); // RATTACK_SKILL
		PlayMonSfx(mnum, MS_ATTACK);
	}

	if (mon->_mAnimFrame == mon->_mAnimLen/*&& mon->_mAnimCnt == mon->_mAnimFrameLen - 1*/) {
		StartStand(mnum);
		return true;
	}

	return false;
}

static bool MonDoRSpAttack(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	if (mon->_mAnimFrame == mon->_mAFNum2) {
		if (mon->_mAnimCnt == 0) {
			const POS32 dp = { mon->_mVar4, mon->_mVar5 }; // RSPATTACK_TARGET_X, RSPATTACK_TARGET_Y
			AddMissile(mon->_mpos, dp, mon->_mdir, mon->_mVar1, MST_MONSTER, mnum, 0); // RSPATTACK_SKILL
			PlayMonSfx(mnum, MS_SPECIAL);
		}

		if (++mon->_mAnimCnt < mon->_mAFLen2) {
			mon->_mFlags |= MFLAG_LOCK_ANIMATION;
		} else {
			mon->_mFlags &= ~MFLAG_LOCK_ANIMATION;
		}
	}
	// assert(mon->_mAnimFrameLen == 1);
	if (mon->_mAnimFrame == mon->_mAnimLen/*&& mon->_mAnimCnt == mon->_mAnimFrameLen - 1*/) {
		StartStand(mnum);
		return true;
	}

	return false;
}

static bool MonDoSpAttack(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	// assert(mon->_mAnimFrameLen == 1);
	if (mon->_mAnimFrame == mon->_mAFNum2/*&& mon->_mAnimCnt == 0*/)
		MonTryH2HHit(mnum, MOH_SPECIAL);

	if (mon->_mAnimFrame == mon->_mAnimLen/*&& mon->_mAnimCnt == mon->_mAnimFrameLen - 1*/) {
		StartStand(mnum);
		return true;
	}

	return false;
}

static bool MonDoFadein(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	// assert(mon->_mAnimFrameLen == 1);
	if (mon->_mVar8 != mon->_mAnimFrame/*|| mon->_mAnimCnt != mon->_mAnimFrameLen - 1*/) // FADE_END
		return false;
	mon->_mFlags &= ~MFLAG_REV_ANIMATION;
	// assert(mon->_mlid == NO_LIGHT);
	//if (mon->_mlid != NO_LIGHT) { // && !(mon->_mFlags & MFLAG_HIDDEN)) {
	//	ChangeLightRadius(mon->_mlid, MON_LIGHTRAD);
	//	ChangeLightXY(mon->_mlid, mon->_mpos);
	//}
	StartStand(mnum);
	return true;
}

static bool MonDoFadeout(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	// assert(mon->_mAnimFrameLen == 1);
	if (mon->_mVar8 != mon->_mAnimFrame/*|| mon->_mAnimCnt != mon->_mAnimFrameLen - 1*/) // FADE_END
		return false;
	mon->_mFlags &= ~MFLAG_REV_ANIMATION;
	//if (mon->_mType < MT_INCIN || mon->_mType > MT_HELLBURN) {
		mon->_mFlags |= MFLAG_HIDDEN;
		// assert(mon->_mlid == NO_LIGHT);
		//ChangeLightRadius(mon->_mlid, 0);
	//}
	StartStand(mnum);
	return true;
}

static bool MonDoHeal(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	/*if (mon->_mFlags & MFLAG_NOHEAL) {
		mon->_mFlags &= ~MFLAG_LOCK_ANIMATION;
		mon->_mmode = MM_SPATTACK;
		return false;
	}*/

	if (mon->_mAnimFrame == 1/*&& mon->_mAnimCnt == mon->_mAnimFrameLen - 1*/) {
		// assert(mon->_mAnimFrameLen == 1);
		mon->_mFlags &= ~MFLAG_REV_ANIMATION;
		if (mon->_mVar1 + mon->_mhitpoints < mon->_mmaxhp) { // HEAL_SPEED
			mon->_mhitpoints = mon->_mVar1 + mon->_mhitpoints;
			mon->_mFlags |= MFLAG_LOCK_ANIMATION;
		} else {
			mon->_mhitpoints = mon->_mmaxhp;
			// MonStartSpStand(mnum, mon->_mdir);
			mon->_mFlags &= ~MFLAG_LOCK_ANIMATION;
			mon->_mmode = MM_SPATTACK;
		}
	}
	return false;
}

static bool MonDoTalk(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	StartStand(mnum);
	// assert(mon->_mgoal == MGOAL_TALKING);
	mon->_mgoalvar1 = TRUE; // TALK_SPEAKING
	if (!IsSfxStreaming(minitxtdata[mon->_mgoalvar2].sfxnr)) // TALK_MESSAGE
		StartQTextMsg(mon->_mgoalvar2, !IsMultiGame /*mon->_mListener == mypnum*/); // TALK_MESSAGE
	return false;
}

static bool MonDoGotHit(int mnum)
{
	// assert(mon->_mAnimFrameLen == 1);
	if (monsters[mnum]._mAnimFrame == monsters[mnum]._mAnimLen/*&& mon->_mAnimCnt == mon->_mAnimFrameLen - 1*/) {
		StartStand(mnum);
		return true;
	}
	return false;
}

void DoEnding()
{
	// music_stop(); -- no need, music is already stopped at this point

	const char* vicSets[NUM_CLASSES] = {
		"gendata\\DiabVic2.smk", "gendata\\DiabVic3.smk", "gendata\\DiabVic1.smk",
#ifdef HELLFIRE
		"gendata\\DiabVic1.smk",
#endif
	};
	if (play_movie(vicSets[myplr._pClass], 0) == MPR_DONE
	 && play_movie("gendata\\Diabend.smk", 0) == MPR_DONE
	// they tried to play TMUSIC_L2 in vanilla but failed, because
	// music is stopped/paused in play_movie
	 && !IsMultiGame) // skip movie in multiplayer games to prevent overflow due to pending turns
		play_movie("gendata\\loopdend.smk", MOV_SKIP | MOV_LOOP);
}

static void PrepDoEnding()
{
	gbCineflag = true;
	NetSendCmd(CMD_RETOWN);
}

static bool MonDoDeath(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	if (mon->_mType == MT_DIABLO) {
		int dx = mon->_mpos.x - myview.dun.x;
		if (dx != 0) {
			if (dx < 0) {
				if (dx < -DUN_WIDTH)
					dx = -DUN_WIDTH;
			} else {
				if (dx > DUN_WIDTH)
					dx = DUN_WIDTH;
			}
			myview.dun.x += dx;
		}
		int dy = mon->_mpos.y - myview.dun.y;
		if (dy != 0) {
			if (dy < 0) {
				if (dy < -DUN_WIDTH)
					dy = -DUN_WIDTH;
			} else {
				if (dy > DUN_WIDTH)
					dy = DUN_WIDTH;
			}
			myview.dun.y += dy;
		}
		if (--mon->_mVar1 == 0) // DIABLO_TICK
			PrepDoEnding();
	} else if (mon->_mAnimFrame == mon->_mAnimLen/*&& mon->_mAnimCnt == mon->_mAnimFrameLen - 1*/) {
		// assert(mon->_mAnimFrameLen == 1); ! not true for many (hellfire) monsters, but it does not matter because the last frame is the dead 'animation'
		// TODO: RemoveMonFromGame ?
		mon->_mAnimCnt = -1;
		// reset squelch value to simplify MonFallenFear, sync_all_monsters and LevelDeltaExport
		mon->_msquelch = 0;
		mon->_mmode = mnum >= MAX_MINIONS ? ((mon->_mFlags & MFLAG_NOCORPSE) ? MM_UNUSED : MM_DEAD) : MM_RESERVED;
		if (mnum >= MAX_MINIONS)
			nummonsters--;
		dMonster[mon->_mx][mon->_my] = 0;
	}
	return false;
}

static bool MonDoSpStand(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	// assert(mon->_mAnimFrameLen == 1);
	if (mon->_mAnimFrame == mon->_mAFNum2/*&& mon->_mAnimCnt == 0*/)
		PlayMonSfx(mnum, MS_SPECIAL);

	if (mon->_mAnimFrame == mon->_mAnimLen/*&& mon->_mAnimCnt == mon->_mAnimFrameLen - 1*/) {
		StartStand(mnum);
		return true;
	}

	return false;
}

static bool MonDoDelay(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	mon->_mdir = MonEnemyLastDir(mon);
	mon->_mAnimData = mon->_mAnims[MA_STAND].maAnimData[mon->_mdir];

	if (mon->_mVar2-- <= 0) { // DELAY_TICK
		mon->_mmode = MM_STAND;
		mon->_mVar1 = MM_DELAY; // STAND_PREV_MODE
		// MonFindEnemy(mnum);
		return true;
	}

	return false;
}

static bool monster_posok(int mnum, int x, int y)
{
	if ((dFlags[x][y] & BFLAG_HAZARD) == 0)
		return true;
	return (monsters[mnum]._mMagicRes & MORS_FIRE_IMMUNE) == MORS_FIRE_IMMUNE;
}

static bool MonDoCharge(int mnum)
{
	MonsterStruct* mon;
	int mx, my;
	POS32 np;

	mon = &monsters[mnum];
	mx = (unsigned)mon->_mpos.x / DUN_WIDTH;
	my = (unsigned)mon->_mpos.y / DUN_WIDTH;

	assert(dMonster[mx][my] == mnum + 1);
	dMonster[mx][my] = 0;
	np = mon->_mpos;
	np.x += mon->_mVar7; // CHARGE_VELO_X
	np.y += mon->_mVar8; // CHARGE_VELO_Y
	mx = (unsigned)np.x / DUN_WIDTH;
	my = (unsigned)np.y / DUN_WIDTH;
	// assert(monsters[mnum]._mFileNum != MOFILE_SNAKE || (monsters[mnum]._mAnims[MA_ATTACK].maFrames == 13 && monsters[mnum]._mAnims[MA_ATTACK].maFrameLen == 1));
	// assert(monfiledata[MOFILE_SNAKE].moAnimFrameLen[MA_ATTACK] == 1);
	if (!PosOkMonst(mnum, mx, my) || (mon->_mAnimFrame == 13 && mon->_mFileNum == MOFILE_SNAKE)) {
		// assert(!(mon->_mFlags & MFLAG_HIDDEN));
		MonStartStand(mnum);
		/*if (mon->_mType >= MT_INCIN && mon->_mType <= MT_HELLBURN) {
			MonStartFadein(mnum, false);
			return;
		}*/
		PlayMonSfx(mnum, MS_GOTHIT);
		if (mon->_mType != MT_GBAT) { /* mon->_mAI.aiType == AI_BAT Foulwing? */
			// assert(mon->_mHit != 0);
			// assert(mon->_mMaxDamage2 != 0);

			RECT32 rect = { mx * DUN_WIDTH, my * DUN_WIDTH, DUN_WIDTH, DUN_WIDTH };
			CheckHRectAreaHit(rect, MonHitCallback, (MOH_CHARGE << 16) | mnum);
		}
	} else {
		SetMonsterPos(mnum, np);
		// assert(mon->_mvid == NO_VISION);
		// assert(mon->_mlid == NO_LIGHT);
		// ChangeLightXY(mon->_mlid, mon->_mpos);
		// ChangeVisionXY(mon->_mvid, mon->_mpos);

		//assert(dMonster[mx][my] == 0);
		//assert(dPlayer[mx][my] == 0);
		dMonster[mx][my] = mnum + 1;
		mon->_msquelch = SQUELCH_MAX; // prevent monster from getting in relaxed state
		// assert(mon->_mAnimFrameLen == 1);
		mon->_mAnimFrame += mon->_mVar6; // CHARGE_ANIM_ADD
		if (mon->_mAnimFrame > mon->_mAnimLen)
			mon->_mAnimFrame = 1;
	}
	return false;
}

static bool MonDoStone(int mnum)
{
	MonsterStruct* mon;

	mon = &monsters[mnum];
	if (mon->_mVar3 == MM_DEATH) {
		// TODO: RemoveMonFromGame ?
		// mon->_mAnimFrame = mon->_mAnimLen;
		// mon->_mAnimCnt = -1;
		// reset squelch value to simplify MonFallenFear, sync_all_monsters and LevelDeltaExport
		mon->_msquelch = 0;
		// assert(mnum >= MAX_MINIONS);
		// mon->_mmode = (mon->_mFlags & MFLAG_NOCORPSE) ? MM_UNUSED : MM_DEAD;
		mon->_mmode = MM_UNUSED;
		nummonsters--;
	}

	return false;
}

static void MonWalkDir(int mnum, int md)
{
	MonsterStruct* mon;
	int walkFrame = 0;
	int walkFrameCnt/* = 0*/;

	mon = &monsters[mnum];
	if (MON_JUST_WALKED) {
		walkFrame = mon->_mVar4;    // WALK_LAST_FRAME
		walkFrameCnt = mon->_mVar5; // WALK_LAST_CNT
	}

	NewMonsterAnim(mnum, MA_WALK, md);

	MonStartWalk(mnum, md);

	if (walkFrame != 0) {
		mon->_mAnimFrame = walkFrame;
		mon->_mAnimCnt = walkFrameCnt;
	}
}

void ActivateSpawn(int mnum, POS32 pos, int dir)
{
	int x, y;

	x = (unsigned)pos.x / DUN_WIDTH;
	y = (unsigned)pos.y / DUN_WIDTH;
	dMonster[x][y] = mnum + 1;
	SetMonsterPos(mnum, pos);
	MonStartSpStand(mnum, dir);
	monsters[mnum]._msquelch = SQUELCH_MAX; // prevent monster from getting in relaxed state
}

static void GroupUnity(int mnum)
{
	MonsterStruct *mon, *leader, *bmon;
	int ma;
	bool clear;

	mon = &monsters[mnum];
	// track/update enemy
	MonFindEnemy(mnum);
	// check if the leader is still available and update its squelch value + enemy location
	if (mon->_mleader != MON_NO_LEADER) {
		leader = &monsters[mon->_mleader];
		clear = LineClearPos(mon->_mpos, leader->_mpos);
		if (clear
		 && abs(mon->_mx - leader->_mx) <= MON_PACK_DISTANCE
		 && abs(mon->_my - leader->_my) <= MON_PACK_DISTANCE) {
			if (mon->_mleaderflag == MLEADER_AWAY) {
				leader->_mpacksize++;
				mon->_mleaderflag = MLEADER_PRESENT;
			}
		} else if (mon->_mleaderflag == MLEADER_PRESENT) { // MonLeaveLeader
			mon->_mleaderflag = MLEADER_AWAY;
			leader->_mpacksize--;
		}
		if (mon->_mleaderflag == MLEADER_PRESENT) {
			if (mon->_msquelch > leader->_msquelch) {
				leader->_mlastx = mon->_mlastx; // BUGFIX: use _mlastx instead of _mx (fixed)
				leader->_mlasty = mon->_mlasty; // BUGFIX: use _mlasty instead of _my (fixed)
				leader->_msquelch = mon->_msquelch - 1;
			}
			if (leader->_mFlags & MFLAG_GARG_STONE) {
				leader->_mFlags &= ~(MFLAG_LOCK_ANIMATION | MFLAG_GARG_STONE);
			}
		}
	}
	// update squelch value + enemy location of the pack monsters
	if (mon->_mpacksize != 0) {
		// assert(mnum + MON_PACK_SIZE <= MAXMONSTERS);
		for (ma = mnum + 1; ma < mnum + MON_PACK_SIZE; ma++) {
			bmon = &monsters[ma];
			if (bmon->_mleaderflag == MLEADER_PRESENT && bmon->_mleader == mnum) {
				if (mon->_msquelch > bmon->_msquelch) {
					bmon->_mlastx = mon->_mlastx; // BUGFIX: use _mlastx instead of _mx (fixed)
					bmon->_mlasty = mon->_mlasty; // BUGFIX: use _mlasty instead of _my (fixed)
					bmon->_msquelch = mon->_msquelch - 1;
				}
				if (bmon->_mFlags & MFLAG_GARG_STONE) {
					bmon->_mFlags &= ~(MFLAG_LOCK_ANIMATION | MFLAG_GARG_STONE);
				}
			}
		}
	}
}

static bool MonDirOK(int mnum, int mdir)
{
	int fx, fy;
	int x, y;
	int mcount, ma;

	x = monsters[mnum]._mx;
	y = monsters[mnum]._my;
	if (!PathWalkable(x, y, dir2pdir[mdir]))
		return false;

	fx = x + offset_x[mdir];
	fy = y + offset_y[mdir];
	static_assert(DBORDERX >= MON_PACK_DISTANCE, "DirOK expects a large enough border I.");
	static_assert(DBORDERY >= MON_PACK_DISTANCE, "DirOK expects a large enough border II.");
	assert(IN_DUNGEON_AREA(fx, fy));
	if (!PosOkMonst(mnum, fx, fy))
		return false;

	if (monsters[mnum]._mleaderflag == MLEADER_PRESENT) {
		return abs(fx - monsters[monsters[mnum]._mleader]._mx) <= MON_PACK_DISTANCE
		    && abs(fy - monsters[monsters[mnum]._mleader]._my) <= MON_PACK_DISTANCE;
	}
	mcount = monsters[mnum]._mpacksize;
	if (mcount == 0)
		return true;
	// assert(mnum + MON_PACK_SIZE <= MAXMONSTERS);
	for (ma = mnum + 1; ma < mnum + MON_PACK_SIZE; ma++) {
		if (monsters[ma]._mleaderflag == MLEADER_PRESENT && monsters[ma]._mleader == mnum
		 && abs(fx - monsters[ma]._mx) <= MON_PACK_DISTANCE
		 && abs(fy - monsters[ma]._my) <= MON_PACK_DISTANCE) {
			mcount--;
		}
	}
	return mcount == 0;
}

static int MonFindDir(int mnum, int md)
{
	int mdtemp;
	bool ok;

	// try desired direction
	ok = MonDirOK(mnum, md);
	if (!ok) {
		mdtemp = md;
		// Randomly go left or right
		if (random_(101, 2) != 0)
			ok = (md = (mdtemp - 1) & 7, MonDirOK(mnum, md))
			  || (md = (mdtemp + 1) & 7, MonDirOK(mnum, md));
		else
			ok = (md = (mdtemp + 1) & 7, MonDirOK(mnum, md))
			  || (md = (mdtemp - 1) & 7, MonDirOK(mnum, md));
		if (!ok) {
			// Randomly go further left or right
			if (random_(102, 2) != 0)
				ok = (md = (mdtemp + 2) & 7, MonDirOK(mnum, md))
				  || (md = (mdtemp - 2) & 7, MonDirOK(mnum, md));
			else
				ok = (md = (mdtemp - 2) & 7, MonDirOK(mnum, md))
				  || (md = (mdtemp + 2) & 7, MonDirOK(mnum, md));
		}
	}
	return ok ? md : -1;
}

static bool MonCallWalk(int mnum, int md)
{
	md = MonFindDir(mnum, md);
	if (md >= 0)
		MonWalkDir(mnum, md);
	//else
	//	MonFindEnemy(mnum); // prevent from stucking with an inaccessible enemy - not necessary if GroupUnity runs it unconditionally
	return md >= 0;
}

static bool MonDestWalk(int mnum, const MonEnemyStruct &nmInfo)
{
	MonsterStruct* mon;
	int8_t walkdir;
	bool (*Check)(int, int, int);
	int md;

	mon = &monsters[mnum];
	if (mon->_mFlags & MFLAG_SEARCH) {
		Check = (mon->_mFlags & MFLAG_CAN_OPEN_DOOR) != 0 ? PosOkMonst3 : PosOkMonst;
		if (mon->_mFlags & MFLAG_CAN_OPEN_DOOR)
			MonstCheckDoors(mon->_mpos);
		md = FindPath(Check, mnum, mon->_mx, mon->_my, mon->_mlastx, mon->_mlasty, &walkdir);
		if (md > 0) { // found path to the enemy -> go
			md = walkdir;
		} else if (md != 0) { // could not find path to the enemy -> just go in its generic direction
			md = nmInfo._meLastDir;
		} else { // enemy disappeared -> walk around randomly
			md = random_(145, NUM_DIRS);
			for (int i = 0; i < NUM_DIRS; i++) {
				if (MonDirOK(mnum, md)) {
					mon->_mlastx += offset_x[md];
					mon->_mlasty += offset_y[md];
					break;
				}
				md = (md + 1) & 7;
			}
		}
	} else {
		md = nmInfo._meLastDir;
	}

	return MonCallWalk(mnum, md);
}

static bool MonDumbWalk(int mnum, int md)
{
	bool ok;

	ok = MonDirOK(mnum, md);
	if (ok)
		MonWalkDir(mnum, md);

	return ok;
}

static bool MonRoundWalk(int mnum, int md, int* dir)
{
	int mdtemp;
	bool ok;

	if (*dir)
		md = (md - 2) & 7;
	else
		md = (md + 2) & 7;

	ok = MonDirOK(mnum, md);
	mdtemp = md;
	if (!ok) {
		if (*dir) {
			ok = (md = (mdtemp + 1) & 7, MonDirOK(mnum, md))
			  || (md = (mdtemp + 2) & 7, MonDirOK(mnum, md));
		} else {
			ok = (md = (mdtemp - 1) & 7, MonDirOK(mnum, md))
			  || (md = (mdtemp - 2) & 7, MonDirOK(mnum, md));
		}
	}
	if (ok) {
		MonWalkDir(mnum, md);
	} else {
		*dir = !*dir;
		ok = MonCallWalk(mnum, OPPOSITE(mdtemp));
	}
	return ok;
}

void MAI_Zombie(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int md;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	if (random_(103, 100) < 2 * mon->_mAI.aiInt + 10) {
		MonEnemyInfo(mnum, nmInfo);
		md = nmInfo._meRealDist;
		if (md >= 2) {
			if (md >= 2 * mon->_mAI.aiInt + 4) {
				md = mon->_mdir;
				if (random_(104, 100) < 2 * mon->_mAI.aiInt + 20) {
					md = random_(104, NUM_DIRS);
				}
			} else {
				md = nmInfo._meLastDir;
			}
			MonCallWalk(mnum, md);
		} else {
			MonStartAttack(mnum, nmInfo);
		}
	}
}

void MAI_SkelSd(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
		MonstCheckDoors(mon->_mpos);
	mon->_mdir = nmInfo._meLastDir;
	if (nmInfo._meRealDist >= 2) { // STAND_PREV_MODE
		if (mon->_mVar1 == MM_DELAY || (random_(106, 100) >= 35 - 4 * mon->_mAI.aiInt)) {
			MonDestWalk(mnum, nmInfo);
		} else {
			MonStartDelay(mnum, RandRange(16, 23) - 2 * mon->_mAI.aiInt);
		}
	} else {
		if (mon->_mVar1 == MM_DELAY || (random_(105, 100) < 2 * mon->_mAI.aiInt + 20)) {
			MonStartAttack(mnum, nmInfo);
		} else {
			MonStartDelay(mnum, RandRange(11, 18) - 2 * mon->_mAI.aiInt);
		}
	}
}

static void MonStartCharge(int mnum, const MonEnemyStruct &nmInfo)
{
	MonsterStruct* mon = &monsters[mnum];
	int dir, anim, chv;

	dir = nmInfo._meLastDir;
	anim = (mon->_mFileNum == MOFILE_RHINO) ? MA_SPECIAL :
			(mon->_mFileNum == MOFILE_SNAKE) ? MA_ATTACK : MA_WALK;
	NewMonsterAnim(mnum, anim, dir);

	MonLeaveLeader(mnum);

	mon->_mVar6 = mon->_mFileNum == MOFILE_SNAKE ? 1 : 0; // CHARGE_ANIM_ADD
	// mon->_mVar4 = nmInfo._mePos.x; // CHARGE_TARGET_X
	// mon->_mVar5 = nmInfo._mePos.y; // CHARGE_TARGET_Y

	chv = 3 * (DUN_WIDTH / 8); // 3 * mon->_mMaxVelo;

	POS32 v = GetVelo(mon->_mpos, nmInfo._mePos, chv);
	mon->_mVar7 = v.x; // CHARGE_VELO_X
	mon->_mVar8 = v.y; // CHARGE_VELO_Y
	// assert(dMonster[(unsigned)mon->_mpos.x / DUN_WIDTH][(unsigned)mon->_mpos.y / DUN_WIDTH] == mnum + 1);
	mon->_mmode = MM_CHARGE;
}

void MAI_Snake(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int dist, md;
	const BYTE pattern[6] = { 1, 1, 0, 7, 7, 0 };
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	// assert(!(mon->_mFlags & MFLAG_CAN_OPEN_DOOR));
	mon->_mdir = nmInfo._meLastDir;
	dist = nmInfo._meRealDist;
	if (dist >= 2) { // STAND_PREV_MODE
		if (dist == 2 && EnemyInLineMon(mnum, nmInfo) && mon->_mVar1 != MM_CHARGE) {
			PlayMonSfx(mnum, MS_ATTACK);
			MonStartCharge(mnum, nmInfo);
		} else if (mon->_mVar1 == MM_DELAY || random_(106, 100) >= 35 - 2 * mon->_mAI.aiInt) {
			// calculate the desired direction
			md = mon->_mdir + pattern[mon->_mgoalvar1]; // SNAKE_DIRECTION_DELTA
			md = md & 7;
			mon->_mgoalvar1++;
			if (mon->_mgoalvar1 >= lengthof(pattern))
				mon->_mgoalvar1 = 0;
			// check if it is matching with the current one
			md = md - mon->_mgoalvar2; // SNAKE_DIRECTION
			if (md != 0) {
				md = (md + NUM_DIRS) & 7;
				if (md < 4) {
					// adjust the direction to the right
					md = 1;
				} else if (md == 4) {
					// turn around
					md = 4;
				} else {
					// adjust the direction to the left
					md = 7;
				}
				mon->_mgoalvar2 = (mon->_mgoalvar2 + md) & 7;
			}
			if (!MonDumbWalk(mnum, mon->_mgoalvar2))
				MonDestWalk(mnum, nmInfo);
		} else {
			MonStartDelay(mnum, RandRange(16, 23) - mon->_mAI.aiInt);
		}
	} else { // STAND_PREV_MODE
		if (mon->_mVar1 == MM_DELAY
		 || mon->_mVar1 == MM_CHARGE
		 || (random_(105, 100) < mon->_mAI.aiInt + 20)) {
			MonStartAttack(mnum, nmInfo);
		} else
			MonStartDelay(mnum, RandRange(11, 18) - mon->_mAI.aiInt);
	}
}

void MAI_Bat(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int md, v, dist;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	// commented out because only a single retreating, unique monster would benefit from this
	// if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
	//	MonstCheckDoors(mon->_mpos);
	mon->_mdir = nmInfo._meLastDir;
	if (mon->_mgoal == MGOAL_RETREAT) {
		md = mon->_mdir;
		if (mon->_mgoalvar1 == 0) { // RETREAT_FINISHED
			mon->_mgoalvar1++;
			md = OPPOSITE(md);
		} else {
			mon->_mgoal = MGOAL_NORMAL;
			// md = random_(108, 2) != 0 ? left[md] : right[md];
			md = (md + 2 * random_(108, 2) - 1) & 7;
		}
		MonCallWalk(mnum, md);
		return;
	}

	v = random_(107, 100);
	dist = nmInfo._meRealDist;
	if (mon->_mType == MT_GBAT
	 && dist >= 5
	 && v < 4 * mon->_mAI.aiInt + 33
	 && EnemyInLineMon(mnum, nmInfo)) {
		MonStartCharge(mnum, nmInfo);
	} else if (dist >= 2) {
		if (((unsigned)mon->_mVar2 > MON_WALK_DELAY && v < mon->_mAI.aiInt + 13) // STAND_TICK
		 || (MON_JUST_WALKED && v < mon->_mAI.aiInt + 63)) {
			MonDestWalk(mnum, nmInfo);
		}
	} else if (v < 4 * mon->_mAI.aiInt + 8) {
		MonStartAttack(mnum, nmInfo);
		mon->_mgoal = MGOAL_RETREAT;
		mon->_mgoalvar1 = 0; // RETREAT_FINISHED
		if (mon->_mType == MT_XBAT) {
			AddMissile(nmInfo._mePos, { 0, 0 }, 0, MIS_LIGHTNING, MST_MONSTER, mnum, -1);
		}
	}
}

void MAI_SkelBow(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int v;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	// assert(!(mon->_mFlags & MFLAG_CAN_OPEN_DOOR));
	mon->_mdir = nmInfo._meLastDir;

	if (nmInfo._meRealDist < 4) {
		v = random_(110, 100);
		if (v < (70 + 8 * mon->_mAI.aiInt)) {
			if (MonDumbWalk(mnum, OPPOSITE(mon->_mdir)))
				return;
		}
	}

	// STAND_PREV_MODE
	if (mon->_mVar1 == MM_DELAY) {
		if (MON_HAS_ENEMY /*&& EnemyInLine(mnum, nmInfo)*/) {
			// assert(LineClearPos(mon->_mpos, nmInfo._mePos)); -- or just left the view, but who cares...
			MonStartRAttack(mnum, MIS_ARROW, nmInfo);
		} else {
			mon->_mVar1 = MM_STAND; // STAND_PREV_MODE
		}
	} else {
		MonStartDelay(mnum, RandRange(21, 24) - 4 * mon->_mAI.aiInt);
	}
}

void MAI_Fat(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int v;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	// assert(!(mon->_mFlags & MFLAG_CAN_OPEN_DOOR) || (mon->_mFlags & MFLAG_SEARCH));
	mon->_mdir = nmInfo._meLastDir;
	v = random_(111, 100);
	if (nmInfo._meRealDist >= 2) {
		if (((unsigned)mon->_mVar2 > MON_WALK_DELAY && v < 4 * mon->_mAI.aiInt + 20) // STAND_TICK
		 || (MON_JUST_WALKED && v < 4 * mon->_mAI.aiInt + 70)) {
			MonDestWalk(mnum, nmInfo);
		}
	} else if (v < 4 * mon->_mAI.aiInt + 15) {
		MonStartAttack(mnum, nmInfo);
	} else if (v < 5 * mon->_mAI.aiInt + 18) {
		MonStartSpAttack(mnum, nmInfo);
	}
}

void MAI_Sneak(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int md, dist, range, v;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	// mx = mon->_mx;
	// my = mon->_my;
	// commented out because dLight is not in-sync in multiplayer games and with the added
	// BFLAG_ALERT check there is not much point to this any more.
	// + dynamic light is now localized
	// TODO: change MonstPlace to prefer non-lit tiles in case of AI_SNEAK?
	//if (dLight[mx][my] == MAXDARKNESS && (dFlags[mx][my] & BFLAG_ALERT) == 0)) {
	//	return;
	//}

	MonEnemyInfo(mnum, nmInfo);
	// assert(!(mon->_mFlags & MFLAG_CAN_OPEN_DOOR));
	dist = nmInfo._meRealDist;
	range = 7 - mon->_mAI.aiInt;
	if (range < 4)
		range = 4;
	if (mon->_mgoal == MGOAL_NORMAL) {
		if (mon->_mVar1 == MM_GOTHIT) { // STAND_PREV_MODE
			mon->_mgoal = MGOAL_RETREAT;
#if DEBUG
			assert(mon->_mAnims[MA_WALK].maFrames * mon->_mAnims[MA_WALK].maFrameLen * (7 + 2) < SQUELCH_MAX - SQUELCH_LOW);
#endif
			static_assert(12 * (7 + 2) < SQUELCH_MAX - SQUELCH_LOW, "MAI_Sneak might relax with retreat goal.");
			mon->_mgoalvar1 = range + 2; // RETREAT_DISTANCE
		}
	} else {
		if (dist > range || --mon->_mgoalvar1 == 0) { // RETREAT_DISTANCE
			mon->_mgoal = MGOAL_NORMAL;
		}
	}
	md = nmInfo._meLastDir;
	if (mon->_mgoal != MGOAL_NORMAL) {
		// assert(mon->_mgoal == MGOAL_RETREAT);
		md = OPPOSITE(md);
		if (mon->_mType == MT_BSNEAK) {
			//md = random_(112, 2) != 0 ? left[md] : right[md];
			md = (md + 2 * random_(112, 2) - 1) & 7;
		}
	}
	mon->_mdir = md;
	v = random_(112, 100);
	range -= 2;
	// assert(range >= 2);
	if (dist < range && (mon->_mFlags & MFLAG_HIDDEN)) {
		MonStartFadein(mnum, false);
	} else if (dist > range && !(mon->_mFlags & MFLAG_HIDDEN)) {
		MonStartFadeout(mnum, true);
	} else if (mon->_mgoal == MGOAL_NORMAL || !MonCallWalk(mnum, mon->_mdir)) {
		// assert(mon->_mgoal == MGOAL_NORMAL || mon->_mgoal == MGOAL_RETREAT);
		mon->_mgoal = MGOAL_NORMAL;
		if (dist >= 2) {
			if (((unsigned)mon->_mVar2 > MON_WALK_DELAY && v < 4 * mon->_mAI.aiInt + 14) // STAND_TICK
			 || (MON_JUST_WALKED && v < 4 * mon->_mAI.aiInt + 64))
				MonDestWalk(mnum, nmInfo);
		} else {
			if (v < 4 * mon->_mAI.aiInt + 10)
				MonStartAttack(mnum, nmInfo);
		}
	}
}

/*void MAI_Fireman(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int mx, my, md;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	mx = mon->_mx;
	my = mon->_my;
	md = nmInfo._meRealDir;
	mon->_mdir = md;
	if (mon->_mgoal == MGOAL_NORMAL) {
		if (EnemyInLine(mnum, nmInfo)
		 && AddMissile(mon->_mpos, nmInfo._mePos, md, MIS_FIREMAN, MST_MONSTER, mnum, 0) != -1) {
			mon->_mmode = MM_CHARGE;
			mon->_mgoal = MGOAL_ATTACK;
			//mon->_mgoalvar1 = 0; // FIREMAN_ACTION_PROGRESS
		} else {
			if (nmInfo._meRealDist < 2) {
				MonTryH2HHit(mnum, MOH_NORMAL);
				mon->_mgoal = MGOAL_RETREAT;
				md = OPPOSITE(md);
			}
			if (!MonCallWalk(mnum, md)) {
				mon->_mgoal = MGOAL_ATTACK;
				MonStartFadein(mnum, false);
			}
		}
	} else if (mon->_mgoal == MGOAL_ATTACK) {
		if (++mon->_mgoalvar1 > 3) { // FIREMAN_ACTION_PROGRESS
			mon->_mgoal = MGOAL_NORMAL;
			mon->_mgoalvar1 = 0;
			MonStartFadeout(mnum, true);
		} else if (EnemyInLine(mnum, nmInfo)) {
			MonStartRAttack(mnum, MIS_KRULL, nmInfo);
		} else {
			MonStartDelay(mnum, RandRange(6, 13) - mon->_mAI.aiInt);
		}
	} else {
		assert(mon->_mgoal == MGOAL_RETREAT);
		mon->_mgoal = MGOAL_ATTACK;
		MonStartFadein(mnum, false);
	}
}*/

void MonCallToArms(int mnum, POS32 pos)
{
	MonsterStruct* mon = &monsters[mnum];
	int i, rad, amount;
	const int MAX_RAD = 5;
	rad = mon->_mAI.aiInt;
	//if (!(mon->_mFlags & MFLAG_NOHEAL)) {
		amount = mon->_mhitpoints + 2 * rad + 2;
		mon->_mhitpoints = std::min(mon->_mmaxhp, amount);
	//}
	if (rad > MAX_RAD) {
		rad = MAX_RAD;
	}
	amount = 2 * rad + 8;
	rad = 2 * rad + 4;
	rad = (DUN_WIDTH >> DUN_SHIFT) * (DUN_WIDTH >> DUN_SHIFT) * rad * rad;
	for (i = MAX_MINIONS; i < MAXMONSTERS; i++) {
		MonsterStruct *bmon = &monsters[i];
		if (bmon->_mmode > MM_INGAME_LAST || bmon->_mmode == MM_DEATH) continue;
		int dist = GetDunDistance2(mon->_mpos, bmon->_mpos);
		if (dist > rad) continue;
		if (!LineClearPos(mon->_mpos, bmon->_mpos)) continue;
		if (/*!MON_RELAXED && */(bmon->_mleader == MON_NO_LEADER || bmon->_mleader == mnum)) {
			bmon->_msquelch = SQUELCH_MAX; // prevent monster from getting in relaxed state
			if (bmon->_mAI.aiType == AI_FALLEN) {
#if DEBUG
				assert(bmon->_mAnims[MA_WALK].maFrames * bmon->_mAnims[MA_WALK].maFrameLen * (2 * MAX_RAD + 8) < SQUELCH_MAX - SQUELCH_LOW);
				assert(bmon->_mAnims[MA_ATTACK].maFrames * bmon->_mAnims[MA_ATTACK].maFrameLen * (2 * MAX_RAD + 8) < SQUELCH_MAX - SQUELCH_LOW);
				assert(amount * 13 < SQUELCH_MAX - SQUELCH_LOW);
#endif
				static_assert((2 * MAX_RAD + 8) * 13 < SQUELCH_MAX - SQUELCH_LOW, "MAI_Fallen might relax with attack goal.");
				bmon->_mgoal = MGOAL_ATTACK;
				bmon->_mgoalvar1 = amount; // FALLEN_ATTACK_AMOUNT
			}
			bmon->_mlastx = (unsigned)pos.x / DUN_WIDTH;
			bmon->_mlasty = (unsigned)pos.y / DUN_WIDTH;
		}
	}
}

void MAI_Fallen(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	// assert(!(mon->_mFlags & MFLAG_CAN_OPEN_DOOR));
	MonEnemyInfo(mnum, nmInfo);
	if (mon->_mgoal == MGOAL_NORMAL) {
		if (MON_HAS_ENEMY && random_(113, 48) == 0) {
			MonStartRSpAttack(mnum, MIS_CTA, nmInfo);
		} else {
			MAI_SkelSd(mnum);
		}
	} else if (mon->_mgoal == MGOAL_RETREAT) {
		if (--mon->_mgoalvar1 != 0) { // RETREAT_DISTANCE
			MonCallWalk(mnum, mon->_mgoalvar2); // RETREAT_DIRECTION
		} else {
			mon->_mgoal = MGOAL_NORMAL;
			mon->_mdir = OPPOSITE(mon->_mdir);
			StartStand(mnum);
		}
	} else {
		assert(mon->_mgoal == MGOAL_ATTACK);
		if (--mon->_mgoalvar1 != 0) { // FALLEN_ATTACK_AMOUNT
			if (nmInfo._meRealDist < 2) {
				MonStartAttack(mnum, nmInfo);
			} else {
				if (!MonDestWalk(mnum, nmInfo)) {
					// prevent isolated fallens from burnout
					int m = 12 - 1; // mon->_mAnims[MA_WALK].maFrameLen * mon->_mAnims[MA_WALK].maFrames - 1;
					if (mon->_msquelch > (unsigned)m)
						mon->_msquelch -= m;
				}
			}
		} else {
			mon->_mgoal = MGOAL_NORMAL;
		}
	}
}

void MAI_Cleaver(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	// assert(!(mon->_mFlags & MFLAG_CAN_OPEN_DOOR) || (mon->_mFlags & MFLAG_SEARCH));
	mon->_mdir = nmInfo._meLastDir;

	if (nmInfo._meRealDist >= 2)
		MonDestWalk(mnum, nmInfo);
	else
		MonStartAttack(mnum, nmInfo);
}

/*
 * AI for monsters using special or standard attacks.
 * Attempts to walk in a circle around the target.
 *
 * @param mnum: the id of the monster
 * @param aiParam1: whether the monster should use its special attack
 */
void MAI_Round(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int md, dist, v;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
		MonstCheckDoors(mon->_mpos);
	md = nmInfo._meLastDir;
	dist = nmInfo._meRealDist;
	v = random_(114, 100);
	if (dist >= 2 && mon->_msquelch == SQUELCH_MAX /*&& dTransVal[mon->_mx][mon->_my] == dTransVal[(unsigned)nmInfo._mePos.x / DUN_WIDTH][(unsigned)nmInfo._mePos.y / DUN_WIDTH]*/) {
		if (mon->_mgoal == MGOAL_MOVE || (dist >= 4 && random_(115, 4) == 0)) {
			if (mon->_mgoal != MGOAL_MOVE) {
				mon->_mgoal = MGOAL_MOVE;
				mon->_mgoalvar1 = 0;               // MOVE_DISTANCE
				mon->_mgoalvar2 = random_(116, 2); // MOVE_TURN_DIRECTION
			}
			if (mon->_mgoalvar1++ < 2 * dist/* || !MonDirOK(mnum, md)*/) {
				MonRoundWalk(mnum, md, &mon->_mgoalvar2); // MOVE_TURN_DIRECTION
			} else {
				mon->_mgoal = MGOAL_NORMAL;
			}
		}
	} else {
		mon->_mgoal = MGOAL_NORMAL;
	}

	if (mon->_mgoal == MGOAL_NORMAL) {
		if (dist >= 2) {
			if (((unsigned)mon->_mVar2 > MON_WALK_DELAY && v < 2 * mon->_mAI.aiInt + 28) // STAND_TICK
			 || (MON_JUST_WALKED && v < 2 * mon->_mAI.aiInt + 78)) {
				MonDestWalk(mnum, nmInfo);
			}
		} else if (v < 2 * mon->_mAI.aiInt + 23) {
			mon->_mdir = md;
			if (mon->_mAI.aiParam1 && mon->_mhitpoints < (mon->_mmaxhp >> 1) && random_(117, 2) != 0)
				MonStartSpAttack(mnum, nmInfo);
			else
				MonStartAttack(mnum, nmInfo);
		}
	}
}

/*
 * AI for monsters using special or standard ranged attacks.
 * Attempts to keep distance from the target, but tries to follow it if its out of sight.
 *
 * @param mnum: the id of the monster
 * @param aiParam1: the missile type to be launched at the end of the attack animation.
 * @param aiParam2: whether the monster should use its special attack
 */
void MAI_Ranged(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int md;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
		MonstCheckDoors(mon->_mpos);
	mon->_mdir = nmInfo._meLastDir;
	if (mon->_msquelch >= SQUELCH_MAX - 1 /* || mon->_menemy < 0*/) {
		bool walking = false;
		if (nmInfo._meRealDist < 4) {
			if (random_(119, 100) < (76 + 8 * mon->_mAI.aiInt))
				walking = MonCallWalk(mnum, OPPOSITE(mon->_mdir));
		}
		if (!walking) {
			md = std::max(1, 20 - mon->_mAI.aiInt);
			md = random_low(118, md); // STAND_PREV_MODE
			if (md == 0 || mon->_mVar1 == MM_DELAY) {
				if (EnemyInLine(mnum, nmInfo)) {
					if (mon->_mAI.aiParam2)
						MonStartRSpAttack(mnum, mon->_mAI.aiParam1, nmInfo);
					else
						MonStartRAttack(mnum, mon->_mAI.aiParam1, nmInfo);
				} else if (nmInfo._meRealDist >= 4
				 && random_(120, 100) < 10 * (mon->_mAI.aiInt + (nmInfo._meRealDist != 4 ? 4 : 0))) {
					MonDestWalk(mnum, nmInfo);
				}
			} else {
				MonStartDelay(mnum, md + 1);
			}
		}
	} else {
		MonDestWalk(mnum, nmInfo);
	}
}

/*
 * AI for monsters using special or standard ranged attacks.
 * Attempts to keep distance from the target, but tries to follow it if its out of sight or too far (8 subtiles).
 *
 * @param mnum: the id of the monster
 * @param aiParam1: the missile type to be launched at the end of the attack animation.
 * @param aiParam2: whether the monster should use its special attack
 */
static void MAI_RangedDist(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int md;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
		MonstCheckDoors(mon->_mpos);
	mon->_mdir = nmInfo._meLastDir;
	if (mon->_msquelch >= SQUELCH_MAX - 1 /* || (mon->_menemy < 0)*/) {
		bool walking = false;
		if (nmInfo._meRealDist < 4) {
			if (random_(119, 100) < (76 + 8 * mon->_mAI.aiInt))
				walking = MonCallWalk(mnum, OPPOSITE(mon->_mdir));
		}
		if (!walking) {
			md = std::max(1, 20 - mon->_mAI.aiInt);
			md = random_low(118, md); // STAND_PREV_MODE
			if (md == 0 || mon->_mVar1 == MM_DELAY) {
				if (nmInfo._meRealDist <= 8 && EnemyInLine(mnum, nmInfo)) {
					if (mon->_mAI.aiParam2)
						MonStartRSpAttack(mnum, mon->_mAI.aiParam1, nmInfo);
					else
						MonStartRAttack(mnum, mon->_mAI.aiParam1, nmInfo);
				} else if (nmInfo._meRealDist >= 4
				 && random_(120, 100) < 10 * (mon->_mAI.aiInt + (nmInfo._meRealDist != 4 ? 4 : 0))) {
					MonDestWalk(mnum, nmInfo);
				}
			} else {
				MonStartDelay(mnum, md + 1);
			}
		}
	} else {
		MonDestWalk(mnum, nmInfo);
	}
}

#ifdef HELLFIRE
static void MonConsumeCorpse(MonsterStruct* mon)
{
	int i, mx, my;

	mx = mon->_mx;
	my = mon->_my;
	//  1. find the last(top) corpse
	for (i = MAXMONSTERS - 1; i >= 0; i--) {
		mon = &monsters[i];
		if (mon->_mmode != MM_DEAD || mon->_mx != mx || mon->_my != my)
			continue;
		mon->_mmode = MM_UNUSED;
		static_assert(MAXMONSTERS < UCHAR_MAX, "ConsumeCorpse sends mnum in BYTE.");
		NetSendCmdBParam2(CMD_MONSTCORPSE, currLvl._dLevelIdx, i);
		break;
	}
}
#endif

void MAI_Scav(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	int i, maxhp, tmp;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	if (mon->_mhitpoints < (mon->_mmaxhp >> 1) && mon->_mgoal != MGOAL_HEALING) {
		MonLeaveLeader(mnum);
		mon->_mgoal = MGOAL_HEALING;
		mon->_mgoalvar1 = 0; // DEAD_MONSTER
		//mon->_mgoalvar2 = 0;
#if DEBUG
		assert(mon->_mAnims[MA_SPECIAL].maFrames * mon->_mAnims[MA_SPECIAL].maFrameLen * 9 < SQUELCH_MAX - SQUELCH_LOW);
		assert(mon->_mAnims[MA_WALK].maFrames * mon->_mAnims[MA_WALK].maFrameLen * 9 < SQUELCH_MAX - SQUELCH_LOW);
		assert(24 * 9 < SQUELCH_MAX - SQUELCH_LOW); // max delay of MAI_SkelSd
#endif
		static_assert(24 * 9 < SQUELCH_MAX - SQUELCH_LOW, "MAI_Scav might relax with healing goal.");
		mon->_mgoalvar3 = 9; // HEALING_ROUNDS
	}
	if (mon->_mgoal == MGOAL_HEALING) {
		if (mon->_mgoalvar3 != 0) {
			mon->_mgoalvar3--; // HEALING_ROUNDS
			if (mon->_mgoalvar1 != 0 // DEAD_MONSTER
			 && monsters[mon->_mgoalvar1 - 1]._mmode == MM_DEAD && mon->_mx == monsters[mon->_mgoalvar1 - 1]._mx && mon->_my == monsters[mon->_mgoalvar1 - 1]._my) {
				MonStartSpStand(mnum, mon->_mdir);
				maxhp = mon->_mmaxhp;
				//if (!(mon->_mFlags & MFLAG_NOHEAL)) {
#ifdef HELLFIRE
					mon->_mhitpoints += maxhp >> 3;
					if (mon->_mhitpoints > maxhp)
						mon->_mhitpoints = maxhp;
					if (mon->_mhitpoints == maxhp || mon->_mgoalvar3 == 0) { // HEALING_ROUNDS
						MonConsumeCorpse(mon);
					}
#else
					mon->_mhitpoints += mon->_mLevel << (6 - 2);
					if (mon->_mhitpoints > maxhp)
						mon->_mhitpoints = maxhp;
					if (mon->_mhitpoints >= (maxhp >> 1) + (maxhp >> 2))
						mon->_mgoal = MGOAL_NORMAL;
#endif
				//}
			} else {
				if (mon->_mgoalvar1 == 0 || monsters[mon->_mgoalvar1 - 1]._mmode != MM_DEAD) {
					INTPAIR corpses[MAXMONSTERS + 1];
					tmp = 0;
					int mindist = INT_MAX;
					for (i = MAXMONSTERS - 1; i >= 0; i--) {
						MonsterStruct* dmon = &monsters[i];
						if (dmon->_mmode != MM_DEAD) continue;
						// check if corpse is too far
						int dist = GetDunDistance2(mon->_mpos, dmon->_mpos);
						if (dist > (DUN_WIDTH >> DUN_SHIFT) * (DUN_WIDTH >> DUN_SHIFT) * 16) continue;
						// check if corpse is accessible and visible
						if (!LineClearPos(mon->_mpos, dmon->_mpos)) continue;
						if (mon->_mAI.aiInt > 2) {
							if (!PosOkMonst(mnum, dmon->_mx, dmon->_my)) continue;
							if (mon->_mAI.aiInt > 4) {
								int8_t walkdir;
								if (FindPath(PosOkMonst, mnum, mon->_mx, mon->_my, dmon->_mx, dmon->_my, &walkdir) < 0)
									continue;
							}
						}
						corpses[tmp] = { i, dist };
						tmp++;
						if (mindist > dist)
							mindist = dist;
					}
					if (tmp != 0) {
						// filter corpses which are relatively too far
						mindist += (DUN_WIDTH >> DUN_SHIFT) * (DUN_WIDTH >> DUN_SHIFT);
						for (i = tmp - 1; i >= 0; i--) {
							if (corpses[i].v1 > mindist) {
								tmp--;
								corpses[i] = corpses[tmp];
							}
						}
						tmp = random_low(0, tmp);
						tmp = corpses[tmp].v0 + 1;
					}
					mon->_mgoalvar1 = tmp; // DEAD_MONSTER
				}
				if (mon->_mgoalvar1 != 0) { // DEAD_MONSTER
					const MonsterStruct* dmon = &monsters[mon->_mgoalvar1 - 1]; // DEAD_MONSTER
					tmp = GetDirection(mon->_mx, mon->_my, dmon->_mx, dmon->_my);
					if (!MonCallWalk(mnum, tmp))
						mon->_mgoalvar3 = 0; // reset HEALING_ROUNDS to prevent back-and-forth with MAI_SkelSd
				}
			}
		}
		if (mon->_mhitpoints == mon->_mmaxhp) {
			mon->_mgoal = MGOAL_NORMAL;
		}
	}

	if (mon->_mmode == MM_STAND)
		MAI_SkelSd(mnum);
}

void MAI_Garg(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;

	if (mon->_mFlags & MFLAG_GARG_STONE) {
		if (mon->_mmode != MM_SPSTAND) {
			// assert(mon->_mmode != MM_STONE);
			MonStartSpStand(mnum, mon->_mdir);
			mon->_mFlags |= MFLAG_LOCK_ANIMATION;
		}
		if (MON_HAS_ENEMY) {
			MonEnemyInfo(mnum, nmInfo);
			// wake up if the enemy is close
			if (nmInfo._meRealDist < mon->_mAI.aiInt + 2) {
				mon->_mFlags &= ~(MFLAG_LOCK_ANIMATION | MFLAG_GARG_STONE);
			}
		}
		return;
	}

	if (MON_RELAXED || MON_ACTIVE)
		return;

	if (mon->_mhitpoints < (mon->_mmaxhp >> 1))
#ifndef HELLFIRE
//		if (!(mon->_mFlags & MFLAG_NOHEAL))
#endif
			mon->_mgoal = MGOAL_HEALING;
	if (mon->_mgoal == MGOAL_HEALING) {
		mon->_msquelch = SQUELCH_MAX;
		MonEnemyInfo(mnum, nmInfo);
		if (nmInfo._meRealDist >= mon->_mAI.aiInt + 2) {
			mon->_mgoal = MGOAL_NORMAL;
			MonStartHeal(mnum);
		} else if (mon->_mhitpoints == mon->_mmaxhp ||
		 !MonCallWalk(mnum, OPPOSITE(nmInfo._meLastDir))) {
			mon->_mgoal = MGOAL_NORMAL;
		}
	}
	AiProc[mon->_mAI.aiParam2](mnum);
}

/*
 * AI for ranged monsters using special ranged attacks or standard attacks.
 * Attempts to walk in a circle around the target.
 *
 * @param mnum: the id of the monster
 * @param aiParam1: the missile type to be launched at the end of the attack animation.
 * @param aiParam2: control parameter to reduce the frequency of ranged attacks.
 */
void MAI_RoundRanged(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int dist, v;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
		MonstCheckDoors(mon->_mpos);
	dist = nmInfo._meRealDist;
	//v = random_(121, 10000);
	if (dist >= 2 && mon->_msquelch == SQUELCH_MAX /*&& dTransVal[mon->_mx][mon->_my] == dTransVal[fx][fy]*/) {
		if (mon->_mgoal == MGOAL_MOVE || (dist > 2 && random_low(122, 4 << mon->_mAI.aiParam2) == 0)) {
			if (mon->_mgoal != MGOAL_MOVE) {
				mon->_mgoal = MGOAL_MOVE;
				mon->_mgoalvar1 = 0;               // MOVE_DISTANCE
				mon->_mgoalvar2 = random_(123, 2); // MOVE_TURN_DIRECTION
			}
			/*if (mon->_mgoalvar1++ >= 2 * dist && MonDirOK(mnum, nmInfo._meLastDir)) {
				mon->_mgoal = MGOAL_NORMAL;
			} else if (v < ((6 * (mon->_mAI.aiInt + 1)) >> mon->_mAI.aiParam2) && EnemyInLine(mnum, nmInfo)) {
				MonStartRSpAttack(mnum, mon->_mAI.aiParam1, nmInfo);
			} else {
				MonRoundWalk(mnum, nmInfo._meLastDir, &mon->_mgoalvar2); // MOVE_TURN_DIRECTION
			}*/
			if (mon->_mgoalvar1++ < 2 * dist || !EnemyInLine(mnum, nmInfo)/*|| !MonDirOK(mnum, nmInfo._meLastDir)*/) { // MOVE_DISTANCE
				MonRoundWalk(mnum, nmInfo._meLastDir, &mon->_mgoalvar2); // MOVE_TURN_DIRECTION
			} else {
				mon->_mgoal = MGOAL_NORMAL;
			}
		}
	} else {
		mon->_mgoal = MGOAL_NORMAL;
	}

	if (mon->_mgoal == MGOAL_NORMAL) {
		v = random_(124, 100);
		if (((dist > 2 && v < ((8 * (mon->_mAI.aiInt + 2)) >> mon->_mAI.aiParam2))
		        || v < ((8 * (mon->_mAI.aiInt + 1)) >> mon->_mAI.aiParam2))
			&& EnemyInLine(mnum, nmInfo)) {
			MonStartRSpAttack(mnum, mon->_mAI.aiParam1, nmInfo);
			return;
		} else if (dist >= 2) {
			if (v < 10 * (mon->_mAI.aiInt + 5)
			 || (MON_JUST_WALKED && v < 10 * (mon->_mAI.aiInt + 8))) {
				MonDestWalk(mnum, nmInfo);
				return;
			}
		} else if (v < 10 * (mon->_mAI.aiInt + 6)) {
			MonStartAttack(mnum, nmInfo);
			return;
		}
		MonStartDelay(mnum, RandRange(6, 13) - mon->_mAI.aiInt);
	}
}

/*
 * AI for ranged monsters using special ranged attacks or standard attacks.
 * Attempts to walk in a circle around the target. Ranged attack is limited to distance of 4.
 *
 * @param mnum: the id of the monster
 * @param aiParam1: the missile type to be launched at the end of the attack animation.
 */
void MAI_RoundRanged2(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int dist, v;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	dist = nmInfo._meRealDist;
	/*if (dist >= 5) {
		mon->_mgoal = MGOAL_NORMAL;
		MAI_SkelSd(mnum);
		return;
	}*/

	if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
		MonstCheckDoors(mon->_mpos);
	v = random_(121, 100);
	if (dist >= 2 && mon->_msquelch == SQUELCH_MAX /*&& dTransVal[mon->_mx][mon->_my] == dTransVal[(unsigned)nmInfo._mePos.x / DUN_WIDTH][(unsigned)nmInfo._mePos.y / DUN_WIDTH]*/) {
		if (mon->_mgoal == MGOAL_MOVE || (dist > 2 && dist < 5)) {
			if (mon->_mgoal != MGOAL_MOVE) {
				mon->_mgoal = MGOAL_MOVE;
				mon->_mgoalvar1 = 0;               // MOVE_DISTANCE
				mon->_mgoalvar2 = random_(123, 2); // MOVE_TURN_DIRECTION
			}
			if (mon->_mgoalvar1++ < 2 * dist || !EnemyInLine(mnum, nmInfo)/* || !MonDirOK(mnum, nmInfo._meLastDir)*/) {
				if (v < 5 * (mon->_mAI.aiInt + 16))
					MonRoundWalk(mnum, nmInfo._meLastDir, &mon->_mgoalvar2); // MOVE_TURN_DIRECTION
			} else {
				mon->_mgoal = MGOAL_NORMAL;
			}
		}
	} else {
		mon->_mgoal = MGOAL_NORMAL;
	}

	if (mon->_mgoal == MGOAL_NORMAL) {
		if (dist < 5 && (dist > 2 || v < 5 * (mon->_mAI.aiInt + 1)) && EnemyInLine(mnum, nmInfo)) {
			MonStartRSpAttack(mnum, mon->_mAI.aiParam1, nmInfo);
			return;
		}
		v = random_(124, 100);
		if (dist >= 2) {
			if (v < 10 * (mon->_mAI.aiInt + 5)
			 || (MON_JUST_WALKED && v < 10 * (mon->_mAI.aiInt + 8))) {
				MonDestWalk(mnum, nmInfo);
				return;
			}
		} else {
			if (v < 10 * (mon->_mAI.aiInt + 4)) {
				if (random_(124, 2) != 0)
					MonStartAttack(mnum, nmInfo);
				else
					MonStartRSpAttack(mnum, mon->_mAI.aiParam1, nmInfo);
				return;
			}
		}
		MonStartDelay(mnum, RandRange(6, 13) - mon->_mAI.aiInt);
	}
}

void MAI_Follow(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	int md, ld, i;
	bool (*Check)(int, int, int);

	if (MON_ACTIVE)
		return;
	Check = (mon->_mFlags & MFLAG_CAN_OPEN_DOOR) != 0 ? PosOkMonst3 : PosOkMonst;
	if (mon->_mFlags & MFLAG_CAN_OPEN_DOOR)
		MonstCheckDoors(mon->_mpos);
	static_assert(MAX_MINIONS == MAX_PLRS, "MAI_Follow requires that owner of a monster has the same id as the monster itself.");
	if (mon->_mgoal == MGOAL_NORMAL) {
		// go to the player
		int8_t walkdir;
		if (FindPath(Check, mnum, mon->_mx, mon->_my, plx(mnum)._px, plx(mnum)._py, &walkdir) > 3) {
			md = walkdir;
			MonCallWalk(mnum, md);
			return;
		}

		mon->_mgoal = MGOAL_MOVE;
		mon->_mgoalvar1 = 0; // MOVE_DIRECTION
	}
	// follow the gaze of the player
	ld = mon->_mdir;
	md = plx(mnum)._pdir;
	if (MonCallWalk(mnum, md)) {
		if (ld != OPPOSITE(mon->_mdir)) {
			return;
		}
		if (++mon->_mgoalvar1 <= 2) {
			return; // MOVE_DIRECTION
		}
		// had to turn twice -> give up following the gaze of the player
		MonStopWalk(mnum);
	}
	// walk around randomly
	mon->_mgoal = MGOAL_NORMAL;
	md = md + 2;
	for (i = 0; i < NUM_DIRS - 5; i++) {
		md = (md + 1) & 7;
		if (MonDirOK(mnum, md)) {
			MonWalkDir(mnum, md);
			break;
		}
	}
}

void MAI_Golem(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	if (MON_ACTIVE)
		return;
	// assert(mon->_msquelch == SQUELCH_MAX);
	if (MON_HAS_ENEMY) {
		MAI_Cleaver(mnum);
	}
	MAI_Follow(mnum);
}

void MAI_BldGolem(int mnum)
{
	MonsterStruct* mon;
	int mhp, php;

	MAI_Golem(mnum);

	mon = &monsters[mnum];
	for (int i = (mon->_mLevel - monsterdata[MT_BLDGOLEM].mLevel) >> 4; i >= 0; i--) {
		mhp = mon->_mhitpoints * plx(mnum)._pMaxHP;
		php = mon->_mmaxhp * plx(mnum)._pHitPoints;
		if (mhp == php) break;
		if (mhp > php) {
			if (php != 0 && mon->_mhitpoints > (1 << 6)) {
				mon->_mhitpoints -= 1;
				// PlrIncHp(mnum, 1);
				plx(mnum)._pHitPoints += 1;
				plx(mnum)._pHPBase += 1;
			}
		} else {
			if (mhp != 0 && plx(mnum)._pHitPoints > (1 << 6)) {
				// PlrDecHp(mnum, 1, DMGTYPE_UNKNOWN);
				plx(mnum)._pHitPoints -= 1;
				plx(mnum)._pHPBase -= 1;
				mon->_mhitpoints += 1;
			}
		}
		if (mnum == mypnum)
			gbRedrawFlags |= REDRAW_RECALC_HP;
	}
}

void MAI_MinionAx(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	if (MON_ACTIVE)
		return;
	if (MON_HAS_ENEMY) {
		MAI_SkelSd(mnum);
	}
	MAI_Follow(mnum);
}

void MAI_MinionBw(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	if (MON_ACTIVE)
		return;
	if (MON_HAS_ENEMY) {
		MAI_RangedDist(mnum);
	}
	MAI_Follow(mnum);
}

void MAI_SkelKing(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int nx, ny, md, v, dist;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	if (mon->_msquelch < SQUELCH_MAX) {
		assert(monsterdata[MT_SKING].mFlags & MFLAG_CAN_OPEN_DOOR);
		// assert(mon->_mFlags & MFLAG_CAN_OPEN_DOOR);
		MonstCheckDoors(mon->_mpos);
	}
	md = nmInfo._meLastDir;
	v = random_(126, 100);
	dist = nmInfo._meRealDist;
	if (dist >= 2 && mon->_msquelch == SQUELCH_MAX) {
		if (mon->_mgoal == MGOAL_MOVE || (dist > 2 && random_(127, 4) == 0)) {
			if (mon->_mgoal != MGOAL_MOVE) {
				mon->_mgoal = MGOAL_MOVE;
				mon->_mgoalvar1 = 0;               // MOVE_DISTANCE
				mon->_mgoalvar2 = random_(128, 2); // MOVE_TURN_DIRECTION
			}
			if ((mon->_mgoalvar1++ < 2 * dist && MonDirOK(mnum, md)) /*&& dTransVal[mon->_mx][mon->_my] == dTransVal[(unsigned)nmInfo._mePos.x / DUN_WIDTH][(unsigned)nmInfo._mePos.y / DUN_WIDTH]*/) {
				MonRoundWalk(mnum, md, &mon->_mgoalvar2); // MOVE_TURN_DIRECTION
			} else {
				mon->_mgoal = MGOAL_NORMAL;
			}
		}
	} else {
		mon->_mgoal = MGOAL_NORMAL;
	}

	if (mon->_mgoal == MGOAL_NORMAL) {
		if (((dist > 2 && v < 4 * mon->_mAI.aiInt + 35) || v < 6)
			&& MON_HAS_ENEMY /*&& EnemyInLine(mnum, nmInfo)*/) {
			// assert(LineClearPos(mon->_mpos, nmInfo._mePos)); -- or just left the view, but who cares...
			nx = mon->_mx + offset_x[md];
			ny = mon->_my + offset_y[md];
			if (PosOkMonst(mnum, nx, ny)) {
				v = mapSkelTypes[random_low(136, numSkelTypes)];
				v = SummonMonster(nx, ny, 0, v);
				if (v != -1) {
					MonStartSpStand(v, md);
					MonStartSpStand(mnum, md);
				}
			}
		} else if (dist < 2) {
			if (v < mon->_mAI.aiInt + 20) {
				MonStartAttack(mnum, nmInfo);
			}
		} else {
			v = random_(129, 100);
			if (v < mon->_mAI.aiInt + 25
			 || (MON_JUST_WALKED && v < mon->_mAI.aiInt + 75)) {
				MonDestWalk(mnum, nmInfo);
			} else {
				MonStartDelay(mnum, RandRange(11, 18) - mon->_mAI.aiInt);
			}
		}
	}
}

void MAI_Rhino(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int v, dist;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
		MonstCheckDoors(mon->_mpos);
	v = random_(131, 100);
	dist = nmInfo._meRealDist;
	if (dist >= 2 && mon->_msquelch == SQUELCH_MAX) {
		if (mon->_mgoal == MGOAL_MOVE || (dist >= 5 && random_(132, 4) != 0)) {
			if (mon->_mgoal != MGOAL_MOVE) {
				mon->_mgoal = MGOAL_MOVE;
				mon->_mgoalvar1 = 0;               // MOVE_DISTANCE
				mon->_mgoalvar2 = random_(133, 2); // MOVE_TURN_DIRECTION
			}
			if (mon->_mgoalvar1++ < 2 * dist /*&& dTransVal[mon->_mx][mon->_my] == dTransVal[(unsigned)nmInfo._mePos.x / DUN_WIDTH][(unsigned)nmInfo._mePos.y / DUN_WIDTH]*/) {
				MonRoundWalk(mnum, nmInfo._meLastDir, &mon->_mgoalvar2); // MOVE_TURN_DIRECTION
			} else {
				mon->_mgoal = MGOAL_NORMAL;
			}
		}
	} else {
		mon->_mgoal = MGOAL_NORMAL;
	}

	if (mon->_mgoal == MGOAL_NORMAL) {
		if (dist >= 5 && v < 2 * mon->_mAI.aiInt + 43
		 && EnemyInLineMon(mnum, nmInfo)) {
			PlayMonSfx(mnum, MS_SPECIAL);
			MonStartCharge(mnum, nmInfo);
		} else if (dist < 2) {
			if (v < 2 * mon->_mAI.aiInt + 28) {
				MonStartAttack(mnum, nmInfo);
			}
		} else {
			v = random_(134, 100);
			if (v < 2 * mon->_mAI.aiInt + 33
			 || (MON_JUST_WALKED && v < 2 * mon->_mAI.aiInt + 83)) {
				MonDestWalk(mnum, nmInfo);
			} else {
				MonStartDelay(mnum, RandRange(11, 18) - mon->_mAI.aiInt);
			}
		}
	}
}

#ifdef HELLFIRE
void MAI_Horkdemon(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int v, dist;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	// assert(!(mon->_mFlags & MFLAG_CAN_OPEN_DOOR));
	v = random_(131, 100);
	dist = nmInfo._meRealDist;
	if (dist >= 2 && mon->_msquelch == SQUELCH_MAX) {
		if (mon->_mgoal == MGOAL_MOVE || (dist >= 5 && random_(132, 4) != 0)) {
			if (mon->_mgoal != MGOAL_MOVE) {
				mon->_mgoal = MGOAL_MOVE;
				mon->_mgoalvar1 = 0;               // MOVE_DISTANCE
				mon->_mgoalvar2 = random_(133, 2); // MOVE_TURN_DIRECTION
			}
			if (mon->_mgoalvar1++ < 2 * dist /*&& dTransVal[mon->_mx][mon->_my] == dTransVal[(unsigned)nmInfo._mePos.x / DUN_WIDTH][(unsigned)nmInfo._mePos.y / DUN_WIDTH]*/) {
				MonRoundWalk(mnum, nmInfo._meLastDir, &mon->_mgoalvar2); // MOVE_TURN_DIRECTION
			} else {
				mon->_mgoal = MGOAL_NORMAL;
			}
		}
	} else {
		mon->_mgoal = MGOAL_NORMAL;
	}

	if (mon->_mgoal == MGOAL_NORMAL) {
		if (dist > 2 && v < 2 * mon->_mAI.aiInt + 43) {
			if (PosOkMonst(mnum, mon->_mx + offset_x[mon->_mdir], mon->_my + offset_y[mon->_mdir]) && nummonsters < MAXMONSTERS) {
				MonStartRSpAttack(mnum, MIS_HORKDMN, nmInfo);
			}
		} else if (dist < 2) {
			if (v < 2 * mon->_mAI.aiInt + 28) {
				MonStartAttack(mnum, nmInfo);
			}
		} else {
			v = random_(134, 100);
			if (v < 2 * mon->_mAI.aiInt + 33
			 || (MON_JUST_WALKED && v < 2 * mon->_mAI.aiInt + 83)) {
				MonDestWalk(mnum, nmInfo);
			} else {
				MonStartDelay(mnum, RandRange(11, 18) - mon->_mAI.aiInt);
			}
		}
	}
}
#endif

/*
 * AI for monsters using ranged attacks. Uses MIS_FLASH when the target is next to the monster.
 * Attempts to walk in a circle around the target. Retreats on low hp.
 * Uses fade in/out while moving.
 *
 * @param mnum: the id of the monster
 * @param aiParam1: the missile type to be launched at the end of the attack animation when the target is far away.
 */
void MAI_Counselor(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int md, v, dist;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
		MonstCheckDoors(mon->_mpos);
	md = nmInfo._meLastDir;
	dist = nmInfo._meRealDist;
	mon->_mdir = md;
	if (mon->_mgoal == MGOAL_NORMAL) {
		v = random_(121, 100);
		if (dist >= 2) {
			if (v < 5 * (mon->_mAI.aiInt + 10) && EnemyInLine(mnum, nmInfo)) {
				MonStartRAttack(mnum, mon->_mAI.aiParam1, nmInfo);
			} else if (random_(124, 128) < 39 && mon->_msquelch == SQUELCH_MAX) {
#if DEBUG
				assert((mon->_mAnims[MA_SPECIAL].maFrames - 1) * mon->_mAnims[MA_SPECIAL].maFrameLen * 2 +
					(mon->_mAnims[MA_WALK].maFrames - 1) * mon->_mAnims[MA_WALK].maFrameLen * (6 + 4) < SQUELCH_MAX - SQUELCH_LOW);
#endif
				static_assert((20 - 1) * 1 * 2 + (1 - 1) * 1 * (6 + 4) < SQUELCH_MAX - SQUELCH_LOW, "MAI_Counselor might relax with move goal.");
				mon->_mgoal = MGOAL_MOVE;
				mon->_mgoalvar1 = 6 + random_low(0, std::min(dist, 4)); // MOVE_DISTANCE
				mon->_mgoalvar2 = random_(125, 2);               // MOVE_TURN_DIRECTION
				MonStartFadeout(mnum, false);
			}
		} else {
			if (mon->_mVar1 == MM_FADEIN) // STAND_PREV_MODE
				v >>= 1;
			if (mon->_mVar1 != MM_FADEIN && mon->_mhitpoints < (mon->_mmaxhp >> 1) && MonFindDir(mnum, OPPOSITE(md)) >= 0) {
#if DEBUG
				assert((mon->_mAnims[MA_SPECIAL].maFrames - 1) * mon->_mAnims[MA_SPECIAL].maFrameLen * 2 +
					(mon->_mAnims[MA_WALK].maFrames - 1) * mon->_mAnims[MA_WALK].maFrameLen * 5 < SQUELCH_MAX - SQUELCH_LOW);
#endif
				static_assert((20 - 1) * 1 * 2 + (1 - 1) * 1 * 5 < SQUELCH_MAX - SQUELCH_LOW, "MAI_Counselor might relax with retreat goal.");
				mon->_mgoal = MGOAL_RETREAT;
				mon->_mgoalvar1 = 5; // RETREAT_DISTANCE
				MonStartFadeout(mnum, false);
			} else if (mon->_mVar1 == MM_DELAY || v < 2 * mon->_mAI.aiInt + 20) {
				MonStartRAttack(mnum, MIS_FLASH, nmInfo);
			}
		}
		if (mon->_mmode == MM_STAND && mon->_mAI.aiType != AI_LAZARUS) {
			v = std::max(1, RandRange(11, 18) - 2 * mon->_mAI.aiInt);
			MonStartDelay(mnum, v);
		}
	} else if (mon->_mgoal == MGOAL_RETREAT) {
		if (--mon->_mgoalvar1 == 0 // RETREAT_DISTANCE
		 || !MonCallWalk(mnum, OPPOSITE(md))) {
			mon->_mgoal = MGOAL_NORMAL;
			MonStartFadein(mnum, true);
		}
	} else {
		assert(mon->_mgoal == MGOAL_MOVE);
		if (dist >= 2 /*&& mon->_msquelch == SQUELCH_MAX && dTransVal[mon->_mx][mon->_my] == dTransVal[(unsigned)nmInfo._mePos.x / DUN_WIDTH][(unsigned)nmInfo._mePos.y / DUN_WIDTH]*/
		 && (--mon->_mgoalvar1 > 4 || (mon->_mgoalvar1 > 0 && !MonDirOK(mnum, md))) // MOVE_DISTANCE
		 && MonRoundWalk(mnum, md, &mon->_mgoalvar2)) { // MOVE_TURN_DIRECTION
			;
		} else {
			mon->_mgoal = MGOAL_NORMAL;
			MonStartFadein(mnum, true);
		}
	}
}

/*
 * AI for monsters using ranged attacks (MIS_MAGE normally, aiParam1 occasionally).
 * Uses MIS_FLASH when the target is next to the monster.
 * Attempts to walk in a circle around the target. Might move a bit when the enemy is far away.
 * Uses fade in/out while moving.
 *
 * @param mnum: the id of the monster
 * @param aiParam1: the missile type to be launched at the end of the attack animation when the target is far away.
 */
void MAI_Mage(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int md, v, dist;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	// if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
	//	MonstCheckDoors(mon->_mpos);
	md = nmInfo._meLastDir;
	dist = nmInfo._meRealDist;
	mon->_mdir = md;
	if (mon->_mgoal == MGOAL_NORMAL) {
		v = random_(121, 100);
		if (dist >= 2) {
			if (v < 5 * (mon->_mAI.aiInt + 10) && EnemyInLine(mnum, nmInfo)) {
				MonStartRAttack(mnum, v == (5 * (4 + 10) - 1) ? mon->_mAI.aiParam1 : MIS_MAGE /*mon->_mAI.aiParam2*/, nmInfo);
			} else if (mon->_msquelch >= SQUELCH_MAX && random_(124, 128) < 39) {
#if DEBUG
				assert((mon->_mAnims[MA_SPECIAL].maFrames - 1) * mon->_mAnims[MA_SPECIAL].maFrameLen * 2 +
					(mon->_mAnims[MA_WALK].maFrames - 1) * mon->_mAnims[MA_WALK].maFrameLen * (6 + 4) < SQUELCH_MAX - SQUELCH_LOW);
#endif
				static_assert((20 - 1) * 1 * 2 + (1 - 1) * 1 * (6 + 4) < SQUELCH_MAX - SQUELCH_LOW, "MAI_Mage might relax with move goal.");
				mon->_mgoal = MGOAL_MOVE;
				mon->_mgoalvar1 = 6 + random_low(0, std::min(dist, 4)); // MOVE_DISTANCE
				mon->_mgoalvar2 = random_(130, 2);               // MOVE_TURN_DIRECTION
				MonStartFadeout(mnum, false);
			} else if (mon->_msquelch < SQUELCH_MAX && mon->_msquelch >= SQUELCH_MAX - 20 && mon->_mVar1 != MM_DELAY) {
				static_assert((20 - 1) * 1 * 2 + (1 - 1) * 1 * 2 < SQUELCH_MAX - 20 - SQUELCH_LOW, "MAI_Mage might relax with retreat goal.");
				mon->_mgoal = MGOAL_RETREAT;
				mon->_mgoalvar1 = mon->_mAI.aiInt + 1; // RETREAT_DISTANCE
				MonStartFadeout(mnum, false);
			}
		} else {
			if (mon->_mVar1 == MM_FADEIN) // STAND_PREV_MODE
				v >>= 1;
			if (mon->_mVar1 == MM_DELAY || v < 2 * mon->_mAI.aiInt + 20) {
				MonStartRAttack(mnum, v < 10 ? MIS_FLASH : MIS_MAGE /*mon->_mAI.aiParam2*/, nmInfo);
			}
		}
		if (mon->_mmode == MM_STAND) {
			v = std::max(1, RandRange(11, 18) - 2 * mon->_mAI.aiInt);
			MonStartDelay(mnum, v);
		}
	} else if (mon->_mgoal == MGOAL_RETREAT) {
		if (--mon->_mgoalvar1 == 0 // RETREAT_DISTANCE
		 || !MonCallWalk(mnum, random_(130, NUM_DIRS))) {
			mon->_mgoal = MGOAL_NORMAL;
			MonStartFadein(mnum, true);
		}
	} else {
		assert(mon->_mgoal == MGOAL_MOVE);
		if (dist >= 2 /*&& mon->_msquelch == SQUELCH_MAX && dTransVal[mon->_mx][mon->_my] == dTransVal[(unsigned)nmInfo._mePos.x / DUN_WIDTH][(unsigned)nmInfo._mePos.y / DUN_WIDTH]*/
		 && (--mon->_mgoalvar1 > 4 || (mon->_mgoalvar1 > 0 && !MonDirOK(mnum, md))) // MOVE_DISTANCE
		 && MonRoundWalk(mnum, md, &mon->_mgoalvar2)) { // MOVE_TURN_DIRECTION
			;
		} else {
			mon->_mgoal = MGOAL_NORMAL;
			MonStartFadein(mnum, true);
		}
	}
}

void MAI_Garbud(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	if (MON_ACTIVE)
		return;

	mon->_mdir = MonEnemyLastDir(mon);
	if (mon->_mgoal == MGOAL_TALKING) {
		if (mon->_mgoalvar1) { // TALK_SPEAKING
			if (dFlags[mon->_mx][mon->_my] & BFLAG_ALERT) { // MON_TIMER
				//if (quests[Q_GARBUD]._qvar1 == QV_GARBUD_ATTACK && mon->_mVar8++ >= gnTicksRate * 6) {
				if (quests[Q_GARBUD]._qvar1 == QV_GARBUD_ATTACK && (IsMultiGame || !IsSfxStreaming(USFX_GARBUD4))) { // minitxtdata[TEXT_GARBUD4].sfxnr
					mon->_mgoal = MGOAL_NORMAL;
					// mon->_msquelch = SQUELCH_MAX;
				}
			} else {
				if (quests[Q_GARBUD]._qvar1 < QV_GARBUD_ATTACK)
					mon->_mgoalvar1 = FALSE; // TALK_INQUIRING
			}
		} else if (quests[Q_GARBUD]._qvar1 == QV_GARBUD_ATTACK) {
			// TODO: does not work when a player enters the level and the timer is running
			mon->_mgoal = MGOAL_NORMAL;
		}
	}

	if (mon->_mgoal != MGOAL_TALKING)
		MAI_Round(mnum);
}

void MAI_Zhar(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	if (MON_ACTIVE)
		return;

	mon->_mdir = MonEnemyLastDir(mon);
	if (mon->_mgoal == MGOAL_TALKING) {
		if (quests[Q_ZHAR]._qvar1 < QV_ZHAR_ATTACK) {
			// assert(zharlib != -1);
			int oi = dObject[themes[zharlib]._tsObjX][themes[zharlib]._tsObjY];
			// assert(oi != 0);
			if (oi != 0) {
				ObjectStruct* os = &objects[oi - 1];
				if (os->_oSelFlag == 0) {
					quests[Q_ZHAR]._qvar1 = QV_ZHAR_ATTACK;
					mon->_mgoalvar2 = TEXT_ZHAR2; // TALK_MESSAGE
					mon->_mmode = MM_TALK;
					NetSendCmdQuest(Q_ZHAR, true);
					return;
				}
			}
		}
		//if (quests[Q_ZHAR]._qvar1 == QV_ZHAR_ATTACK && mon->_mVar8++ >= gnTicksRate * 4/*!IsSfxStreaming(USFX_ZHAR2)*/) {
		if (quests[Q_ZHAR]._qvar1 == QV_ZHAR_ATTACK && (IsMultiGame || !IsSfxStreaming(USFX_ZHAR2))) { // minitxtdata[TEXT_ZHAR2].sfxnr
			// mon->_msquelch = SQUELCH_MAX;
			mon->_mgoal = MGOAL_NORMAL;
		}
		if (quests[Q_ZHAR]._qvar1 == QV_ZHAR_TALK1 && mon->_mgoalvar1) { // TALK_SPEAKING
			mon->_mgoalvar1 = FALSE; // TALK_INQUIRING
		}
	}

	if (mon->_mgoal != MGOAL_TALKING)
		MAI_Counselor(mnum);
}

void MAI_SnotSpil(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	if (MON_ACTIVE)
		return;

	mon->_mdir = MonEnemyLastDir(mon);

	switch (quests[Q_BANNER]._qvar1) {
	case QV_INIT: // quest not started -> skip
		return;
	case QV_BANNER_TALK1:
		// switch to new text if the player(s) left
		// assert(mon->_mgoal == MGOAL_TALKING);
		if (mon->_mgoalvar2 == TEXT_BANNER10 && !(dFlags[mon->_mx][mon->_my] & BFLAG_ALERT))
			mon->_mgoalvar2 = TEXT_BANNER11; // TALK_MESSAGE
		// if (mon->_mgoalvar1)
			mon->_mgoalvar1 = FALSE; // TALK_INQUIRING
		return;
	case QV_BANNER_GIVEN:
		// assert(mon->_mgoal == MGOAL_TALKING);
		// if (mon->_mgoalvar1)
			mon->_mgoalvar1 = FALSE; // TALK_INQUIRING
		return;
	case QV_BANNER_TALK2:
		//if (mon->_mVar8++ < gnTicksRate * 6) // MON_TIMER
		//	return; // wait till the sfx is running, but don't rely on IsSfxStreaming
		if (IsMultiGame || IsSfxStreaming(USFX_SNOT3)) // minitxtdata[TEXT_BANNER12].sfxnr
			return;
		//if (mon->_mListener == mypnum || !plx(mon->_mListener)._pActive || plx(mon->_mListener)._pDunLevel != currLvl._dLevelIdx) {
			NetSendCmd(CMD_OPENSPIL);
		//}
		return;
	case QV_BANNER_ATTACK:
		if (mon->_mgoal == MGOAL_TALKING) {
			// TODO: does not work when a player enters the level and the timer is running
			mon->_mgoal = MGOAL_NORMAL;
		}
		break;
	default:
		ASSUME_UNREACHABLE
		break;
	}

	MAI_Fallen(mnum);
}

void MAI_Lazarus(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	if (MON_ACTIVE)
		return;

	mon->_mdir = MonEnemyLastDir(mon);

	if (IsMultiGame) {
		if (mon->_mgoal == MGOAL_TALKING) {
			if (!mon->_mgoalvar1) { // TALK_INQUIRING
				if (quests[Q_BETRAYER]._qvar1 < QV_BETRAYER_TALK1) {
					assert(mon->_mgoalvar2 == TEXT_VILE13); // TALK_MESSAGE
					if (mon->_msquelch != SQUELCH_MAX)
						return;
					mon->_mmode = MM_TALK;
					// mon->_mListener = mypnum;
					quests[Q_BETRAYER]._qvar1 = QV_BETRAYER_TALK1;
					NetSendCmdQuest(Q_BETRAYER, true);
				} else {
					mon->_mgoal = MGOAL_NORMAL;
				}
			} else { // TALK_SPEAKING
				mon->_mgoal = MGOAL_NORMAL;
			}
		}
	} else {
		if (mon->_mgoal == MGOAL_TALKING) {
			if (!mon->_mgoalvar1) { // TALK_INQUIRING
				if (mon->_msquelch != SQUELCH_MAX)
					return;
				// assert(quests[Q_BETRAYER]._qvar1 < QV_BETRAYER_TALK1);
				// assert(myplr._px == LAZ_CIRCLE_X && myplr._py == LAZ_CIRCLE_Y);
				PlayInGameMovie("gendata\\fprst3.smk");
				mon->_mmode = MM_TALK;
				// mon->_mListener = mypnum;
			} else { // TALK_SPEAKING  minitxtdata[TEXT_VILE13].sfxnr
				if (IsSfxStreaming(USFX_LAZ1) && myplr._pmode == PM_STAND) // myplr._px == LAZ_CIRCLE_X && myplr._py == LAZ_CIRCLE_Y)
					return;
				DRLG_ChangeMap(7, 20, 11, 22/*, false*/);
				//RedoLightAndVision();
				// mon->_msquelch = SQUELCH_MAX;
				mon->_mgoal = MGOAL_NORMAL;
				quests[Q_BETRAYER]._qvar1 = QV_BETRAYER_TALK1;
			}
		}
	}

	MAI_Counselor(mnum);
}

void MAI_Lazhelp(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];

	if (MON_ACTIVE)
		return;

	mon->_mdir = MonEnemyLastDir(mon);

	if (mon->_mgoal == MGOAL_TALKING) {
		if (!IsMultiGame && quests[Q_BETRAYER]._qvar1 < QV_BETRAYER_TALK1)
			return;
		mon->_mgoal = MGOAL_NORMAL;
	}

	MAI_Ranged(mnum);
}

void MAI_Lachdanan(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	if (MON_RELAXED || MON_ACTIVE)
		return;

	mon->_mdir = MonEnemyLastDir(mon);

	if (quests[Q_VEIL]._qactive == QUEST_DONE) { // MON_TIMER
		//if (mon->_mVar8++ >= gnTicksRate * 32) {
		if (IsMultiGame || !IsSfxStreaming(USFX_LACH3)) { // minitxtdata[TEXT_VEIL11].sfxnr
			// mon->_mgoal = MGOAL_NORMAL;
			MonKill(mnum, -1);
		}
		return;
	}
	if (quests[Q_VEIL]._qactive == QUEST_ACTIVE) {
		if (mon->_mgoalvar2 == TEXT_VEIL9 && !(dFlags[mon->_mx][mon->_my] & BFLAG_ALERT))
			mon->_mgoalvar2 = TEXT_VEIL10; // TALK_MESSAGE
	}
	// assert(mon->_mgoal == MGOAL_TALKING);
	// if (mon->_mgoalvar1)
		mon->_mgoalvar1 = FALSE;
}

void MAI_Warlord(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	int pnum;

	if (MON_ACTIVE)
		return;

	mon->_mdir = MonEnemyLastDir(mon);

	switch (quests[Q_WARLORD]._qvar1) {
	case QV_INIT: // quest not started
	case QV_WARLORD_BOOK:
		if (!MON_HAS_ENEMY)
			return;
		quests[Q_WARLORD]._qvar1 = IsMultiGame ? QV_WARLORD_ATTACK : QV_WARLORD_TALK;
		pnum = mon->_menemy >= 0 ? mon->_menemy - 1 : -(mon->_menemy + 1);
		// assert(plr._pActive && plr._pDunLevel == currLvl._dLevelIdx && !plr._pLvlChanging);
		if (pnum == mypnum) {
			NetSendCmdQuest(Q_WARLORD, true);
		}
		mon->_mmode = MM_TALK;
		//mon->_mListener = mon->_menemy;
		//mon->_mVar8 = 0; // MON_TIMER
		return;
	case QV_WARLORD_TALK:
		//if (mon->_mVar8++ < gnTicksRate * 8) // MON_TIMER
		//	return; // wait till the sfx is running, but don't rely on IsSfxStreaming
		// assert(!IsMultiGame);
		if (/*!IsMultiGame &&*/ IsSfxStreaming(USFX_WARLRD1)) // minitxtdata[TEXT_WARLRD9].sfxnr
			return;
		quests[Q_WARLORD]._qvar1 = QV_WARLORD_ATTACK;
		//if (mon->_mListener == mypnum || !plx(mon->_mListener)._pActive || plx(mon->_mListener)._pDunLevel != currLvl._dLevelIdx) {
		//	NetSendCmdQuest(Q_WARLORD, true);
		//}
		// mon->_msquelch = SQUELCH_MAX;
	case QV_WARLORD_ATTACK:
		if (mon->_mgoal == MGOAL_TALKING) {
			// TODO: does not work when a player enters the level and the timer is running
			mon->_mgoal = MGOAL_NORMAL;
		}
		break;
	default:
		ASSUME_UNREACHABLE
		break;
	}

	// assert(mon->_mgoal == MGOAL_NORMAL);
		MAI_SkelSd(mnum);
}

static bool MonCloserWalk(int mnum, int md, int* dir)
{
	int mdtemp;
	bool ok;

	if (*dir)
		md = (md - 1) & 7;
	else
		md = (md + 1) & 7;

	ok = MonDirOK(mnum, md);
	mdtemp = md;
	if (!ok) {
		ok = (md = (mdtemp + 1) & 7, MonDirOK(mnum, md))
		  || (md = (mdtemp - 1) & 7, MonDirOK(mnum, md));
	}
	if (ok) {
		MonWalkDir(mnum, md);
	} else {
		*dir = !*dir;
		ok = MonCallWalk(mnum, OPPOSITE(mdtemp));
	}
	return ok;
}

void MAI_Closer(int mnum)
{
	MonsterStruct* mon = &monsters[mnum];
	MonEnemyStruct nmInfo;
	int md, dist, v;
	if (MON_RELAXED || MON_ACTIVE)
		return;

	MonEnemyInfo(mnum, nmInfo);
	if (mon->_msquelch < SQUELCH_MAX && (mon->_mFlags & MFLAG_CAN_OPEN_DOOR))
		MonstCheckDoors(mon->_mpos);
	md = nmInfo._meLastDir;
	dist = nmInfo._meRealDist;
	v = random_(114, 100);
	if (dist >= 2 && mon->_msquelch == SQUELCH_MAX /*&& dTransVal[mon->_mx][mon->_my] == dTransVal[(unsigned)nmInfo._mePos.x / DUN_WIDTH][(unsigned)nmInfo._mePos.y / DUN_WIDTH]*/) {
		if (mon->_mgoal == MGOAL_MOVE || (dist >= 2 && random_(115, 4) == 0)) {
			if (mon->_mgoal != MGOAL_MOVE) {
				mon->_mgoal = MGOAL_MOVE;
				mon->_mgoalvar1 = 0;               // MOVE_DISTANCE
				mon->_mgoalvar2 = random_(116, 2); // MOVE_TURN_DIRECTION
			}
			if (mon->_mgoalvar1++ < 2 * dist/* || !MonDirOK(mnum, md)*/) {
				MonCloserWalk(mnum, md, &mon->_mgoalvar2); // MOVE_TURN_DIRECTION
			} else {
				mon->_mgoal = MGOAL_NORMAL;
			}
		}
	} else {
		mon->_mgoal = MGOAL_NORMAL;
	}

	if (mon->_mgoal == MGOAL_NORMAL) {
		if (dist >= 2) {
			if (((unsigned)mon->_mVar2 > MON_WALK_DELAY && v < 2 * mon->_mAI.aiInt + 28) // STAND_TICK
			 || (MON_JUST_WALKED && v < 2 * mon->_mAI.aiInt + 78)) {
				MonDestWalk(mnum, nmInfo);
			}
		} else if (v < 2 * mon->_mAI.aiInt + 23) {
			MonStartAttack(mnum, nmInfo);
		}
	}
}

void ProcessMonsters()
{
	int mnum;
	bool alert, raflag;
	MonsterStruct* mon;

	for (mnum = 0; mnum < MAXMONSTERS; mnum++) {
		// gbGameLogicMnum = mnum;
		mon = &monsters[mnum];
		if (mon->_mmode > MM_INGAME_LAST)
			continue;
		if (IsMultiGame) {
			SetRndSeed(mon->_mAISeed);
			mon->_mAISeed = NextRndSeed();
		}
		if (mon->_mhitpoints < mon->_mmaxhp && mon->_mhitpoints != 0 /*&& !(mon->_mFlags & MFLAG_NOHEAL)*/) {
			mon->_mhitpoints += (mon->_mLevel + 1) >> 1;
			if (mon->_mhitpoints > mon->_mmaxhp)
				mon->_mhitpoints = mon->_mmaxhp;
		}

		alert = (dFlags[mon->_mx][mon->_my] & BFLAG_ALERT) != 0;
		if ((alert || MON_HAS_ENEMY) && (!MON_ACTIVE || (mon->_mFlags & MFLAG_GARG_STONE))) {
			MonFindEnemy(mnum);
			// commented out, because the player might went out of sight in the meantime
			// assert(MON_HAS_ENEMY || myplr._pInvincible);
		}
		if (alert) {
			if (MON_HAS_ENEMY) {
				if (mon->_msquelch == 0) {
					if (mon->_mType == MT_CLEAVER)
						PlaySfxLoc(USFX_CLEAVER, mon->_mpos);
#ifdef HELLFIRE
					else if (mon->_mType == MT_NAKRUL)
						PlaySfxLoc(quests[Q_NAKRUL]._qvar1 == QV_NAKRUL_BOOKOPEN ? USFX_NAKRUL4 : USFX_NAKRUL5, mon->_mpos);
					else if (mon->_mType == MT_DEFILER)
						PlaySfxLoc(USFX_DEFILER8, mon->_mpos);
#endif
				}
				mon->_msquelch = SQUELCH_MAX;
			}
		} else if (mon->_msquelch != 0 && mon->_mhitpoints == mon->_mmaxhp && mon->_mleaderflag != MLEADER_AWAY) {
			mon->_msquelch--;
			if (mon->_msquelch == 0) {
				// reset monster state to ensure sync in multiplayer games
				if (mon->_mmode == MM_DELAY)
					mon->_mmode = MM_STAND;
				if (mon->_mBaseFlags & MFLAG_GARG_STONE) {
					mon->_mFlags |= MFLAG_GARG_STONE;
					assert(mon->_mmode == MM_STAND || mon->_mmode == MM_SPSTAND);
				} else if (mon->_mBaseFlags & MFLAG_HIDDEN) {
					mon->_mFlags |= MFLAG_HIDDEN;
					assert(mon->_mmode == MM_STAND);
				} else {
					mon->_mFlags &= ~(MFLAG_HIDDEN | MFLAG_GARG_STONE);
					assert(mon->_mmode == MM_STAND);
				}
				mon->_menemy = 0;
				// mon->_menemyx = 0;
				// mon->_menemyy = 0;
				mon->_mlastx = 0;
				mon->_mlasty = 0;
				mon->_mVar1 = MM_STAND;           // STAND_PREV_MODE
				mon->_mVar2 = MON_WALK_DELAY + 1; // STAND_TICK
				assert(mon->_mgoal == MGOAL_NORMAL || mon->_mgoal == MGOAL_TALKING);
			}
		}

		while (true) {
			AiProc[mon->_mAI.aiType](mnum);

			switch (mon->_mmode) {
			case MM_STAND:
				raflag = MonDoStand(mnum);
				break;
			case MM_WALK:
				raflag = MonDoWalk(mnum);
				break;
			case MM_ATTACK:
				raflag = MonDoAttack(mnum);
				break;
			case MM_GOTHIT:
				raflag = MonDoGotHit(mnum);
				break;
			case MM_DEATH:
				raflag = MonDoDeath(mnum);
				break;
			case MM_SPATTACK:
				raflag = MonDoSpAttack(mnum);
				break;
			case MM_FADEIN:
				raflag = MonDoFadein(mnum);
				break;
			case MM_FADEOUT:
				raflag = MonDoFadeout(mnum);
				break;
			case MM_RATTACK:
				raflag = MonDoRAttack(mnum);
				break;
			case MM_SPSTAND:
				raflag = MonDoSpStand(mnum);
				break;
			case MM_RSPATTACK:
				raflag = MonDoRSpAttack(mnum);
				break;
			case MM_DELAY:
				raflag = MonDoDelay(mnum);
				break;
			case MM_CHARGE:
				raflag = MonDoCharge(mnum);
				break;
			case MM_STONE:
				raflag = MonDoStone(mnum);
				break;
			case MM_HEAL:
				raflag = MonDoHeal(mnum);
				break;
			case MM_TALK:
				raflag = MonDoTalk(mnum);
				break;
			default:
				ASSUME_UNREACHABLE
				raflag = false;
				break;
			}
			if (raflag) {
				GroupUnity(mnum);
				continue;
			}
			break;
		}
		if (mon->_mmode != MM_STONE && !(mon->_mFlags & MFLAG_LOCK_ANIMATION)) {
			mon->_mAnimCnt++;
			if (mon->_mAnimCnt >= mon->_mAnimFrameLen) {
				mon->_mAnimCnt = 0;
				if (mon->_mFlags & MFLAG_REV_ANIMATION) {
					mon->_mAnimFrame--;
					if (mon->_mAnimFrame == 0) {
						mon->_mAnimFrame = mon->_mAnimLen;
					}
				} else {
					mon->_mAnimFrame++;
					if (mon->_mAnimFrame > mon->_mAnimLen) {
						mon->_mAnimFrame = 1;
					}
				}
			}
		}
	}
	// gbGameLogicMnum = 0;
}

static void FreeMonsterGFX()
{
	int i, anim, j;
	for (i = 0; i < nummtypes; i++) {
		for (anim = 0; anim < NUM_MON_ANIM; anim++) {
			for (j = 0; j < numUniqAnims; j++) {
				if (uniqAnimData[j][anim] == mapMonTypes[i].cmAnimData[anim]) {
					uniqAnimData[j][anim] = NULL;
				}
			}
			MemFreeDbg(mapMonTypes[i].cmAnimData[anim]);
		}
	}
	for (i = 0; i < numUniqAnims; i++) {
		for (anim = 0; anim < NUM_MON_ANIM; anim++) {
			MemFreeDbg(uniqAnimData[i][anim]);
		}
	}

	// nummtypes = 0;
	// numScaTypes = 0;
	// numSkelTypes = 0;
	// numGoatTypes = 0;
	// numUniqAnims = 0;
}

void FreeMonsters()
{
	FreeMonsterGFX();
	FreeMonMissileGFX();
	FreeMonsterSFX();
}

void SyncMonsterAnim(int mnum)
{
	MonsterStruct* mon;
	MapMonData* mmdata;
	int mode;
	MON_ANIM anim;

	if ((unsigned)mnum >= MAXMONSTERS) {
		dev_fatal("SyncMonsterAnim: Invalid monster %d", mnum);
	}
	mon = &monsters[mnum];
	if (mnum < MAX_MINIONS && mon->_mmode <= MM_INGAME_LAST) {
		AddMonsterType(minionMonData[mon->_mMType].mtype, FALSE);
	}
	if ((unsigned)mon->_mMTidx >= MAX_LVLMTYPES) {
		dev_fatal("SyncMonsterAnim: Invalid monster type %d for %d", mon->_mMTidx, mnum);
	}
	mmdata = &mapMonTypes[mon->_mMTidx];
	mon->_mAnimWidth = mmdata->cmAnimWidth;
	// mon->_mAnimXOffset = mmdata->cmXOffset;
	if (mon->_muniqtype != 0) {
		mon->_mName = uniqMonData[mon->_muniqtype - 1].mName;
		mon->_mAnims = uniqAnims[mon->_muniqanim];
	} else {
		mon->_mName = monsterdata[mon->_mType].mName;
		mon->_mAnims = mmdata->cmAnims;
	}

	mode = mon->_mmode;
	if (mode == MM_STONE)
		mode = mon->_mVar3;
	switch (mode) {
	case MM_WALK:
		anim = MA_WALK;
		break;
	case MM_ATTACK:
	case MM_RATTACK:
		anim = MA_ATTACK;
		break;
	case MM_GOTHIT:
		anim = MA_GOTHIT;
		break;
	case MM_DEAD:
	case MM_DEATH:
		anim = MA_DEATH;
		break;
	case MM_SPATTACK:
	case MM_FADEIN:
	case MM_FADEOUT:
	case MM_SPSTAND:
	case MM_RSPATTACK:
	case MM_HEAL:
		anim = MA_SPECIAL;
		break;
	case MM_CHARGE:
		anim = (mon->_mFileNum == MOFILE_RHINO) ? MA_SPECIAL :
			(mon->_mFileNum == MOFILE_SNAKE) ? MA_ATTACK : MA_WALK;
		break;
	case MM_STAND:
	case MM_DELAY:
	case MM_TALK:
	case MM_UNUSED:
	case MM_RESERVED:
		anim = MA_STAND;
		break;
	default:
		ASSUME_UNREACHABLE
		break;
	}
	mon->_mAnimData = mon->_mAnims[anim].maAnimData[mon->_mdir];
	mon->_mAnimFrameLen = mon->_mAnims[anim].maFrameLen;
	mon->_mAnimLen = mon->_mAnims[anim].maFrames;
}

void MonHinder(int mnum, int spllvl, unsigned tick)
{
	MonsterStruct* mon;
	int effect;
	if ((unsigned)mnum >= MAXMONSTERS) {
		dev_fatal("MonHinder: Invalid monster %d", mnum);
	}
	mon = &monsters[mnum];
	if (mon->_mmode != MM_WALK && mon->_mmode != MM_CHARGE)
		return;

	effect = spllvl * 6 - mon->_mLevel;
	effect = effect >= 6 ? 2 : (effect > 0 ? 3 : (effect >= -6 ? 4 : 0));
	if (effect != 0 && ((unsigned)tick % (unsigned)effect) == 0) {
		if (mon->_mmode != MM_CHARGE) {
			mon->_mAnimCnt--;
			mon->_mVar4 = 0; // WALK_XVEL
			mon->_mVar5 = 0; // WALK_YVEL
		} else {
			assert(dMonster[mon->_mx][mon->_my] == mnum + 1);
			// assert(dPlayer[mon->_mx][mon->_my] == 0);
			// assert(!(mon->_mFlags & MFLAG_HIDDEN));
			FixMonLocation(mnum);
			StartStand(mnum);
		}
	}
}

bool PosOkMonster(int mnum, int x, int y)
{
	int mpo;

	if ((nSolidTable[dPiece[x][y]] | dPlayer[x][y]) != 0)
		return false;

	mpo = dMonster[x][y];
	if (mpo != 0) {
		mpo = mpo - 1;
		return mpo == mnum;
	}

	mpo = dObject[x][y];
	if (mpo != 0) {
		mpo = mpo >= 0 ? mpo - 1 : -(mpo + 1);
		if (objects[mpo]._oSolidFlag)
			return false;
	}

	return true;
}

bool PosOkMonst(int mnum, int x, int y)
{
	return PosOkMonster(mnum, x, y) && monster_posok(mnum, x, y);
}

bool PosOkMonst3(int mnum, int x, int y)
{
	BYTE door;
	int mpo;

	door = ODT_NONE;

	mpo = dObject[x][y];
	if (mpo != 0) {
		mpo = mpo >= 0 ? mpo - 1 : -(mpo + 1);
		door = objects[mpo]._oDoorFlag;
		if (objects[mpo]._oSolidFlag && door == ODT_NONE) {
			return false;
		}
	}

	if (((nSolidTable[dPiece[x][y]] && door == ODT_NONE) | dPlayer[x][y]) != 0)
		return false;

	mpo = dMonster[x][y];
	if (mpo != 0) {
		mpo = mpo - 1;
		return mpo == mnum;
	}

	return monster_posok(mnum, x, y);
}

int PreSpawnSkeleton()
{
	int n = numSkelTypes, mnum = -1;

	if (n != 0 && nummonsters < MAXMONSTERS) {
		mnum = nummonsters;
		nummonsters++;
		n = mapSkelTypes[random_low(136, n)];
		InitMonster(mnum, 0, n, { 0, 0 });
		monsters[mnum]._mmode = MM_RESERVED;
	}
	return mnum;
}

void SyncMonsterQ(int pnum, int idx)
{
	int i;

	// assert(plr._pmode != PM_DEATH);

	if (!PlrHasStorageItem(pnum, idx, &i))
		return;

	switch (idx) {
	case IDI_BANNER:
		break;
	case IDI_GLDNELIX:
		//if (plr._pDunLevel != questlist[Q_VEIL]._qdlvl)
		//	return;
		if (quests[Q_VEIL]._qactive != QUEST_ACTIVE)
			return;
		quests[Q_VEIL]._qactive = QUEST_DONE;
		if (pnum == mypnum)
			SpawnUnique(UITEM_STEELVEIL, GetPosShifted(plr._ppos, plr._pdir), ICM_SEND_FLIP);
		break;
	default:
		return;
	}

	SyncPlrStorageRemove(pnum, i);
}

void TalktoMonster(int mnum, int pnum)
{
	MonsterStruct* mon;
	int iv;

	if ((unsigned)mnum >= MAXMONSTERS) {
		dev_fatal("TalktoMonster: Invalid monster %d", mnum);
	}
	if ((unsigned)pnum >= MAX_PLRS) {
		dev_fatal("TalktoMonster: Invalid player %d", pnum);
	}
	mon = &monsters[mnum];
	if (mon->_mgoal != MGOAL_TALKING || mon->_mgoalvar1) // TALK_SPEAKING / TALK_INQUIRING
		return; // already talking (or does not want to talk at all)
	mon->_mmode = MM_TALK;
	// mon->_mListener = pnum;
	if (mon->_mAI.aiType == AI_SNOTSPIL) {
		assert(QuestStatus(Q_BANNER));
		if (quests[Q_BANNER]._qvar1 == QV_INIT) {
			assert(mon->_mgoalvar2 == TEXT_BANNER10); // TALK_MESSAGE
			quests[Q_BANNER]._qvar1 = QV_BANNER_TALK1;
			if (pnum == mypnum)
				NetSendCmdQuest(Q_BANNER, true);
		} else if (quests[Q_BANNER]._qvar1 == QV_BANNER_TALK1) {
			if (PlrHasStorageItem(pnum, IDI_BANNER, &iv)) {
				mon->_mgoalvar2 = TEXT_BANNER12; // TALK_MESSAGE
				NetSendCmdParam1(CMD_QMONSTER, IDI_BANNER);
			}
		} else if (quests[Q_BANNER]._qvar1 == QV_BANNER_GIVEN) {
			mon->_mgoalvar2 = TEXT_BANNER12; // TALK_MESSAGE
		}
		if (mon->_mgoalvar2 == TEXT_BANNER12) { // TALK_MESSAGE
			// mon->_mVar8 = 0; // init MON_TIMER
			quests[Q_BANNER]._qvar1 = QV_BANNER_TALK2;
			if (IsMultiGame && pnum == mypnum) {
				// NetSendCmdQuest(Q_BANNER, true);
				NetSendCmd(CMD_OPENSPIL);
			}
		}
	} else if (mon->_mAI.aiType == AI_GARBUD) {
		mon->_mgoalvar2 = TEXT_GARBUD1 + quests[Q_GARBUD]._qvar1; // TALK_MESSAGE (TEXT_GARBUD1, TEXT_GARBUD2, TEXT_GARBUD3, TEXT_GARBUD4)
		if (mon->_mgoalvar2 == TEXT_GARBUD1) { // TALK_MESSAGE
			quests[Q_GARBUD]._qactive = QUEST_ACTIVE;
			quests[Q_GARBUD]._qlog = TRUE; // BUGFIX: (?) for other quests qactive and qlog go together, maybe this should actually go into the if above (fixed)
		} else if (mon->_mgoalvar2 == TEXT_GARBUD2) { // TALK_MESSAGE
			SetRndSeed(mon->_mRndSeed);
			SpawnMonItem(mnum, GetPosShifted(mon->_mpos, mon->_mdir), pnum == mypnum);
		} //else if (mon->_mgoalvar2 == TEXT_GARBUD4) // TALK_MESSAGE
		//	mon->_mVar8 = 0; // init MON_TIMER
		quests[Q_GARBUD]._qvar1++; // (QV_GARBUD_TALK1, QV_GARBUD_TALK2, QV_GARBUD_TALK3, QV_GARBUD_ATTACK)
		if (quests[Q_GARBUD]._qvar1 > QV_GARBUD_ATTACK)
			quests[Q_GARBUD]._qvar1 = QV_GARBUD_ATTACK;
		if (pnum == mypnum)
			NetSendCmdQuest(Q_GARBUD, true);
	} else if (mon->_mAI.aiType == AI_LACHDAN) {
		assert(QuestStatus(Q_VEIL));
		assert(mon->_mgoalvar2 != TEXT_NONE); // TALK_MESSAGE
		if (quests[Q_VEIL]._qactive == QUEST_INIT) {
			quests[Q_VEIL]._qactive = QUEST_ACTIVE;
			quests[Q_VEIL]._qlog = TRUE;
			if (pnum == mypnum)
				NetSendCmdQuest(Q_VEIL, true);
		} else if (quests[Q_VEIL]._qactive == QUEST_ACTIVE && PlrHasStorageItem(pnum, IDI_GLDNELIX, &iv)) {
			mon->_mgoalvar2 = TEXT_VEIL11; // TALK_MESSAGE
			NetSendCmdParam1(CMD_QMONSTER, IDI_GLDNELIX);
		}
	} else if (mon->_mAI.aiType == AI_ZHAR) {
		if (quests[Q_ZHAR]._qactive == QUEST_INIT) {
			quests[Q_ZHAR]._qactive = QUEST_ACTIVE;
			quests[Q_ZHAR]._qvar1 = QV_ZHAR_TALK1;
			quests[Q_ZHAR]._qlog = TRUE;
			if (pnum == mypnum)
				NetSendCmdQuest(Q_ZHAR, true);
			iv = SPL_SWIPE;
			if (plr._pClass == PC_ROGUE)
				iv = SPL_POINT_BLANK;
			else if (plr._pClass == PC_SORCERER)
				iv = SPL_LIGHTNING;
			SetRndSeed(mon->_mRndSeed);
			SpawnSpellBook(iv, GetPosShifted(mon->_mpos, mon->_mdir), pnum == mypnum);
		} else if (quests[Q_ZHAR]._qvar1 == QV_ZHAR_TALK1) {
			mon->_mgoalvar2 = TEXT_ZHAR2; // TALK_MESSAGE
			//mon->_mVar8 = 0; // init MON_TIMER
			quests[Q_ZHAR]._qvar1 = QV_ZHAR_ATTACK;
			if (pnum == mypnum)
				NetSendCmdQuest(Q_ZHAR, true);
		}
	}
}

void PreSpawnMinion(int mnum, int type, int level)
{
	MonsterStruct* mon;
	const MinionMonData &mmData = minionMonData[type];
	const MonsterData &monData = monsterdata[mmData.mtype];
	const MonsterAI follow = { AI_FOLLOW, 0, 0, 0 };

	int mtidx = AddMonsterType(mmData.mtype, FALSE);
	InitMonster(mnum, DIR_S, mtidx, { 0, 0 }); // reset goal, enemy (+last)

	assert((unsigned)level <= UINT8_MAX);
	unsigned lvlBonus = level;

	mon = &monsters[mnum];
	mon->_mMType = type;
	mon->_mMLevel = level;
	mon->_mmode = MM_RESERVED;
	mon->_mFlags |= MFLAG_NOCORPSE | MFLAG_NODROP;
	mon->_mAI = currLvl._dLevelIdx != DLV_TOWN ? mmData.mAI : follow;
	mon->_mAI.aiInt = monData.mAI.aiInt + lvlBonus / 16;
	mon->_mHit = monData.mHit + lvlBonus * 5 / 2;
	// mon->_mHit2 = monData.mHit2 + lvlBonus * 5 / 2;
	// mon->_mMagic = monData.mMagic + lvlBonus * 5 / 2;
	mon->_mEvasion = monData.mEvasion + lvlBonus * 5 / 2;
	mon->_mArmorClass = monData.mArmorClass + lvlBonus * 5 / 2;

	int baseLvl = monData.mLevel;
	int monLvl = baseLvl + lvlBonus;
	mon->_mLevel = monLvl;
	mon->_mhitpoints = mon->_mmaxhp = (monLvl * monData.mMaxHP / baseLvl) << 6;
	mon->_mExp = 0; // monLvl * mon->_mExp / baseLvl;
	mon->_mMinDamage = monLvl * monData.mMinDamage / baseLvl;
	mon->_mMaxDamage = monLvl * monData.mMaxDamage / baseLvl;
	// mon->_mMinDamage2 = monLvl * monData.mMinDamage2 / baseLvl;
	// mon->_mMaxDamage2 = monLvl * monData.mMaxDamage2 / baseLvl;
}

bool SpawnMinion(int mnum, int dx, int dy, int type, int level, int hitpoints)
{
	MonsterStruct* mon;

	static_assert(MAX_MINIONS == MAX_PLRS, "SpawnMinion requires that owner of a monster has the same id as the monster itself.");
	if ((unsigned)mnum >= MAXMONSTERS) {
		dev_fatal("SpawnMinion: Invalid monster %d", mnum);
	}

	const int pnum = mnum;
	int sx, sy, i, j, tx, ty;
	const int8_t* cr;
	sx = plr._px;
	sy = plr._py;
	if (hitpoints > 0) {
		// respawning a minion -> place it next to the player
		dx = sx;
		dy = sy;
	}
	static_assert(DBORDERX >= 5 && DBORDERY >= 5, "SpawnMinion expects a large enough border.");
	static_assert(lengthof(CrawlNum) > 5, "SpawnMinion uses CrawlTable/CrawlNum up to radius 5.");
	for (i = 0; i <= 5; i++) {
		cr = &CrawlTable[CrawlNum[i]];
		for (j = (BYTE)*cr; j > 0; j--) {
			tx = dx + *++cr;
			ty = dy + *++cr;
			assert(IN_DUNGEON_AREA(tx, ty));
			if (PosOkActor(tx, ty) && PosOkPortal(tx, ty) && PosOkTrig(tx, ty) && LineClear(sx, sy, tx, ty)) {
				PreSpawnMinion(mnum, type, level);
				ActivateSpawn(mnum, DungeonToDunPos(tx, ty), DIR_S);
				mon = &monsters[mnum];
				if (hitpoints > 0)
					mon->_mhitpoints = std::min(hitpoints, mon->_mmaxhp);
				mon->_mvid = currLvl._dLevelIdx != DLV_TOWN ? AddVision(mon->_mpos, PLR_MIN_VISRAD, false) : NO_VISION;
				PlaySfxLoc(LS_GOLUM, mon->_mpos);
				return true;
			}
		}
	}
	return false;
}

bool CanTalkToMonst(int mnum)
{
	if ((unsigned)mnum >= MAXMONSTERS) {
		dev_fatal("CanTalkToMonst: Invalid monster %d", mnum);
	}
	assert(monsters[mnum]._mgoal != MGOAL_TALKING || monsters[mnum]._mgoalvar2 != TEXT_NONE); // TALK_MESSAGE
	return monsters[mnum]._mgoal == MGOAL_TALKING;
}

bool CheckMonsterHit(int mnum, bool* ret)
{
	MonsterStruct* mon;
	bool result = true;

	if ((unsigned)mnum >= MAXMONSTERS) {
		dev_fatal("CheckMonsterHit: Invalid monster %d", mnum);
	}
	mon = &monsters[mnum];
	if (mon->_mgoal == MGOAL_TALKING // CanTalkToMonst(mnum)
	 || mon->_mmode == MM_CHARGE || mon->_mmode == MM_DEATH || mon->_mmode == MM_FADEIN || mon->_mmode == MM_FADEOUT
	 || (mon->_mAI.aiType == AI_SNEAK && mon->_mgoal == MGOAL_RETREAT && mon->_mmode != MM_STONE)) {
		*ret = false;
		result = false;
	} else if (mon->_mAI.aiType == AI_GARG && mon->_mFlags & MFLAG_GARG_STONE) {
		mon->_mFlags &= ~(MFLAG_GARG_STONE | MFLAG_LOCK_ANIMATION);
		*ret = true;
		result = false;
	}

	return result;
}

DEVILUTION_END_NAMESPACE
