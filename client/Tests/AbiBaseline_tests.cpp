#include <gtest/gtest.h>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include "Engine/Source/Base/CDataStore.h"
#include "Engine/Source/BlizzardCore/Source/Packages/Mopaq/SFileArchives.h"
#include "Engine/Source/BlizzardCore/Source/Packages/Streaming/Streaming.h"
#include "Engine/Source/ComSat/ComSatNetwork.h"
#include "Engine/Source/Images/tga.h"
#include "Engine/Source/Os/OsTcp.h"
#include "Engine/Source/Tempest/C3Vector.h"
#include "Engine/Source/Tempest/C4Quaternion.h"
#include "WoW/Source/DB/Rec/AchievementRec.h"
#include "WoW/Source/DB/Rec/CharTitlesRec.h"
#include "WoW/Source/DB/Rec/DestructibleModelDataRec.h"
#include "WoW/Source/Object/CMoveSpline.h"
#include "WoW/Source/Object/Combat.h"
#include "WoW/Source/Object/ObjectClient/AuraData.h"
#include "WoW/Source/Object/Passenger.h"
#include "WoW/Source/Object/WGUID.h"
#include "WoW/Source/WowServices/Types.h"
#include "WoW/Source/WowServices/WowConnection.h"
#include "WoW/Source/WowServices/WowConnectionNet.h"

// ============================================================================
// F0 (#201) - Baseline multiplataforma e congelamento de ABI (Windows/MSVC x64)
//
// Valores MEDIDOS compilando esta suite (sizeof/offsetof no x64). Os offsets
// comentados nos headers sao do binario Win32 original (12340): onde ha
// ponteiro/handle, o x64 diverge e o valor congelado aqui e o x64 medido.
// Structs pack(1)/pack(4) de fio/arquivo sem ponteiros tem o mesmo layout
// nas duas arquiteturas e sao congelados sem guarda de arquitetura.
// Tipos nao-standard-layout (heranca com membros na base/derivada, virtuais
// ou TSLinkedNode) NAO usam offsetof em static_assert: usam apenas sizeof
// e, nos testes de runtime, diferenca de endereco em objeto real.
// ============================================================================

#if defined(WOWDECOMP_ARCH_64) || defined(_M_X64)
#define WOW_F0_X64 1
#else
#define WOW_F0_X64 0
#endif

// --- Arquivo/fio, sem ponteiros: layout identico em x86 e x64 ---------------
static_assert(sizeof(TGAHeader) == 18, "TGAHeader");
static_assert(offsetof(TGAHeader, m_wColorMapStartIndex) == 3, "TGAHeader");
static_assert(offsetof(TGAHeader, m_wWidth) == 12, "TGAHeader");
static_assert(offsetof(TGAHeader, m_bPixelDepth) == 16, "TGAHeader");
static_assert(offsetof(TGAHeader, m_desc) == 17, "TGAHeader");
static_assert(sizeof(TGAFooter) == 26, "TGAFooter");
static_assert(offsetof(TGAFooter, m_szSigniture) == 8, "TGAFooter");
static_assert(sizeof(TGA32Pixel) == 4 && offsetof(TGA32Pixel, m_a) == 3, "TGA32Pixel");
static_assert(sizeof(TGAImageDesc) == 1, "TGAImageDesc: so sizeof (bitfields, sem offsetof)");

static_assert(sizeof(CHARACTER_CREATE_INFO) == 57, "CHARACTER_CREATE_INFO");
static_assert(offsetof(CHARACTER_CREATE_INFO, m_raceID) == 48, "CHARACTER_CREATE_INFO");
static_assert(offsetof(CHARACTER_CREATE_INFO, m_outfitID) == 56, "CHARACTER_CREATE_INFO");
static_assert(sizeof(REALM_INFO) == 328, "REALM_INFO");
static_assert(offsetof(REALM_INFO, m_realmName) == 6, "REALM_INFO");
static_assert(offsetof(REALM_INFO, m_realmAddress) == 262, "REALM_INFO");
static_assert(offsetof(REALM_INFO, m_population) == 296, "REALM_INFO");
static_assert(offsetof(REALM_INFO, m_versionBuild) == 324, "REALM_INFO");

