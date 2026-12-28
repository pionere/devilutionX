/**
 * @file dun_render.cpp
 *
 * Implementation of functionality for rendering the level tiles.
 */
#include "dun_render.h"

#include "all.h"

DEVILUTION_BEGIN_NAMESPACE

/** Specifies the draw masks used to render transparency of the right side of tiles. */
static uint32_t RightMask[MICRO_HEIGHT] = {
	// clang-format off
	0xEAAAAAAA, 0xF5555555,
	0xFEAAAAAA, 0xFF555555,
	0xFFEAAAAA, 0xFFF55555,
	0xFFFEAAAA, 0xFFFF5555,
	0xFFFFEAAA, 0xFFFFF555,
	0xFFFFFEAA, 0xFFFFFF55,
	0xFFFFFFEA, 0xFFFFFFF5,
	0xFFFFFFFE, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF
	// clang-format on
};
#if ASSET_MPL != 1
static uint32_t UpperRightMask[MICRO_HEIGHT] = {
	// clang-format off
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xEAAAAAAA, 0xF5555555,
	0xFEAAAAAA, 0xFF555555,
	0xFFEAAAAA, 0xFFF55555,
	0xFFFEAAAA, 0xFFFF5555,
	0xFFFFEAAA, 0xFFFFF555,
	0xFFFFFEAA, 0xFFFFFF55,
	0xFFFFFFEA, 0xFFFFFFF5,
	0xFFFFFFFE, 0xFFFFFFFF,
	// clang-format on
};
#endif
/** Specifies the draw masks used to render transparency of the left side of tiles. */
static uint32_t LeftMask[MICRO_HEIGHT] = {
	// clang-format off
	0xAAAAAAAB, 0x5555555F,
	0xAAAAAABF, 0x555555FF,
	0xAAAAABFF, 0x55555FFF,
	0xAAAABFFF, 0x5555FFFF,
	0xAAABFFFF, 0x555FFFFF,
	0xAABFFFFF, 0x55FFFFFF,
	0xABFFFFFF, 0x5FFFFFFF,
	0xBFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF
	// clang-format on
};
#if ASSET_MPL != 1
static uint32_t UpperLeftMask[MICRO_HEIGHT] = {
	// clang-format off
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAB, 0x5555555F,
	0xAAAAAABF, 0x555555FF,
	0xAAAAABFF, 0x55555FFF,
	0xAAAABFFF, 0x5555FFFF,
	0xAAABFFFF, 0x555FFFFF,
	0xAABFFFFF, 0x55FFFFFF,
	0xABFFFFFF, 0x5FFFFFFF,
	0xBFFFFFFF, 0xFFFFFFFF,
	// clang-format on
};
#endif
/** Specifies the draw masks used to render transparency of wall tiles. */
static uint32_t WallMask[MICRO_HEIGHT] = {
	// clang-format off
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555,
	0xAAAAAAAA, 0x55555555
	// clang-format on
};

static uint32_t SolidMask[MICRO_HEIGHT] = {
	// clang-format off
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF
	// clang-format on
};

