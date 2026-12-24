#include <gtest/gtest.h>
#include <cstring>
#include "Engine/Source/Images/MippedImg.h"
#include "Engine/Source/Images/tga.h"
#include "Engine/Source/Services/Types.h"

// ============================================================================
// Harness dos modulos legados - alvo inicial: Images.
// Testes reais de funcoes puras: calculo de mip levels, bit depth por formato
// e compressao RLE do TGA. Nenhum destes testes inicializa device grafico.
// ============================================================================

TEST(MippedImgTest, GetBitDepthPerFormat) {
    EXPECT_EQ(GetBitDepth(PIXEL_DXT1), 4u);
    EXPECT_EQ(GetBitDepth(PIXEL_DXT3), 8u);
    EXPECT_EQ(GetBitDepth(PIXEL_DXT5), 8u);
    EXPECT_EQ(GetBitDepth(PIXEL_A8), 8u);
    EXPECT_EQ(GetBitDepth(PIXEL_ARGB8888), 32u);
    EXPECT_EQ(GetBitDepth(PIXEL_ARGB1555), 16u);
    EXPECT_EQ(GetBitDepth(PIXEL_ARGB4444), 16u);
    EXPECT_EQ(GetBitDepth(PIXEL_RGB565), 16u);
    // Formato fora da tabela: comportamento documentado e 0.
    EXPECT_EQ(GetBitDepth(PIXEL_UNSPECIFIED), 0u);
}

TEST(MippedImgTest, CalcLevelCountHalvesUntilOneByOne) {
    EXPECT_EQ(CalcLevelCount(1, 1), 1u);
    EXPECT_EQ(CalcLevelCount(8, 8), 4u);   // 8x8, 4x4, 2x2, 1x1
    EXPECT_EQ(CalcLevelCount(256, 256), 9u);
    EXPECT_EQ(CalcLevelCount(8, 1), 4u);   // 8x1, 4x1, 2x1, 1x1
}

TEST(MippedImgTest, CalcLevelCountHandlesDxtBlockAspect) {
    // width == 6*height: a largura e dividida por 6 antes de halvar (blocos 4x4).
    EXPECT_EQ(CalcLevelCount(6, 1), 1u);
    EXPECT_EQ(CalcLevelCount(12, 2), 2u);
    EXPECT_EQ(CalcLevelCount(24, 4), 3u);
}

TEST(MippedImgTest, CalcLevelSizeArgb8888) {
    // 8x8 ARGB8888: 8*8*32/8 = 256 bytes no nivel 0.
    EXPECT_EQ(CalcLevelSize(0, 8, 8, PIXEL_ARGB8888), 256u);
    EXPECT_EQ(CalcLevelSize(1, 8, 8, PIXEL_ARGB8888), 64u);
    EXPECT_EQ(CalcLevelSize(2, 8, 8, PIXEL_ARGB8888), 16u);
    // Abaixo de 1x1 o nivel satura em 1x1 (4 bytes).
    EXPECT_EQ(CalcLevelSize(4, 8, 8, PIXEL_ARGB8888), 4u);
}

TEST(MippedImgTest, CalcLevelSizeClampsDxtBlocksToFourByFour) {
    EXPECT_EQ(CalcLevelSize(0, 8, 8, PIXEL_DXT1), 32u); // 4 blocos 4x4 * 8 bytes
    EXPECT_EQ(CalcLevelSize(1, 8, 8, PIXEL_DXT1), 8u);  // 4x4 -> 1 bloco
    EXPECT_EQ(CalcLevelSize(2, 8, 8, PIXEL_DXT1), 8u);  // 2x2 e elevado a 4x4
    EXPECT_EQ(CalcLevelSize(3, 8, 8, PIXEL_DXT1), 8u);  // 1x1 e elevado a 4x4
}

TEST(MippedImgTest, CalcLevelSizeDxtSpecialAspect) {
    // width == 6*height no nivel: altura minima 4 e largura = 6*altura.
    EXPECT_EQ(CalcLevelSize(0, 24, 4, PIXEL_DXT1), 48u); // 24*4*4/8
}

TEST(MippedImgTest, CalcLevelSizeArgb2565AddsAlphaPlane) {
    // ARGB2565: 2 bytes por pixel + 2 bits de alpha por pixel (minimo 1 byte).
    EXPECT_EQ(CalcLevelSize(0, 8, 8, PIXEL_ARGB2565), 144u); // 16 + 128
    EXPECT_EQ(CalcLevelSize(0, 2, 2, PIXEL_ARGB2565), 9u);   // 1 + 8
    EXPECT_EQ(CalcLevelSize(0, 1, 1, PIXEL_ARGB2565), 3u);   // 1 + 2
}