static_assert(sizeof(NETADDR) == 16 && sizeof(NETCONNADDR) == 32, "NETCONNADDR");
static_assert(offsetof(NETCONNADDR, selfAddr) == 16, "NETCONNADDR");

static_assert(sizeof(WOWGUID) == 8 && offsetof(WOWGUID, m_guid) == 0, "WOWGUID");
static_assert(sizeof(C3Vector) == 12 && offsetof(C3Vector, z) == 8, "C3Vector");
static_assert(sizeof(C4Quaternion) == 16 && offsetof(C4Quaternion, w) == 12, "C4Quaternion");
static_assert(sizeof(CMoveSplineFaceData) == 12 && offsetof(CMoveSplineFaceData, m_target) == 0, "CMoveSplineFaceData");
static_assert(sizeof(AuraData) == 24 && offsetof(AuraData, m_spellId) == 8, "AuraData");
static_assert(offsetof(AuraData, m_endTime) == 20, "AuraData");
static_assert(sizeof(SortedAuraInfo) == 8 && offsetof(SortedAuraInfo, m_spellId) == 4, "SortedAuraInfo");
static_assert(sizeof(CCombat) == 8 && offsetof(CCombat, m_attacking) == 0, "CCombat");

static_assert(sizeof(System_SFile::BLOCKENTRY) == 49, "BLOCKENTRY");
static_assert(offsetof(System_SFile::BLOCKENTRY, m_flags) == 16, "BLOCKENTRY");
static_assert(offsetof(System_SFile::BLOCKENTRY, m_md5) == 32, "BLOCKENTRY");
static_assert(offsetof(System_SFile::BLOCKENTRY, m_md5Check) == 48, "BLOCKENTRY");
static_assert(sizeof(System_SFile::HASHENTRY) == 16, "HASHENTRY");
static_assert(offsetof(System_SFile::HASHENTRY, m_locale) == 8, "HASHENTRY");
static_assert(offsetof(System_SFile::HASHENTRY, m_blockIndex) == 12, "HASHENTRY");
static_assert(sizeof(System_SFile::MPQHEADER) == 44, "MPQHEADER");
static_assert(offsetof(System_SFile::MPQHEADER, m_formatVersion) == 12, "MPQHEADER");
static_assert(offsetof(System_SFile::MPQHEADER, m_hiBlockTablePos) == 32, "MPQHEADER");
static_assert(offsetof(System_SFile::MPQHEADER, m_blockTablePosHi) == 42, "MPQHEADER");

static_assert(sizeof(Blizzard::Streaming::StorageHeader) == 321, "StorageHeader");
static_assert(offsetof(Blizzard::Streaming::StorageHeader, m_version) == 260, "StorageHeader");
static_assert(offsetof(Blizzard::Streaming::StorageHeader, m_flags) == 292, "StorageHeader");
static_assert(offsetof(Blizzard::Streaming::StorageHeader, m_size) == 297, "StorageHeader");
static_assert(offsetof(Blizzard::Streaming::StorageHeader, m_blockCount) == 317, "StorageHeader");
static_assert(sizeof(Blizzard::Streaming::StorageBlockRecord) == 24, "StorageBlockRecord");
static_assert(offsetof(Blizzard::Streaming::StorageBlockRecord, m_offset) == 4, "StorageBlockRecord");
static_assert(offsetof(Blizzard::Streaming::StorageBlockRecord, m_size) == 20, "StorageBlockRecord");
static_assert(sizeof(Blizzard::Streaming::StorageBlock) == 32, "StorageBlock");
static_assert(offsetof(Blizzard::Streaming::StorageBlock, m_offset) == 4, "StorageBlock");
static_assert(offsetof(Blizzard::Streaming::StorageBlock, m_partOffset) == 20, "StorageBlock");
static_assert(offsetof(Blizzard::Streaming::StorageBlock, m_size) == 28, "StorageBlock");
static_assert(sizeof(Blizzard::Streaming::PartFileHeader) == 52, "PartFileHeader");
static_assert(offsetof(Blizzard::Streaming::PartFileHeader, m_version) == 4, "PartFileHeader");
static_assert(offsetof(Blizzard::Streaming::PartFileHeader, m_size) == 40, "PartFileHeader");
static_assert(offsetof(Blizzard::Streaming::PartFileHeader, m_blockSize) == 48, "PartFileHeader");
static_assert(sizeof(Blizzard::Streaming::PartBlockRecord) == 20, "PartBlockRecord");
static_assert(offsetof(Blizzard::Streaming::PartBlockRecord, m_partOffset) == 12, "PartBlockRecord");
static_assert(sizeof(Blizzard::Streaming::DigestState) == 8, "DigestState");
static_assert(offsetof(Blizzard::Streaming::DigestState, m_priority) == 4, "DigestState");

