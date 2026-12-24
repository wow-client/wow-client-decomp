#include <gtest/gtest.h>
#include <cstring>
#include "Engine/Source/Base/CDataStore.h"
#include "Engine/Source/Base/CDataAllocator.h"

// ============================================================================
// Testes reais para CDataStore - Armazenamento de dados serializavel.
// Substituem testes tautologicos que so validavam constantes do proprio teste.
// ============================================================================

TEST(CDataStoreTest, PutGetUInt8) {
    CDataStore store;
    store.Put(static_cast<uint8_t>(0xAB));
    store.Finalize();

    uint8_t value = 0;
    store.Get(value);

    EXPECT_EQ(value, 0xABu);
    EXPECT_TRUE(store.IsRead());
}

TEST(CDataStoreTest, PutGetUInt16) {
    CDataStore store;
    store.Put(static_cast<uint16_t>(0xBEEF));
    store.Finalize();

    uint16_t value = 0;
    store.Get(value);

    EXPECT_EQ(value, 0xBEEFu);
}

TEST(CDataStoreTest, PutGetUInt32) {
    CDataStore store;
    store.Put(0xDEADBEEFu);
    store.Finalize();

    uint32_t value = 0;
    store.Get(value);

    EXPECT_EQ(value, 0xDEADBEEFu);
}

TEST(CDataStoreTest, PutGetUInt64) {
    CDataStore store;
    store.Put(0x0123456789ABCDEFull);
    store.Finalize();

    uint64_t value = 0;
    store.Get(value);

    EXPECT_EQ(value, 0x0123456789ABCDEFull);
}

TEST(CDataStoreTest, PutGetFloat) {
    CDataStore store;
    store.Put(1.5f);
    store.Finalize();

    float value = 0.0f;
    store.Get(value);

    EXPECT_FLOAT_EQ(value, 1.5f);
}

TEST(CDataStoreTest, PutGetArray) {
    CDataStore store;
    const uint8_t input[4] = { 1, 2, 3, 4 };
    store.PutArray(input, sizeof(input));
    store.Finalize();

    uint8_t output[4] = {};
    store.GetArray(output, sizeof(output));

    EXPECT_EQ(memcmp(input, output, sizeof(input)), 0);
}

TEST(CDataStoreTest, PutGetString) {
    CDataStore store;
    store.PutString("hello");
    store.Finalize();

    char text[16] = {};
    store.GetString(text, sizeof(text));

    EXPECT_STREQ(text, "hello");
}

TEST(CDataStoreTest, GetDataInSitu) {
    CDataStore store;
    store.Put(static_cast<uint8_t>(7));
    store.Put(static_cast<uint8_t>(8));
    store.Finalize();

    void* data = nullptr;
    store.GetDataInSitu(data, 2);

    ASSERT_NE(data, nullptr);
    EXPECT_EQ(static_cast<uint8_t*>(data)[0], 7u);
    EXPECT_EQ(static_cast<uint8_t*>(data)[1], 8u);
}

TEST(CDataStoreTest, GetByteAndUInt32) {
    CDataStore store;
    store.Put(static_cast<uint8_t>(0x42));
    store.Put(0xCAFEBABEu);
    store.Finalize();

    EXPECT_EQ(store.GetByte(), 0x42u);
    EXPECT_EQ(store.GetUInt32(), 0xCAFEBABEu);
}

TEST(CDataStoreTest, SetOverwritesInPlace) {
    CDataStore store;
    store.Put(0x11111111u);
    store.Set(0, 0x22222222u);
    store.Finalize();

    uint32_t value = 0;
    store.Get(value);

    EXPECT_EQ(value, 0x22222222u);
}

TEST(CDataStoreTest, IsReadFalseBeforeConsuming) {
    CDataStore store;
    store.Put(static_cast<uint16_t>(1));
    store.Finalize();

    EXPECT_FALSE(store.IsRead());

    uint16_t value = 0;
    store.Get(value);

    EXPECT_TRUE(store.IsRead());
}

TEST(CDataStoreTest, ReadPastEndDoesNotAdvance) {
    CDataStore store;
    store.Put(static_cast<uint8_t>(1));
    store.Finalize();

    uint8_t first = 0;
    uint8_t second = 0;
    store.Get(first);
    store.Get(second);

    EXPECT_EQ(first, 1u);
    // Leitura alem do fim nao escreve no destino e invalida o ponteiro (m_read = m_size + 1).
    EXPECT_EQ(second, 0u);
    EXPECT_FALSE(store.IsRead());
}

TEST(CDataStoreTest, CacheBackedStoreGrowsToHeap) {
    CDataStoreCache<16> store;

    for (int i = 0; i < 64; i++) {
        store.Put(static_cast<uint8_t>(i));
    }

    store.Finalize();

    for (int i = 0; i < 64; i++) {
        EXPECT_EQ(store.GetByte(), static_cast<uint8_t>(i));
    }
}

// ============================================================================
// CDataAllocator - alocador em blocos (o tamanho do bloco e multiplicado em
// size_t; ver issue #146).
// ============================================================================

TEST(CDataAllocatorTest, GetDataServesWholeBlockAndRecyclesFreedSlot) {
    CDataAllocator allocator(16, 4);

    uint8_t* first = static_cast<uint8_t*>(allocator.GetData(1, __FILE__, __LINE__));
    ASSERT_NE(first, nullptr);
    for (size_t i = 0; i < 16; i++) {
        EXPECT_EQ(first[i], 0u) << "GetData(zero=1) deve zerar o slot";
    }
    memset(first, 0xAB, 16);

    uint8_t* second = static_cast<uint8_t*>(allocator.GetData(0, __FILE__, __LINE__));
    ASSERT_NE(second, nullptr);
    EXPECT_NE(first, second);

    // Devolve o primeiro slot e confirma que ele e reutilizado.
    allocator.PutData(first, __FILE__, __LINE__);
    void* reused = allocator.GetData(0, __FILE__, __LINE__);
    EXPECT_EQ(reused, static_cast<void*>(first));
}