TEST(MippedImgTest, CalcLevelOffsetSumsPreviousLevels) {
    EXPECT_EQ(CalcLevelOffset(0, 8, 8, PIXEL_ARGB8888), 0u);
    EXPECT_EQ(CalcLevelOffset(2, 8, 8, PIXEL_ARGB8888), 320u); // 256 + 64
    EXPECT_EQ(CalcLevelOffset(4, 8, 8, PIXEL_ARGB8888), 340u); // + 16 + 4
}

TEST(MippedImgTest, FullShrinkAveragesWithAlphaWeighting) {
    C4Pixel src[4] = {
        {0, 0, 10, 255}, {0, 0, 20, 255},
        {0, 0, 30, 255}, {0, 0, 40, 255},
    };
    C4Pixel dest;
    FullShrink(&dest, 1, 1, src, 2, 2);
    EXPECT_EQ(dest.m_r, 25);  // (10+20+30+40)/4
    EXPECT_EQ(dest.m_a, 255); // (255*4)/4
}

TEST(MippedImgTest, FullShrinkFallsBackToPlainAverageWhenTransparent) {
    C4Pixel src[4] = {
        {0, 0, 10, 0}, {0, 0, 20, 0},
        {0, 0, 30, 0}, {0, 0, 40, 0},
    };
    C4Pixel dest;
    FullShrink(&dest, 1, 1, src, 2, 2);
    EXPECT_EQ(dest.m_r, 25); // alpha total 0: media simples
    EXPECT_EQ(dest.m_a, 0);
}

TEST(MippedImgTest, FullShrinkWeightsColorByAlpha) {
    C4Pixel src[4] = {
        {0, 0, 100, 255}, {0, 0, 200, 0},
        {0, 0, 200, 0}, {0, 0, 200, 0},
    };
    C4Pixel dest;
    FullShrink(&dest, 1, 1, src, 2, 2);
    EXPECT_EQ(dest.m_r, 100); // so o pixel opaco pesa
    EXPECT_EQ(dest.m_a, 63);  // 255/4 truncado
}

TEST(MippedImgTest, FullShrinkTwoByTwoDestPreservesUniformBlocks) {
    C4Pixel src[16];
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            src[y * 4 + x] = {0, 0, static_cast<uint8_t>((y / 2) * 2 + (x / 2)), 255};
        }
    }
    C4Pixel dest[4];
    FullShrink(dest, 2, 2, src, 4, 4);
    EXPECT_EQ(dest[0].m_r, 0);
    EXPECT_EQ(dest[1].m_r, 1);
    EXPECT_EQ(dest[2].m_r, 2);
    EXPECT_EQ(dest[3].m_r, 3);
}

static CTgaFile MakeTga(uint8_t pixelDepth, uint16_t width, uint16_t height) {
    CTgaFile tga;
    memset(&tga.m_header, 0, sizeof(tga.m_header));
    tga.m_header.m_bPixelDepth = pixelDepth;
    tga.m_header.m_wWidth = width;
    tga.m_header.m_wHeight = height;
    tga.m_imageBytes = 0;
    return tga;
}

TEST(TgaFileTest, CountRunCountsEqualPixels) {
    CTgaFile tga = MakeTga(8, 0, 0);
    const uint8_t data[] = {5, 5, 5, 7};
    EXPECT_EQ(tga.CountRun(data, 4), 3);
}

TEST(TgaFileTest, CountRunCapsAt128) {
    CTgaFile tga = MakeTga(8, 0, 0);
    uint8_t data[200];
    memset(data, 9, sizeof(data));
    EXPECT_EQ(tga.CountRun(data, 200), 128);
}

TEST(TgaFileTest, CountRunUsesPixelWidth) {
    CTgaFile tga = MakeTga(32, 0, 0);
    const uint8_t data[] = {1, 2, 3, 4, 1, 2, 3, 4, 9, 9, 9, 9};
    EXPECT_EQ(tga.CountRun(data, 3), 2);
}

TEST(TgaFileTest, RleCompressLineEmitsRunPacket) {
    CTgaFile tga = MakeTga(8, 8, 1);
    uint8_t src[8];
    memset(src, 7, sizeof(src));
    uint8_t out[16] = {};
    uint8_t* in = src;
    uint8_t* dst = out;
    EXPECT_EQ(tga.RleCompressLine(&in, &dst), 1);
    ASSERT_EQ(dst - out, 2);
    EXPECT_EQ(out[0], 0x87); // run de 8 pixels
    EXPECT_EQ(out[1], 7);
}

TEST(TgaFileTest, RleCompressLineGivesUpWhenNotSmallerThanRaw) {
    CTgaFile tga = MakeTga(8, 4, 1);
    uint8_t src[4] = {7, 7, 7, 9};
    uint8_t out[16] = {};
    uint8_t* in = src;
    uint8_t* dst = out;
    // RLE (2 bytes) + pacote raw (2 bytes) nao e menor que 4 bytes crus.
    EXPECT_EQ(tga.RleCompressLine(&in, &dst), 0);
}