static_assert(sizeof(ComSat::Network::Packet) == 1024, "ComSat Packet");
static_assert(offsetof(ComSat::Network::Packet, m_talker) == 4, "ComSat Packet");
static_assert(offsetof(ComSat::Network::Packet, m_networkId) == 5, "ComSat Packet");
static_assert(offsetof(ComSat::Network::Packet, m_data) == 7, "ComSat Packet");
static_assert(sizeof(ComSat::Network::Address) == 32, "ComSat Address");
static_assert(offsetof(ComSat::Network::Address, m_port) == 6, "ComSat Address");
static_assert(offsetof(ComSat::Network::Address, m_ip) == 8, "ComSat Address");
static_assert(sizeof(ComSat::Network::Endpoint) == 52, "ComSat Endpoint");
static_assert(offsetof(ComSat::Network::Endpoint, m_key) == 32, "ComSat Endpoint");
static_assert(offsetof(ComSat::Network::Endpoint, m_refCount) == 48, "ComSat Endpoint");

static_assert(sizeof(DestructibleModelDataRec) == 76, "DestructibleModelDataRec");
static_assert(DestructibleModelDataRec::s_rowSize == 76, "DestructibleModelDataRec rowSize de arquivo");
static_assert(offsetof(DestructibleModelDataRec, m_state3AmbientDoodadSet) == 52, "DestructibleModelDataRec");
static_assert(offsetof(DestructibleModelDataRec, m_healEffectSpeed) == 72, "DestructibleModelDataRec");
static_assert(AchievementRec::s_rowSize == 248 && AchievementRec::s_numColumns == 62, "AchievementRec arquivo");
static_assert(CharTitlesRec::s_rowSize == 148, "CharTitlesRec arquivo");

#if WOW_F0_X64
// --- x64 medido: tipos com ponteiro/handle divergem do comentario Win32 ----
static_assert(sizeof(WowConnection::IDBITS) == 24, "IDBITS x64");
static_assert(offsetof(WowConnection::IDBITS, m_bits) == 8, "IDBITS x64");
static_assert(sizeof(WowConnection) == 1008, "WowConnection x64");
static_assert(offsetof(WowConnection, m_refCount) == 0, "WowConnection x64");
static_assert(offsetof(WowConnection, m_sock) == 4, "WowConnection x64");
static_assert(offsetof(WowConnection, m_readBuffer) == 40, "WowConnection x64");
static_assert(offsetof(WowConnection, m_connectPort) == 148, "WowConnection x64");
static_assert(offsetof(WowConnection, m_peer) == 164, "WowConnection x64");
static_assert(sizeof(WowConnectionNet::WORKER) == 100, "WORKER x64 (pack 1)");
static_assert(offsetof(WowConnectionNet::WORKER, m_owner) == 0, "WORKER x64");
static_assert(offsetof(WowConnectionNet::WORKER, m_index) == 16, "WORKER x64");
static_assert(offsetof(WowConnectionNet::WORKER, m_quit) == 36, "WORKER x64");
static_assert(offsetof(WowConnectionNet::WORKER, m_lastTime) == 96, "WORKER x64");
static_assert(sizeof(WowConnectionNet) == 3392, "WowConnectionNet x64");
static_assert(offsetof(WowConnectionNet, m_numWorkers) == 20, "WowConnectionNet x64");
static_assert(offsetof(WowConnectionNet, m_workers) == 24, "WowConnectionNet x64");
static_assert(offsetof(WowConnectionNet, m_networkStarted) == 3385, "WowConnectionNet x64");
static_assert(sizeof(CPassenger) == 60, "CPassenger x64");
static_assert(offsetof(CPassenger, m_transportGuid) == 16, "CPassenger x64");
static_assert(offsetof(CPassenger, m_position) == 24, "CPassenger x64");
static_assert(offsetof(CPassenger, m_ownerGuid) == 48, "CPassenger x64");
static_assert(offsetof(CPassenger, m_passengerFlags) == 56, "CPassenger x64");
static_assert(sizeof(Blizzard::Streaming::LoadRange) == 32, "LoadRange x64");
static_assert(offsetof(Blizzard::Streaming::LoadRange, m_blockOffset) == 16, "LoadRange x64");
static_assert(offsetof(Blizzard::Streaming::LoadRange, m_state) == 28, "LoadRange x64");
static_assert(sizeof(Blizzard::Streaming::Completion) == 16, "Completion x64");
static_assert(offsetof(Blizzard::Streaming::Completion, m_result) == 8, "Completion x64");
static_assert(offsetof(Blizzard::Streaming::Completion, m_success) == 13, "Completion x64");
static_assert(sizeof(Blizzard::Streaming::ProgressSample) == 16, "ProgressSample x64");
static_assert(offsetof(Blizzard::Streaming::ProgressSample, m_time) == 8, "ProgressSample x64");
static_assert(sizeof(ComSat::Network::Session::LocalTalker) == 16, "LocalTalker x64");
static_assert(offsetof(ComSat::Network::Session::LocalTalker, m_networkId) == 8, "LocalTalker x64");
static_assert(sizeof(AchievementRec) == 72, "AchievementRec em memoria x64 (≠ rowSize de arquivo)");
static_assert(offsetof(AchievementRec, m_title) == 16, "AchievementRec x64");
static_assert(offsetof(AchievementRec, m_category) == 32, "AchievementRec x64");
static_assert(offsetof(AchievementRec, m_sharesCriteria) == 68, "AchievementRec x64");
static_assert(sizeof(CharTitlesRec) == 32, "CharTitlesRec em memoria x64");
static_assert(offsetof(CharTitlesRec, m_name) == 8, "CharTitlesRec x64");
static_assert(offsetof(CharTitlesRec, m_maskID) == 24, "CharTitlesRec x64");
#endif