static uint32_t RightFoliageMask[MICRO_HEIGHT] = {
	// clang-format off
	0xFFFFFFFF, 0x3FFFFFFF,
	0x0FFFFFFF, 0x03FFFFFF,
	0x00FFFFFF, 0x003FFFFF,
	0x000FFFFF, 0x0003FFFF,
	0x0000FFFF, 0x00003FFF,
	0x00000FFF, 0x000003FF,
	0x000000FF, 0x0000003F,
	0x0000000F, 0x00000003,
	0x00000000, 0x00000003,
	0x0000000F, 0x0000003F,
	0x000000FF, 0x000003FF,
	0x00000FFF, 0x00003FFF,
	0x0000FFFF, 0x0003FFFF,
	0x000FFFFF, 0x003FFFFF,
	0x00FFFFFF, 0x03FFFFFF,
	0x0FFFFFFF, 0x3FFFFFFF,
	// clang-format on
};
#if ASSET_MPL != 1
static uint32_t TopRightFoliageMask[MICRO_HEIGHT] = {
	// clang-format off
	0xFFFFFFFF, 0x3FFFFFFF,
	0x0FFFFFFF, 0x03FFFFFF,
	0x00FFFFFF, 0x003FFFFF,
	0x000FFFFF, 0x0003FFFF,
	0x0000FFFF, 0x00003FFF,
	0x00000FFF, 0x000003FF,
	0x000000FF, 0x0000003F,
	0x0000000F, 0x00000003,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	// clang-format on
};
static uint32_t UpperTopRightFoliageMask[MICRO_HEIGHT] = {
	// clang-format off
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0x3FFFFFFF,
	0x0FFFFFFF, 0x03FFFFFF,
	0x00FFFFFF, 0x003FFFFF,
	0x000FFFFF, 0x0003FFFF,
	0x0000FFFF, 0x00003FFF,
	0x00000FFF, 0x000003FF,
	0x000000FF, 0x0000003F,
	0x0000000F, 0x00000003,
	// clang-format on
};
static uint32_t BottomRightFoliageMask[MICRO_HEIGHT] = {
	// clang-format off
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000003,
	0x0000000F, 0x0000003F,
	0x000000FF, 0x000003FF,
	0x00000FFF, 0x00003FFF,
	0x0000FFFF, 0x0003FFFF,
	0x000FFFFF, 0x003FFFFF,
	0x00FFFFFF, 0x03FFFFFF,
	0x0FFFFFFF, 0x3FFFFFFF,
	// clang-format on
};
static uint32_t LowerBottomRightFoliageMask[MICRO_HEIGHT] = {
	// clang-format off
	0x00000000, 0x00000003,
	0x0000000F, 0x0000003F,
	0x000000FF, 0x000003FF,
	0x00000FFF, 0x00003FFF,
	0x0000FFFF, 0x0003FFFF,
	0x000FFFFF, 0x003FFFFF,
	0x00FFFFFF, 0x03FFFFFF,
	0x0FFFFFFF, 0x3FFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	// clang-format on
};
#endif
static uint32_t LeftFoliageMask[MICRO_HEIGHT] = {
	// clang-format off
	0xFFFFFFFF, 0xFFFFFFFC,
	0xFFFFFFF0, 0xFFFFFFC0,
	0xFFFFFF00, 0xFFFFFC00,
	0xFFFFF000, 0xFFFFC000,
	0xFFFF0000, 0xFFFC0000,
	0xFFF00000, 0xFFC00000,
	0xFF000000, 0xFC000000,
	0xF0000000, 0xC0000000,
	0x00000000, 0xC0000000,
	0xF0000000, 0xFC000000,
	0xFF000000, 0xFFC00000,
	0xFFF00000, 0xFFFC0000,
	0xFFFF0000, 0xFFFFC000,
	0xFFFFF000, 0xFFFFFC00,
	0xFFFFFF00, 0xFFFFFFC0,
	0xFFFFFFF0, 0xFFFFFFFC,
	// clang-format on
};
#if ASSET_MPL != 1
static uint32_t TopLeftFoliageMask[MICRO_HEIGHT] = {
	// clang-format off
	0xFFFFFFFF, 0xFFFFFFFC,
	0xFFFFFFF0, 0xFFFFFFC0,
	0xFFFFFF00, 0xFFFFFC00,
	0xFFFFF000, 0xFFFFC000,
	0xFFFF0000, 0xFFFC0000,
	0xFFF00000, 0xFFC00000,
	0xFF000000, 0xFC000000,
	0xF0000000, 0xC0000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	// clang-format on
};
static uint32_t UpperTopLeftFoliageMask[MICRO_HEIGHT] = {
	// clang-format off
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFC,
	0xFFFFFFF0, 0xFFFFFFC0,
	0xFFFFFF00, 0xFFFFFC00,
	0xFFFFF000, 0xFFFFC000,
	0xFFFF0000, 0xFFFC0000,
	0xFFF00000, 0xFFC00000,
	0xFF000000, 0xFC000000,
	0xF0000000, 0xC0000000,
	// clang-format on
};
static uint32_t BottomLeftFoliageMask[MICRO_HEIGHT] = {
	// clang-format off
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0x00000000,
	0x00000000, 0xC0000000,
	0xF0000000, 0xFC000000,
	0xFF000000, 0xFFC00000,
	0xFFF00000, 0xFFFC0000,
	0xFFFF0000, 0xFFFFC000,
	0xFFFFF000, 0xFFFFFC00,
	0xFFFFFF00, 0xFFFFFFC0,
	0xFFFFFFF0, 0xFFFFFFFC,
	// clang-format on
};
static uint32_t LowerBottomLeftFoliageMask[MICRO_HEIGHT] = {
	// clang-format off
	0x00000000, 0xC0000000,
	0xF0000000, 0xFC000000,
	0xFF000000, 0xFFC00000,
	0xFFF00000, 0xFFFC0000,
	0xFFFF0000, 0xFFFFC000,
	0xFFFFF000, 0xFFFFFC00,
	0xFFFFFF00, 0xFFFFFFC0,
	0xFFFFFFF0, 0xFFFFFFFC,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	0xFFFFFFFF, 0xFFFFFFFF,
	// clang-format on
};
#endif

inline static void RenderLine(BYTE* dst, BYTE* src, int n, uint32_t mask, int light)
{
//#ifdef NO_OVERDRAW
//	if (dst >= gpBufStart && dst <= gpBufEnd)
//#endif
	{
		// assert(n != 0);
		int i = ((sizeof(uint32_t) * CHAR_BIT) - n);
		BYTE* tbl;
		// Add the lower bits about we don't care.
		mask |= (1 << i) - 1;
		if (mask == 0xFFFFFFFF) {
			tbl = ColorTrns[light];
			for (i = 0; i < n; i++) {
				dst[i] = tbl[src[i]];
			}
		} else {
			// Clear the lower bits of the mask to avoid testing i < n in the loops.
			mask = (mask >> i) << i;
			tbl = ColorTrns[light];
			for (i = 0; mask != 0; i++, mask <<= 1) {
				if (mask & 0x80000000) {
					dst[i] = tbl[src[i]];
				}
			}
		}
	}

	//(*src) += n;
	//(*dst) += n;
}

inline static void RenderLine(BYTE* dst, BYTE* src, int n, int light)
{
//#ifdef NO_OVERDRAW
//	if (dst >= gpBufStart && dst <= gpBufEnd)
//#endif
	{
		// assert(n != 0);
		int i;
		BYTE* tbl;
		tbl = ColorTrns[light];
		for (i = 0; i < n; i++) {
			dst[i] = tbl[src[i]];
		}
	}

	//(*src) += n;
	//(*dst) += n;
}

