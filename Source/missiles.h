/**
 * @file missiles.h
 *
 * Interface of missile functionality.
 */
#ifndef __MISSILES_H__
#define __MISSILES_H__

DEVILUTION_BEGIN_NAMESPACE

#ifdef __cplusplus
extern "C" {
#endif

extern int missileactive[MAXMISSILES];
extern MissileStruct missile[MAXMISSILES];
extern int nummissiles;

void GetSkillDetails(int sn, int sl, SkillDetails* skd);
bool FindPlace(const POS32 sp, int r, bool(*func)(POS32, POS32), POS32& dp);
unsigned CalcMonsterDam(unsigned mor, BYTE mRes, unsigned mindam, unsigned maxdam, bool penetrates);
unsigned CalcPlrDam(int pnum, BYTE mRes, unsigned mindam, unsigned maxdam);
POS32 GetVelo(POS32 sp, POS32 dp, int v);
int CheckHRectAreaHit(RECT32 rect, bool(*callback)(int, int), int cbArg);
int AddElementalExplosion(int fdam, int ldam, int mdam, int hdam, bool isMonster, int mpnum);
int AddMissile(POS32 sp, POS32 dp, int midir, int mitype, int micaster, int misource, int spllvl);
void RemovePortalMissile(int pnum);
void InitMissileGFX(int mitype);
void InitGameMissileGFX();
void FreeGameMissileGFX();
void FreeMonMissileGFX();
void InitMissiles();
void ProcessMissiles();
void SyncMissilesAnim();

inline bool CheckHit(int hitper)
{
	if (hitper > 75) {
		hitper = 75 + ((hitper - 75) >> 2);
	} else if (hitper < 25) {
		hitper = 25 + ((hitper - 25) >> 2);
	}
	return random_(0, 100) < hitper;
}

#ifdef __cplusplus
}
#endif

DEVILUTION_END_NAMESPACE

#endif /* __MISSILES_H__ */