// --- Tipos nao-standard-layout: sizeof sempre; offset via objeto real -------
template <typename T, typename M>
static size_t memberOffset(const T& obj, const M& member) {
    return static_cast<size_t>(reinterpret_cast<const char*>(&member) - reinterpret_cast<const char*>(&obj));
}

TEST(AbiBaselineTest, NonStandardLayoutRuntimeOffsets) {
#if WOW_F0_X64
    static_assert(sizeof(WowConnection::SENDNODE) == 56, "SENDNODE x64");
    static_assert(sizeof(CMoveSpline) == 600, "CMoveSpline x64");
    static_assert(sizeof(CDataStore) == 32, "CDataStore x64");

    uint8_t buffer[64] = {};
    WowConnection::SENDNODE node("abcd", 4, buffer, false);
    EXPECT_EQ(memberOffset(node, node.m_data), 16u);
    EXPECT_EQ(memberOffset(node, node.m_size), 24u);
    EXPECT_EQ(memberOffset(node, node.m_header), 36u);
    EXPECT_EQ(memberOffset(node, node.m_allocsize), 48u);

    CMoveSpline spline;
    EXPECT_EQ(memberOffset(spline, spline.m_face), 24u);
    EXPECT_EQ(memberOffset(spline, spline.m_flags), 40u);
    EXPECT_EQ(memberOffset(spline, spline.m_duration), 52u);
    EXPECT_EQ(memberOffset(spline, spline.m_finalDestination), 544u);

    CDataStore store;
    EXPECT_EQ(memberOffset(store, store.m_data), 8u);
    EXPECT_EQ(memberOffset(store, store.m_size), 24u);
    EXPECT_EQ(memberOffset(store, store.m_read), 28u);
#endif
    // CCombatClient deriva de CCombat com dado nas duas classes: 12/8 nas duas arquiteturas.
    CCombatClient combat;
    EXPECT_EQ(sizeof(CCombatClient), 12u);
    EXPECT_EQ(memberOffset(combat, combat.m_attackSent), 8u);
}