/**
 * @brief Blit a micro CEL to the given buffer
 * @param pBuff Output buffer
 * @param levelCelBlock block/tile to draw
 *   the current MIN block of the level CEL file, as used during rendering of the level tiles.
 *      frameNum  := block & 0x0FFF
 *      frameType := block >> 12
 * @param maskType the type of mask to apply.
 * @param light index of the light shade/trn to use
 */
static void RenderMicro(BYTE* pBuff, uint16_t levelCelBlock, int maskType, BYTE light)
{
	int i, j;
	int8_t v;
	BYTE *src, *dst, encoding;
	uint32_t m, *mask, *pFrameTable;

	dst = pBuff;
	pFrameTable = (uint32_t*)pMicrosCel;

#if ASSET_MPL == 1
	src = &pMicrosCel[SwapLE32(pFrameTable[levelCelBlock & 0xFFF])];
	encoding = levelCelBlock >> 12;
#else
	src = &pMicrosCel[SwapLE32(pFrameTable[levelCelBlock])];
	encoding = *src;
	src++;
#endif

	switch (maskType) {
	case DMT_NONE:
		mask = &SolidMask[MICRO_HEIGHT - 1];
		break;
	case DMT_TWALL:
		mask = &WallMask[MICRO_HEIGHT - 1];
		break;
	case DMT_LTFLOOR:
		mask = &LeftMask[MICRO_HEIGHT - 1];
		break;
	case DMT_RTFLOOR:
		mask = &RightMask[MICRO_HEIGHT - 1];
		break;
	case DMT_LFLOOR:
		mask = &LeftFoliageMask[MICRO_HEIGHT - 1];
		break;
	case DMT_RFLOOR:
		mask = &RightFoliageMask[MICRO_HEIGHT - 1];
		break;
#if ASSET_MPL != 1
	case DMT_FLOOR_UP_TOP_LEFT:
		mask = &UpperTopLeftFoliageMask[MICRO_HEIGHT - 1];
		break;
	case DMT_FLOOR_TOP_LEFT:
		mask = &TopLeftFoliageMask[MICRO_HEIGHT - 1];
		break;
	case DMT_FLOOR_LOW_BOTTOM_LEFT:
		mask = &LowerBottomLeftFoliageMask[MICRO_HEIGHT - 1];
		break;
	case DMT_FLOOR_BOTTOM_LEFT:
		mask = &BottomLeftFoliageMask[MICRO_HEIGHT - 1];
		break;
	case DMT_FLOOR_UP_TOP_RIGHT:
		mask = &UpperTopRightFoliageMask[MICRO_HEIGHT - 1];
		break;
	case DMT_FLOOR_TOP_RIGHT:
		mask = &TopRightFoliageMask[MICRO_HEIGHT - 1];
		break;
	case DMT_FLOOR_LOW_BOTTOM_RIGHT:
		mask = &LowerBottomRightFoliageMask[MICRO_HEIGHT - 1];
		break;
	case DMT_FLOOR_BOTTOM_RIGHT:
		mask = &BottomRightFoliageMask[MICRO_HEIGHT - 1];
		break;
	case DMT_FLOOR_TRN_UP_LEFT:
		mask = &UpperLeftMask[MICRO_HEIGHT - 1];
		break;
	case DMT_FLOOR_TRN_UP_RIGHT:
		mask = &UpperRightMask[MICRO_HEIGHT - 1];
		break;
#if ASSET_MPL > 2
	case DMT_EMPTY:
		return;
#endif /* ASSET_MPL > 2 */
#endif /* ASSET_MPL != 1 */
	default:
		ASSUME_UNREACHABLE;
		mask = &SolidMask[MICRO_HEIGHT - 1];
		break;
	}

#if DEBUG_MODE
	if (SDL_GetModState() & KMOD_ALT) {
		mask = &SolidMask[MICRO_HEIGHT - 1];
	}
#endif

	static_assert(MICRO_HEIGHT - 2 < MICRO_WIDTH, "Line with negative or zero width.");
	static_assert(MICRO_WIDTH <= sizeof(*mask) * CHAR_BIT, "Mask is too small to cover the tile.");
	switch (encoding) {
	case MET_SQUARE:
		for (i = MICRO_HEIGHT; i != 0; i--, dst -= BUFFER_WIDTH + MICRO_WIDTH, mask--) {
			RenderLine(dst, src, MICRO_WIDTH, *mask, light);
			src += MICRO_WIDTH;
			dst += MICRO_WIDTH;
		}
		break;
	case MET_TRANSPARENT:
		for (i = MICRO_HEIGHT; i != 0; i--, dst -= BUFFER_WIDTH + MICRO_WIDTH, mask--) {
			m = *mask;
			static_assert(MICRO_WIDTH <= sizeof(m) * CHAR_BIT, "Undefined left-shift behavior.");
			for (j = MICRO_WIDTH; j != 0; j -= v, m <<= v) {
				v = *src++;
				if (v > 0) {
					RenderLine(dst, src, v, m, light);
					src += v;
					dst += v;
				} else {
					v = -v;
					dst += v;
				}
			}
		}
		break;
	case MET_LTRIANGLE:
		for (i = MICRO_HEIGHT - 2; i >= 0; i -= 2, dst -= BUFFER_WIDTH + MICRO_WIDTH, mask--) {
			src += i & 2;
			dst += i;
			RenderLine(dst, src, MICRO_WIDTH - i, *mask, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
		}
		for (i = 2; i != MICRO_HEIGHT; i += 2, dst -= BUFFER_WIDTH + MICRO_WIDTH, mask--) {
			src += i & 2;
			dst += i;
			RenderLine(dst, src, MICRO_WIDTH - i, *mask, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
		}
		break;
	case MET_RTRIANGLE:
		for (i = MICRO_HEIGHT - 2; i >= 0; i -= 2, dst -= BUFFER_WIDTH + MICRO_WIDTH, mask--) {
			RenderLine(dst, src, MICRO_WIDTH - i, *mask, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
			src += i & 2;
			dst += i;
		}
		for (i = 2; i != MICRO_HEIGHT; i += 2, dst -= BUFFER_WIDTH + MICRO_WIDTH, mask--) {
			RenderLine(dst, src, MICRO_WIDTH - i, *mask, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
			src += i & 2;
			dst += i;
		}
		break;
	case MET_LTRAPEZOID:
		for (i = MICRO_HEIGHT - 2; i >= 0; i -= 2, dst -= BUFFER_WIDTH + MICRO_WIDTH, mask--) {
			src += i & 2;
			dst += i;
			RenderLine(dst, src, MICRO_WIDTH - i, *mask, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
		}
		for (i = MICRO_HEIGHT / 2; i != 0; i--, dst -= BUFFER_WIDTH + MICRO_WIDTH, mask--) {
			RenderLine(dst, src, MICRO_WIDTH, *mask, light);
			src += MICRO_WIDTH;
			dst += MICRO_WIDTH;
		}
		break;
	case MET_RTRAPEZOID:
		for (i = MICRO_HEIGHT - 2; i >= 0; i -= 2, dst -= BUFFER_WIDTH + MICRO_WIDTH, mask--) {
			RenderLine(dst, src, MICRO_WIDTH - i, *mask, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
			src += i & 2;
			dst += i;
		}
		for (i = MICRO_HEIGHT / 2; i != 0; i--, dst -= BUFFER_WIDTH + MICRO_WIDTH, mask--) {
			RenderLine(dst, src, MICRO_WIDTH, *mask, light);
			src += MICRO_WIDTH;
			dst += MICRO_WIDTH;
		}
		break;
	default:
		ASSUME_UNREACHABLE
		break;
	}
}
/**
 * @brief Blit a micro CEL to the given buffer
 * @param pBuff Output buffer
 * @param levelCelBlock block/tile to draw
 *   the current MIN block of the level CEL file, as used during rendering of the level tiles.
 *      frameNum  := block & 0x0FFF
 *      frameType := block >> 12
 * @param light index of the light shade/trn to use
 */
static void RenderMicro(BYTE* pBuff, uint16_t levelCelBlock, BYTE light)
{
	int i, j;
	int8_t v;
	BYTE *src, *dst, encoding;
	uint32_t *pFrameTable;

	dst = pBuff;
	pFrameTable = (uint32_t*)pMicrosCel;

#if ASSET_MPL == 1
	src = &pMicrosCel[SwapLE32(pFrameTable[levelCelBlock & 0xFFF])];
	encoding = levelCelBlock >> 12;
#else
	src = &pMicrosCel[SwapLE32(pFrameTable[levelCelBlock])];
	encoding = *src;
	src++;
#endif

	static_assert(MICRO_HEIGHT - 2 < MICRO_WIDTH, "Line with negative or zero width.");
	switch (encoding) {
	case MET_SQUARE:
		for (i = MICRO_HEIGHT; i != 0; i--, dst -= BUFFER_WIDTH + MICRO_WIDTH) {
			RenderLine(dst, src, MICRO_WIDTH, light);
			src += MICRO_WIDTH;
			dst += MICRO_WIDTH;
		}
		break;
	case MET_TRANSPARENT:
		for (i = MICRO_HEIGHT; i != 0; i--, dst -= BUFFER_WIDTH + MICRO_WIDTH) {
			for (j = MICRO_WIDTH; j != 0; j -= v) {
				v = *src++;
				if (v > 0) {
					RenderLine(dst, src, v, light);
					src += v;
					dst += v;
				} else {
					v = -v;
					dst += v;
				}
			}
		}
		break;
	case MET_LTRIANGLE:
		for (i = MICRO_HEIGHT - 2; i >= 0; i -= 2, dst -= BUFFER_WIDTH + MICRO_WIDTH) {
			src += i & 2;
			dst += i;
			RenderLine(dst, src, MICRO_WIDTH - i, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
		}
		for (i = 2; i != MICRO_HEIGHT; i += 2, dst -= BUFFER_WIDTH + MICRO_WIDTH) {
			src += i & 2;
			dst += i;
			RenderLine(dst, src, MICRO_WIDTH - i, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
		}
		break;
	case MET_RTRIANGLE:
		for (i = MICRO_HEIGHT - 2; i >= 0; i -= 2, dst -= BUFFER_WIDTH + MICRO_WIDTH) {
			RenderLine(dst, src, MICRO_WIDTH - i, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
			src += i & 2;
			dst += i;
		}
		for (i = 2; i != MICRO_HEIGHT; i += 2, dst -= BUFFER_WIDTH + MICRO_WIDTH) {
			RenderLine(dst, src, MICRO_WIDTH - i, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
			src += i & 2;
			dst += i;
		}
		break;
	case MET_LTRAPEZOID:
		for (i = MICRO_HEIGHT - 2; i >= 0; i -= 2, dst -= BUFFER_WIDTH + MICRO_WIDTH) {
			src += i & 2;
			dst += i;
			RenderLine(dst, src, MICRO_WIDTH - i, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
		}
		for (i = MICRO_HEIGHT / 2; i != 0; i--, dst -= BUFFER_WIDTH + MICRO_WIDTH) {
			RenderLine(dst, src, MICRO_WIDTH, light);
			src += MICRO_WIDTH;
			dst += MICRO_WIDTH;
		}
		break;
	case MET_RTRAPEZOID:
		for (i = MICRO_HEIGHT - 2; i >= 0; i -= 2, dst -= BUFFER_WIDTH + MICRO_WIDTH) {
			RenderLine(dst, src, MICRO_WIDTH - i, light);
			src += MICRO_WIDTH - i;
			dst += MICRO_WIDTH - i;
			src += i & 2;
			dst += i;
		}
		for (i = MICRO_HEIGHT / 2; i != 0; i--, dst -= BUFFER_WIDTH + MICRO_WIDTH) {
			RenderLine(dst, src, MICRO_WIDTH, light);
			src += MICRO_WIDTH;
			dst += MICRO_WIDTH;
		}
		break;
	default:
		ASSUME_UNREACHABLE
		break;
	}
}
#if 0
/**
 * @brief Render a black tile
 * @param sx Back buffer coordinate
 * @param sy Back buffer coordinate
 */
void world_draw_black_tile(int sx, int sy)
{
	int i;
	BYTE* dst;

	if (sx <= SCREEN_X - TILE_WIDTH || sx >= SCREEN_X + SCREEN_WIDTH)
		return;

	if (sy < SCREEN_Y || sy >= SCREEN_Y + SCREEN_HEIGHT + TILE_HEIGHT)
		return;

	static_assert(TILE_WIDTH / TILE_HEIGHT == 2, "world_draw_black_tile relies on fix width/height ratio of the floor-tile.");
	dst = &gpBuffer[BUFFERXY(sx, sy)] + TILE_WIDTH / 2 - 2;

	for (i = 1; i <= TILE_HEIGHT / 2; i++, dst -= BUFFER_WIDTH + 2) {
//#ifdef NO_OVERDRAW
//		if (dst < gpBufEnd)
//#endif
			memset(dst, 0, 4 * i);
	}
	dst += 4;
	for (i = TILE_HEIGHT / 2 - 1; i >= 1; i--, dst -= BUFFER_WIDTH - 2) {
//#ifdef NO_OVERDRAW
//		if (dst < gpBufEnd)
//#endif
			memset(dst, 0, 4 * i);
	}
}
#endif

void RenderSubtileFloor(int sx, int sy, int pn, BYTE light)
{
	BYTE *dst, tmp;
	uint16_t levelCelBlock;
	uint16_t* pMap;
	dst = &gpBuffer[BUFFERXY(sx, sy)];

	pMap = &pSubtiles[pn][0];
	tmp = microFlags[pn];

	if ((tmp & (TMIF_LEFT_REDRAW | TMIF_LEFT_FOLIAGE)) != TMIF_LEFT_REDRAW) {
		for (int j = 0; j < ASSET_MPL; j++) {
			for (int i = 0; i < ASSET_MPL; i++) {
				levelCelBlock = pMap[i + ASSET_MPL * 2 * j];
				if (levelCelBlock != 0) {
					RenderMicro(dst + MICRO_WIDTH * i - BUFFER_WIDTH * j * MICRO_HEIGHT, levelCelBlock, light);
				}
			}
		}
	}
	if ((tmp & (TMIF_RIGHT_REDRAW | TMIF_RIGHT_FOLIAGE)) != TMIF_RIGHT_REDRAW) {
		for (int j = 0; j < ASSET_MPL; j++) {
			for (int i = 0; i < ASSET_MPL; i++) {
				levelCelBlock = pMap[i + ASSET_MPL + ASSET_MPL * 2 * j];
				if (levelCelBlock != 0) {
					RenderMicro(dst + ASSET_MPL * MICRO_WIDTH + MICRO_WIDTH * i - BUFFER_WIDTH * j * MICRO_HEIGHT, levelCelBlock, light);
				}
			}
		}
	}
}

void RenderSubtileWall(int sx, int sy, int pn, int i, int limit, bool trans, BYTE light)
{
	BYTE* dst;
	uint16_t levelCelBlock;
	uint16_t* pMap;
	int tmp, mask;
	dst = &gpBuffer[BUFFERXY(sx, sy)];

	pMap = &pSubtiles[pn][i];
	tmp = microFlags[pn];
	tmp &= trans ? ~0 : ~(TMIF_LEFT_WALL_TRANS | TMIF_RIGHT_WALL_TRANS | TMIF_WALL_TRANS);
	if (i == 0) {
		if (tmp & TMIF_LEFT_REDRAW) {
			for (int j = 0; j < ASSET_MPL; j++) {
				for (int k = 0; k < ASSET_MPL; k++) {
					levelCelBlock = pMap[k + j * ASSET_MPL * 2];
					if (levelCelBlock != 0) {
						mask = DMT_NONE;
#if ASSET_MPL == 1
						if (tmp & TMIF_LEFT_WALL_TRANS) {
							mask = DMT_LTFLOOR;
						} else if (tmp & TMIF_LEFT_FOLIAGE) {
							mask = DMT_LFLOOR;
						}
#elif ASSET_MPL == 2
						if (tmp & TMIF_LEFT_WALL_TRANS) {
							static int leftTrnMasksEven[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_NONE,              DMT_NONE,
								DMT_FLOOR_TRN_UP_LEFT, DMT_LTFLOOR,
								// clang-format on
							};
							mask = leftTrnMasksEven[j][k];
						} else if (tmp & TMIF_LEFT_FOLIAGE) {
							static int leftFolMasksEven[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_FLOOR_LOW_BOTTOM_LEFT, DMT_FLOOR_BOTTOM_LEFT,
								DMT_FLOOR_UP_TOP_LEFT,     DMT_FLOOR_TOP_LEFT,
								// clang-format on
							};
							mask = leftFolMasksEven[j][k];
						}
#elif ASSET_MPL == 3
						if (tmp & TMIF_LEFT_WALL_TRANS) {
							static int leftTrnMasksOdd[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_NONE,    DMT_NONE,              DMT_NONE,
								DMT_LTFLOOR, DMT_NONE,              DMT_NONE,
								DMT_TWALL,   DMT_FLOOR_TRN_UP_LEFT, DMT_LTFLOOR,
								// clang-format on
							};
							mask = leftTrnMasksOdd[j][k];
						} else if (tmp & TMIF_LEFT_FOLIAGE) {
							static int leftFolMasksOdd[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_NONE,   DMT_FLOOR_LOW_BOTTOM_LEFT, DMT_FLOOR_BOTTOM_LEFT,
								DMT_LFLOOR, DMT_EMPTY,                 DMT_EMPTY,
								DMT_NONE,   DMT_FLOOR_UP_TOP_LEFT,     DMT_FLOOR_TOP_LEFT,
								// clang-format on
							};
							mask = leftFolMasksOdd[j][k];
						}
#elif ASSET_MPL == 4
						if (tmp & TMIF_LEFT_WALL_TRANS) {
							static int leftTrnMasksEven[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_NONE,              DMT_NONE,    DMT_NONE,              DMT_NONE,
								DMT_NONE,              DMT_NONE,    DMT_NONE,              DMT_NONE,
								DMT_FLOOR_TRN_UP_LEFT, DMT_LTFLOOR, DMT_NONE,              DMT_NONE,
								DMT_TWALL,             DMT_TWALL,   DMT_FLOOR_TRN_UP_LEFT, DMT_LTFLOOR,
								// clang-format on
							};
							mask = leftTrnMasksEven[j][k];
						} else if (tmp & TMIF_LEFT_FOLIAGE) {
							static int leftFolMasksEven[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_NONE,                  DMT_NONE,              DMT_FLOOR_LOW_BOTTOM_LEFT, DMT_FLOOR_BOTTOM_LEFT,
							    DMT_FLOOR_LOW_BOTTOM_LEFT, DMT_FLOOR_BOTTOM_LEFT, DMT_EMPTY,                 DMT_EMPTY,
								DMT_FLOOR_UP_TOP_LEFT,     DMT_FLOOR_TOP_LEFT,    DMT_EMPTY,                 DMT_EMPTY,
								DMT_NONE,                  DMT_NONE,              DMT_FLOOR_UP_TOP_LEFT,     DMT_FLOOR_TOP_LEFT,
								// clang-format on
							};
							mask = leftFolMasksEven[j][k];
						}
#else
					bool ASSET_EVEN = (ASSET_MPL & 1) == 0;
					static int leftTrnMasksEven[] = {
						// clang-format off
						DMT_NONE, DMT_NONE, DMT_FLOOR_TRN_UP_LEFT, DMT_LTFLOOR,
						DMT_NONE, DMT_NONE, DMT_NONE /*DMT_LTFLOOR*/, DMT_NONE /*DMT_LTFLOOR*/,
						DMT_TWALL, DMT_TWALL, DMT_TWALL, DMT_TWALL,
						DMT_TWALL, DMT_TWALL, DMT_TWALL, DMT_TWALL,
						DMT_NONE, DMT_NONE/*, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,*/
						// clang-format on
					};
					static int leftTrnMasksOdd[] = {
						// clang-format off
						DMT_NONE, DMT_NONE, DMT_LTFLOOR, DMT_FLOOR_TRN_UP_LEFT,
						DMT_NONE, DMT_NONE, DMT_LTFLOOR, DMT_LTFLOOR,
						DMT_TWALL, DMT_TWALL, DMT_TWALL, DMT_TWALL,
						DMT_TWALL, DMT_TWALL, DMT_TWALL, DMT_TWALL,
						DMT_NONE, DMT_NONE/*, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,*/
						// clang-format on
					};
					static int leftFolMasksEven[] = {
						// clang-format off
						DMT_EMPTY, DMT_EMPTY, DMT_FLOOR_UP_TOP_LEFT, DMT_FLOOR_TOP_LEFT,
						DMT_FLOOR_LOW_BOTTOM_LEFT, DMT_FLOOR_BOTTOM_LEFT, DMT_NONE /*DMT_LFLOOR*/, DMT_NONE /*DMT_LFLOOR*/,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE/*, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,*/
						// clang-format on
					};
					static int leftFolMasksOdd[] = {
						// clang-format off
						DMT_EMPTY, DMT_EMPTY, DMT_FLOOR_TOP_LEFT, DMT_FLOOR_UP_TOP_LEFT,
						DMT_FLOOR_BOTTOM_LEFT, DMT_FLOOR_LOW_BOTTOM_LEFT, DMT_LFLOOR, DMT_LFLOOR,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE/*, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,*/
						// clang-format on
					};
					mask = (k & 1)                                 // odd
					 | ((j == (ASSET_MPL + k) / 2) << 1)           // onUpperTop
					 | (((j + 1) == (ASSET_MPL - k + 1) / 2) << 2) // onLowerBottom
					 | ((j > (ASSET_MPL + k) / 2) << 3)            // upperTop
					 | (((j + 1) < (ASSET_MPL - k + 1) / 2) << 4); // lowerBottom
					if (tmp & TMIF_LEFT_WALL_TRANS) {
						if (ASSET_EVEN)
							mask = leftTrnMasksEven[mask];
						else
							mask = leftTrnMasksOdd[mask];
					} else if (tmp & TMIF_LEFT_FOLIAGE) {
						if (ASSET_EVEN)
							mask = leftFolMasksEven[mask];
						else
							mask = leftFolMasksOdd[mask];
					} else {
						mask = DMT_NONE;
					}
#endif /* ASSET_MPL */
						BYTE* pBuff = dst + MICRO_WIDTH * k - j * BUFFER_WIDTH * MICRO_HEIGHT;
						if (mask == DMT_NONE)
							RenderMicro(pBuff, levelCelBlock, light);
						else
							RenderMicro(pBuff, levelCelBlock, mask, light);
					}
				}
			}
		}
		pMap += ASSET_MPL;
		if (tmp & TMIF_RIGHT_REDRAW) {
			for (int j = 0; j < ASSET_MPL; j++) {
				for (int k = 0; k < ASSET_MPL; k++) {
					levelCelBlock = pMap[k + j * ASSET_MPL * 2];
					if (levelCelBlock != 0) {
						mask = DMT_NONE;
#if ASSET_MPL == 1
						if (tmp & TMIF_RIGHT_WALL_TRANS) {
							mask = DMT_RTFLOOR; // &RightMask[MICRO_HEIGHT - 1];
						} else if (tmp & TMIF_RIGHT_FOLIAGE) {
							mask = DMT_RFLOOR; // &RightFoliageMask[MICRO_HEIGHT - 1];
						}
#elif ASSET_MPL == 2
						if (tmp & TMIF_RIGHT_WALL_TRANS) {
							static int rightTrnMasksEven[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_NONE,    DMT_NONE,
								DMT_RTFLOOR, DMT_FLOOR_TRN_UP_RIGHT,
								// clang-format on
							};
							mask = rightTrnMasksEven[j][k];
						} else if (tmp & TMIF_RIGHT_FOLIAGE) {
							static int rightFolMasksEven[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_FLOOR_BOTTOM_RIGHT, DMT_FLOOR_LOW_BOTTOM_RIGHT,
								DMT_FLOOR_TOP_RIGHT,    DMT_FLOOR_UP_TOP_RIGHT,
								// clang-format on
							};
							mask = rightFolMasksEven[j][k];
						}
#elif ASSET_MPL == 3
						if (tmp & TMIF_RIGHT_WALL_TRANS) {
							static int rightTrnMasksOdd[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_NONE,    DMT_NONE,               DMT_NONE,
								DMT_NONE,    DMT_NONE,               DMT_RTFLOOR,
								DMT_RTFLOOR, DMT_FLOOR_TRN_UP_RIGHT, DMT_TWALL,
								// clang-format on
							};
							mask = rightTrnMasksOdd[j][k];
						} else if (tmp & TMIF_RIGHT_FOLIAGE) {
							static int rightFolMasksOdd[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_FLOOR_BOTTOM_RIGHT, DMT_FLOOR_LOW_BOTTOM_RIGHT, DMT_NONE,
								DMT_EMPTY,              DMT_EMPTY,                  DMT_RFLOOR,
								DMT_FLOOR_TOP_RIGHT,    DMT_FLOOR_UP_TOP_RIGHT,     DMT_NONE,
								// clang-format on
							};
							mask = rightFolMasksOdd[j][k];
						}
#elif ASSET_MPL == 4
						if (tmp & TMIF_RIGHT_WALL_TRANS) {
							static int rightTrnMasksEven[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_NONE,    DMT_NONE,               DMT_NONE,    DMT_NONE,
								DMT_NONE,    DMT_NONE,               DMT_NONE,    DMT_NONE,
								DMT_NONE,    DMT_NONE,               DMT_RTFLOOR, DMT_FLOOR_TRN_UP_RIGHT,
								DMT_RTFLOOR, DMT_FLOOR_TRN_UP_RIGHT, DMT_TWALL,   DMT_TWALL,
								// clang-format on
							};
							mask = rightTrnMasksEven[j][k];
						} else if (tmp & TMIF_RIGHT_FOLIAGE) {
							static int rightFolMasksEven[ASSET_MPL][ASSET_MPL] = {
								// clang-format off
								DMT_FLOOR_BOTTOM_RIGHT, DMT_FLOOR_LOW_BOTTOM_RIGHT, DMT_NONE,               DMT_NONE,
								DMT_EMPTY,              DMT_EMPTY,                  DMT_FLOOR_BOTTOM_RIGHT, DMT_FLOOR_LOW_BOTTOM_RIGHT,
								DMT_EMPTY,              DMT_EMPTY,                  DMT_FLOOR_TOP_RIGHT,    DMT_FLOOR_UP_TOP_RIGHT,
								DMT_FLOOR_TOP_RIGHT,    DMT_FLOOR_UP_TOP_RIGHT,     DMT_NONE,               DMT_NONE,
								// clang-format on
							};
							mask = rightFolMasksEven[j][k];
						}
#else
					bool ASSET_EVEN = (ASSET_MPL & 1) == 0;
					static int rightTrnMasksEven[] = {
						// clang-format off
						DMT_NONE, DMT_NONE, DMT_FLOOR_TRN_UP_RIGHT, DMT_RTFLOOR,
						DMT_NONE, DMT_NONE, DMT_NONE /*DMT_RTFLOOR*/, DMT_NONE /*DMT_RTFLOOR*/,
						DMT_TWALL, DMT_TWALL, DMT_TWALL, DMT_TWALL,
						DMT_TWALL, DMT_TWALL, DMT_TWALL, DMT_TWALL,
						DMT_NONE, DMT_NONE/*, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,*/
						// clang-format on
					};
					static int rightTrnMasksOdd[] = {
						// clang-format off
						DMT_NONE, DMT_NONE, DMT_RTFLOOR, DMT_FLOOR_TRN_UP_RIGHT,
						DMT_NONE, DMT_NONE, DMT_RTFLOOR, DMT_RTFLOOR,
						DMT_TWALL, DMT_TWALL, DMT_TWALL, DMT_TWALL,
						DMT_TWALL, DMT_TWALL, DMT_TWALL, DMT_TWALL,
						DMT_NONE, DMT_NONE/*, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,*/
						// clang-format on
					};
					static int rightFolMasksEven[] = {
						// clang-format off
						DMT_EMPTY, DMT_EMPTY, DMT_FLOOR_UP_TOP_RIGHT, DMT_FLOOR_TOP_RIGHT,
						DMT_FLOOR_LOW_BOTTOM_RIGHT, DMT_FLOOR_BOTTOM_RIGHT, DMT_NONE /*DMT_RFLOOR*/, DMT_NONE /*DMT_RFLOOR*/,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE/*, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,*/
						// clang-format on
					};
					static int rightFolMasksOdd[] = {
						// clang-format off
						DMT_EMPTY, DMT_EMPTY, DMT_FLOOR_TOP_RIGHT, DMT_FLOOR_UP_TOP_RIGHT,
						DMT_FLOOR_BOTTOM_RIGHT, DMT_FLOOR_LOW_BOTTOM_RIGHT, DMT_RFLOOR, DMT_RFLOOR,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE/*, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,
						DMT_NONE, DMT_NONE, DMT_NONE, DMT_NONE,*/
						// clang-format on
					};
					mask = ((ASSET_MPL - 1 - k) & 1)                                 // odd
					 | ((j == (ASSET_MPL + (ASSET_MPL - 1 - k)) / 2) << 1)           // onUpperTop
					 | (((j + 1) == (ASSET_MPL - (ASSET_MPL - 1 - k) + 1) / 2) << 2) // onLowerBottom
					 | ((j > (ASSET_MPL + (ASSET_MPL - 1 - k)) / 2) << 3)            // upperTop
					 | (((j + 1) < (ASSET_MPL - (ASSET_MPL - 1 - k) + 1) / 2) << 4); // lowerBottom
					if (tmp & TMIF_RIGHT_WALL_TRANS) {
						if (ASSET_EVEN)
							mask = rightTrnMasksEven[mask];
						else
							mask = rightTrnMasksOdd[mask];
					} else if (tmp & TMIF_RIGHT_FOLIAGE) {
						if (ASSET_EVEN)
							mask = rightFolMasksEven[mask];
						else
							mask = rightFolMasksOdd[mask];
					} else {
						mask = DMT_NONE;
					}
#endif  /* ASSET_MPL */
						BYTE* pBuff = dst + ASSET_MPL * MICRO_WIDTH + MICRO_WIDTH * k - j * BUFFER_WIDTH * MICRO_HEIGHT;
						if (mask == DMT_NONE)
							RenderMicro(pBuff, levelCelBlock, light);
						else
							RenderMicro(pBuff, levelCelBlock, mask, light);
					}
				}
			}
		}
		pMap += (TILE_WIDTH / MICRO_WIDTH) * (TILE_HEIGHT / MICRO_HEIGHT) - ASSET_MPL;
		dst -= BUFFER_WIDTH * TILE_HEIGHT;
		i = (TILE_WIDTH / MICRO_WIDTH) * (TILE_HEIGHT / MICRO_HEIGHT); // ASSET_MPL
	}

	mask = (tmp & TMIF_WALL_TRANS) ? DMT_TWALL : DMT_NONE;
	while (i < limit) {
		for (int j = 0; j < (TILE_WIDTH / MICRO_WIDTH); j++) {
			levelCelBlock = *pMap;
			if (levelCelBlock != 0) {
				if (mask == DMT_NONE)
					RenderMicro(dst, levelCelBlock, light);
				else
					RenderMicro(dst, levelCelBlock, DMT_TWALL, light);
			}
			pMap++;
			dst += MICRO_WIDTH;
		}
		i += (TILE_WIDTH / MICRO_WIDTH);
		dst -= TILE_WIDTH + BUFFER_WIDTH * MICRO_HEIGHT;
	}
}

DEVILUTION_END_NAMESPACE
