/**
 * @file player.h
 *
 * Interface of player functionality, leveling, actions, creation, loading, etc.
 */
#ifndef __PLAYER_H__
#define __PLAYER_H__

DEVILUTION_BEGIN_NAMESPACE

#define PLR_ANIM_SHIFT   8
#define PLR_WALK_ANIMLEN 8
#define myplr          players[mypnum]
#define plr            players[pnum]
#define plx(x)         players[x]
#define plrAbility     Abilities[plr._pClass]

#ifdef __cplusplus
extern "C" {
#endif

extern NONETCONST int mypnum;
extern PlayerStruct players[MAX_PLRS];
extern bool gbLvlLoad;

void InitPlayerGFX(int pnum);
void InitPlrGFXMem(int pnum);
void FreePlayerGFX(int pnum);
void SetPlrAnims(int pnum);
void CreatePlayer(const _uiheroinfo& heroinfo);
#if DEBUG_MODE
void NextPlrLevel(int pnum);
#endif
void AddPlrExperience(int pnum, int lvl, unsigned exp);
void SetPlayerLoc(int pnum, int x, int y);
void InitLocalPlayer(int pnum);
void InitPlayer(int pnum);
void InitLvlPlayer(int pnum, bool entering);
void RemoveLvlPlayer(int pnum);
//void PlrClrTrans(int x, int y);
//void PlrDoTrans(int x, int y);
void PlrStartStand(int pnum);
void PlrStartCharge(int pnum, POS32 dp, int spllvl);
void RemovePlrFromMap(int pnum);
bool PlrCheckBlock(int pnum, int bmod, int dir);
void PlrHitByAny(int pnum, int mpnum, int dam, unsigned hitflags, int dir);
void SyncPlrKill(int pnum);
void SyncPlrResurrect(int pnum);
void StartNewLvl(int pnum, int fom, int lvl);
void RestartTownLvl(int pnum);
void UseTownPortal(int pnum, int pidx);
void PlrFillHp(int pnum);
void PlrFillMana(int pnum);
void PlrSetHp(int pnum, int hp);
void PlrSetMana(int pnum, int mana);
void PlrIncHp(int pnum, int hp);
void PlrIncMana(int pnum, int mana);
bool PlrDecHp(int pnum, int hp, int dmgtype);
void PlrDecMana(int pnum, int mana);
void ProcessPlayers();
void PlrHinder(int pnum, int spllvl, unsigned tick);
bool PosOkActor(int x, int y);
bool PosOkPlayer(int pnum, int x, int y);
void SyncPlrAnim(int pnum);
void IncreasePlrStr(int pnum);
void IncreasePlrMag(int pnum);
void IncreasePlrDex(int pnum);
void IncreasePlrVit(int pnum);
void DecreasePlrMaxHp(int pnum);
void RestorePlrHpVit(int pnum);

/* data */

extern const BYTE PlrAnimFrameLens[NUM_PGXS];
extern const int StrengthTbl[NUM_CLASSES];
extern const int MagicTbl[NUM_CLASSES];
extern const int DexterityTbl[NUM_CLASSES];
extern const int VitalityTbl[NUM_CLASSES];
extern const BYTE Abilities[NUM_CLASSES];
extern const char* const ClassStrTbl[NUM_CLASSES];
extern const unsigned PlrExpLvlsTbl[MAXCHARLEVEL + 1];
extern const unsigned SkillExpLvlsTbl[MAXSPLLEVEL + 1];

#ifdef __cplusplus
}
#endif

DEVILUTION_END_NAMESPACE

#endif /* __PLAYER_H__ */