// --- Golden bytes (derivados dos layouts acima; nenhuma mudanca de producao)
TEST(AbiBaselineTest, GoldenTgaHeader) {
    TGAHeader h = {};
    h.m_bIDLength = 3;
    h.m_bColorMapType = 1;
    h.m_bImageType = TGA_TRUE_COLOR;
    h.m_wColorMapStartIndex = 0x0102;
    h.m_wColorMapEntries = 0x0304;
    h.m_bColorMapEntrySize = 24;
    h.m_wXOrigin = 5;
    h.m_wYOrigin = 6;
    h.m_wWidth = 640;
    h.m_wHeight = 480;
    h.m_bPixelDepth = 32;
    h.m_desc.m_bAlphaChannelBits = 8;
    h.m_desc.m_bTopBottomOrder = 1;
    const uint8_t golden[18] = { 3, 1, 2, 0x02, 0x01, 0x04, 0x03, 24, 5, 0, 6, 0, 0x80, 0x02, 0xE0, 0x01, 32, 0x28 };
    EXPECT_EQ(memcmp(&h, golden, sizeof(golden)), 0);
}

TEST(AbiBaselineTest, GoldenComSatPacket) {
    ComSat::Network::Packet p = {};
    p.m_signature = 0x11223344u;
    p.m_talker = 0xAB;
    p.m_networkId = 0xCDEF;
    p.m_data[0] = 0xDE; p.m_data[1] = 0xAD; p.m_data[2] = 0xBE; p.m_data[3] = 0xEF;
    const uint8_t golden[11] = { 0x44, 0x33, 0x22, 0x11, 0xAB, 0xEF, 0xCD, 0xDE, 0xAD, 0xBE, 0xEF };
    EXPECT_EQ(memcmp(&p, golden, sizeof(golden)), 0);
}

TEST(AbiBaselineTest, GoldenMpqHeaderAndBlockEntry) {
    System_SFile::MPQHEADER h = {};
    h.m_magic = 0x1A51504Du; // 'MPQ\x1A' em little-endian
    h.m_headerSize = 44;
    const uint8_t goldenMagic[6] = { 0x4D, 0x50, 0x51, 0x1A, 44, 0 };
    EXPECT_EQ(memcmp(&h, goldenMagic, sizeof(goldenMagic)), 0);

    System_SFile::BLOCKENTRY b = {};
    b.m_offset = 0x0102030405060708LL;
    const uint8_t goldenOffset[8] = { 8, 7, 6, 5, 4, 3, 2, 1 };
    EXPECT_EQ(memcmp(&b, goldenOffset, sizeof(goldenOffset)), 0);
}

TEST(AbiBaselineTest, GoldenRealmInfoAndStorageHeader) {
    REALM_INFO r = {};
    r.m_id = 7;
    r.m_realmName[0] = 'R';
    r.m_population = 1.5f;
    EXPECT_EQ(r.m_id, 7u);
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&r);
    EXPECT_EQ(bytes[0], 7u);
    EXPECT_EQ(bytes[6], static_cast<uint8_t>('R'));
    float pop = 0.0f;
    memcpy(&pop, bytes + offsetof(REALM_INFO, m_population), sizeof(pop));
    EXPECT_FLOAT_EQ(pop, 1.5f);

    Blizzard::Streaming::StorageHeader s = {};
    s.m_flags = 0x2A;
    s.m_size = 0x0102030405060708LL;
    const uint8_t* sb = reinterpret_cast<const uint8_t*>(&s);
    EXPECT_EQ(sb[offsetof(Blizzard::Streaming::StorageHeader, m_flags)], 0x2Au);
    EXPECT_EQ(sb[offsetof(Blizzard::Streaming::StorageHeader, m_size)], 0x08u);
    EXPECT_EQ(sb[offsetof(Blizzard::Streaming::StorageHeader, m_size) + 7], 0x01u);
}

TEST(AbiBaselineTest, GoldenCDataStoreBytes) {
    CDataStore store;
    store.Put(static_cast<uint8_t>(0x42));
    store.Put(0xCAFEBABEu);
    store.Put(static_cast<uint16_t>(0xBEEF));
    store.Finalize();

    void* data = nullptr;
    store.GetDataInSitu(data, 7);
    ASSERT_NE(data, nullptr);
    const uint8_t golden[7] = { 0x42, 0xBE, 0xBA, 0xFE, 0xCA, 0xEF, 0xBE };
    EXPECT_EQ(memcmp(data, golden, sizeof(golden)), 0);
}
