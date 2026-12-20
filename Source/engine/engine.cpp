/**
 * @file engine.cpp
 *
 * Implementation of basic engine helper functions:
 * - Angle calculation
 * - RNG
 * - Memory allocation
 * - File loading
 * - Video playback
 */
#include "all.h"
#include "../trndat.h"

DEVILUTION_BEGIN_NAMESPACE

#if DEBUG_MODE
/** Number of times the current seed has been fetched */
int SeedCount;
#endif
/** Current game seed */
int32_t sglGameSeed;
#if __cplusplus <= 199711L
static CCritSect sgMemCrit;
#endif

/**
 * Specifies the increment used in the Borland C/C++ pseudo-random.
 */
static const uint32_t RndInc = 1;

/**
 * Specifies the multiplier used in the Borland C/C++ pseudo-random number generator algorithm.
 */
static const uint32_t RndMult = 0x015A4E35;

/**
 * @brief Set the RNG seed
 * @param s RNG seed
 */
void SetRndSeed(int32_t s)
{
#if DEBUG_MODE
	SeedCount = 0;
#endif
	sglGameSeed = s;
}

/**
 * @bried Return the current RNG seed
 * @return RNG seed
 */
int32_t GetRndSeed()
{
	return sglGameSeed;
}

/**
 * @brief Get the next RNG seed
 * @return RNG seed
 */
int32_t NextRndSeed()
{
#if DEBUG_MODE
	SeedCount++;
#endif
	sglGameSeed = RndMult * static_cast<uint32_t>(sglGameSeed) + RndInc;
	return sglGameSeed;
}

static unsigned NextRndValue()
{
	return abs(NextRndSeed());
}

/**
 * @brief Main RNG function
 * @param idx Unused
 * @param v The upper limit for the return value
 * @return A random number from 0 to (v-1)
 */
int random_(BYTE idx, int v)
{
	if (v <= 0)
		return 0;
	if (v < 0x7FFF)
		return (NextRndValue() >> 16) % v;
	return NextRndValue() % v;
}

/**
 * @brief Same as random_ but assumes 0 < v < 0x7FFF
 * @param idx Unused
 * @param v The upper limit for the return value
 * @return A random number from 0 to (v-1)
 */
int random_low(BYTE idx, int v)
{
	// assert(v > 0);
	// assert(v < 0x7FFF);
	return (NextRndValue() >> 16) % v;
}

/**
 * @brief Multithreaded safe malloc
 * @param dwBytes Byte size to allocate
 */
BYTE* DiabloAllocPtr(size_t dwBytes)
{
	BYTE* buf;
#if __cplusplus <= 199711L
	sgMemCrit.Enter();
	buf = (BYTE*)malloc(dwBytes);
	sgMemCrit.Leave();
#else
	buf = (BYTE*)malloc(dwBytes);
#endif

	if (buf == NULL)
		app_fatal("Out of memory");

	return buf;
}

/**
 * @brief Multithreaded safe memfree
 * @param p Memory pointer to free
 */
void mem_free_dbg(void* p)
{
#if __cplusplus <= 199711L
	if (p != NULL) {
		sgMemCrit.Enter();
		free(p);
		sgMemCrit.Leave();
	}
#else
	free(p);
#endif
}

/**
 * @brief Load an asset in to a buffer
 * @param name path/name of the asset
 * @param pdwFileLen Will be set to the size of the asset if non-NULL
 * @return Buffer with content of the asset
 */
BYTE* LoadFileInMem(const char* name, size_t* pdwFileLen)
{
	BYTE* buf = NULL;
	DWORD fileLen = SFileReadFileEx(name, &buf);
	if (pdwFileLen != NULL)
		*pdwFileLen = fileLen;
	return buf;
}

/**
 * @brief Load an asset in to the given buffer
 * @param name path/name of the asset
 * @param p Target buffer
 */
void LoadFileWithMem(const char* name, BYTE* p)
{
	// assert(name != NULL);
	// assert(p != NULL);
	SFileReadFileEx(name, &p);
}

/**
 * @brief Load a translation (trn) asset in to the given buffer
 *  A TRN file contains a sequence of color transitions, represented
 *  as indexes into a palette. (a 256 byte array of palette indices)
 * @param id _trn_id of the asset
 * @param p Target buffer
 * @return whether trn was loaded
 */
bool LoadTrnWithMem(BYTE id, BYTE* p)
{
	char pszName[DATA_ARCHIVE_MAX_PATH];
	const char* path = NULL;
	if (id >= TRN_MON_FIRST && id <= TRN_MON_LAST) {
		path = "Monsters";
	} else if (id >= TRN_UMON_FIRST && id <= TRN_UMON_LAST) {
		path = "Monsters\\Monsters";
	} else if (id >= TRN_PLR_FIRST && id <= TRN_PLR_LAST) {
		path = "PlrGFX";
	}
	const char* name = trnfiledata[id].trnName;

	if (path != NULL) {
		snprintf(pszName, sizeof(pszName), "%s\\%s.TRN", path, name);

		LoadFileWithMem(pszName, p);

#if !USE_PATCH
		// patch TRN files - Monsters/*.TRN
		if ((id >= TRN_MON_FIRST && id <= TRN_MON_LAST) || (id >= TRN_UMON_FIRST && id <= TRN_UMON_LAST)) {
			int i;
			BYTE *cf = p;
			for (i = 0; i < NUM_COLORS; i++) {
				if (*cf == 255) {
					*cf = 0;
				}
				cf++;
			}
		}
#endif
	}
	return path != NULL;
}

/*
 * @brief Load a text-asset with line-breaks
 * @param name path/name of the asset
 * @param lines number of lines in the text-asset
 * @return address of the content in memory
 */
char** LoadTxtFile(const char* name, int lines)
{
	BYTE* textFile = NULL;
	SFileReadFileEx(name, &textFile);
	char** textLines = (char**)DiabloAllocPtr(sizeof(char*) * lines);

	for (int i = 0; i < lines; i++) {
		textLines[i] = (char*)textFile;

		while (*textFile != '\n') {
			// assert(*textFile != '\0');
			textFile++;
		}
		*textFile = '\0';
		textFile++;
	}
	// assert(*textFile == '\0');
	return textLines;
}

/**
 * @brief Fade to black and play a video
 * @param pszMovie file path of movie
 */
void PlayInGameMovie(const char* pszMovie)
{
	// Uint32 currTc = SDL_GetTicks();

	PaletteFadeOut();
	play_movie(pszMovie, 0);
	scrollrt_render_game();
	PaletteFadeIn(false);
	// gbRedrawFlags |= REDRAW_DRAW_ALL;
	// skip time due to movie and fadein/out
	extern Uint32 guNextTick;
	guNextTick = SDL_GetTicks() + gnTickDelay; // += SDL_GetTicks() - currTc;
}

CCritSect::CCritSect()
{
	m_critsect = SDL_CreateMutex();
	if (m_critsect == NULL) {
		sdl_error(ERR_SDL_MUTEX_CREATE);
	}
}
CCritSect::~CCritSect()
{
	SDL_DestroyMutex(m_critsect);
}
void CCritSect::Enter()
{
	if (SDL_LockMutex(m_critsect) < 0) {
		sdl_error(ERR_SDL_MUTEX_LOCK);
	}
}
void CCritSect::Leave()
{
	if (SDL_UnlockMutex(m_critsect) < 0) {
		sdl_error(ERR_SDL_MUTEX_UNLOCK);
	}
}

DEVILUTION_END_NAMESPACE
