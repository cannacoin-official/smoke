// Copyright (c) 2025 The Stone Developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef STONE_ORDINALS_H
#define STONE_ORDINALS_H

#include "uint256.h"
#include "primitives/transaction.h"

#include <string>
#include <vector>
#include <cstdint>

/**
 * Ordinals system for Cannacoin Stone ($STONE)
 *
 * This module provides a native ordinals implementation for the Stone
 * UTXO model. It is isolated from core consensus and can be enabled/disabled
 * via feature flags in the configuration system.
 *
 * Architecture:
 * - OrdinalIndexer: Tracks sat-level ownership through the UTXO set
 * - InscriptionManager: Handles creation and transfer of inscriptions
 * - RarityEngine: Classifies ordinals into rarity tiers
 *
 * All ordinal features are gated behind the -enableordinals flag
 * (default: disabled).
 */

namespace ordinals {

/** Rarity tiers for Stone ordinals */
enum class RarityTier : uint8_t {
    COMMON = 0,       // Standard satoshis
    GENESIS = 1,      // From the genesis block
    UNCOMMON = 2,     // First sat of each block
    RARE = 3,         // First sat after difficulty adjustment
    LEGENDARY = 4     // First sat of each halving epoch
};

/** Convert rarity tier to human-readable string */
std::string RarityTierToString(RarityTier tier);

/** Parse rarity tier from string */
RarityTier RarityTierFromString(const std::string& str);

/**
 * Represents a single ordinal (identified satoshi) in the Stone chain.
 */
struct Ordinal {
    uint64_t nSatIndex;        // Absolute position in total supply
    uint256 hashBlock;         // Block where this sat was minted
    uint32_t nBlockHeight;     // Height of the minting block
    RarityTier tier;           // Computed rarity classification

    Ordinal() : nSatIndex(0), nBlockHeight(0), tier(RarityTier::COMMON) {}
    Ordinal(uint64_t idx, const uint256& block, uint32_t height, RarityTier r)
        : nSatIndex(idx), hashBlock(block), nBlockHeight(height), tier(r) {}

    bool IsNull() const { return nSatIndex == 0 && hashBlock.IsNull(); }
};

/**
 * Represents an inscription attached to an ordinal.
 */
struct Inscription {
    uint256 hashTx;            // Transaction containing the inscription
    uint64_t nSatIndex;        // The ordinal this inscription is bound to
    std::string strContentType; // MIME type of the content
    std::vector<uint8_t> vContent; // Raw inscription content
    uint32_t nBlockHeight;     // Block height when inscribed
    uint32_t nTimestamp;       // Timestamp of inscription

    Inscription() : nSatIndex(0), nBlockHeight(0), nTimestamp(0) {}

    bool IsNull() const { return hashTx.IsNull(); }
    size_t GetContentSize() const { return vContent.size(); }
};

/**
 * Interface for the Ordinal Indexer.
 * Tracks sat-level ownership through the UTXO set.
 *
 * Extension point: Implement this interface to provide custom indexing
 * strategies (e.g., LevelDB-backed, SQL-backed, etc.)
 */
class IOrdinalIndexer {
public:
    virtual ~IOrdinalIndexer() = default;

    /** Initialize the indexer with the current chain state */
    virtual bool Initialize() = 0;

    /** Index a new block's ordinal assignments */
    virtual bool IndexBlock(uint32_t nHeight, const uint256& hashBlock,
                           const std::vector<CTransaction>& vtx) = 0;

    /** Revert a block's ordinal assignments (for reorgs) */
    virtual bool DisconnectBlock(uint32_t nHeight, const uint256& hashBlock) = 0;

    /** Look up which output currently holds a given ordinal */
    virtual bool GetOrdinalLocation(uint64_t nSatIndex, COutPoint& outpoint) const = 0;

    /** Get the rarity tier for a given ordinal */
    virtual RarityTier GetRarity(uint64_t nSatIndex) const = 0;

    /** Get all ordinals held by a specific output */
    virtual std::vector<Ordinal> GetOrdinalsForOutput(const COutPoint& outpoint) const = 0;

    /** Get the current indexer height */
    virtual uint32_t GetIndexHeight() const = 0;

    /** Check if the indexer is fully synced */
    virtual bool IsSynced() const = 0;
};

/**
 * Interface for managing inscriptions.
 *
 * Extension point: Implement this interface to provide inscription
 * creation, storage, and retrieval functionality.
 */
class IInscriptionManager {
public:
    virtual ~IInscriptionManager() = default;

    /** Initialize the inscription manager */
    virtual bool Initialize() = 0;

    /** Store a new inscription */
    virtual bool StoreInscription(const Inscription& inscription) = 0;

    /** Retrieve an inscription by its transaction hash */
    virtual bool GetInscription(const uint256& hashTx, Inscription& inscription) const = 0;

    /** Get all inscriptions for a given ordinal */
    virtual std::vector<Inscription> GetInscriptionsForOrdinal(uint64_t nSatIndex) const = 0;

    /** Transfer an inscription to a new owner (follows UTXO transfer) */
    virtual bool TransferInscription(const uint256& hashTx, const COutPoint& newOutpoint) = 0;

    /** Get total inscription count */
    virtual uint64_t GetInscriptionCount() const = 0;
};

/**
 * Rarity classification engine.
 * Determines the rarity tier of an ordinal based on its position
 * in the supply and the chain's parameters.
 *
 * Extension point: Override ComputeRarity() to implement custom
 * rarity rules specific to Stone's emission schedule.
 */
class RarityEngine {
public:
    RarityEngine() = default;
    virtual ~RarityEngine() = default;

    /**
     * Compute the rarity tier for a given satoshi index.
     *
     * Classification rules:
     * - GENESIS: Satoshis from block 0
     * - UNCOMMON: First satoshi of each block
     * - RARE: First satoshi after a difficulty adjustment period
     * - LEGENDARY: First satoshi of each halving epoch
     * - COMMON: Everything else
     */
    virtual RarityTier ComputeRarity(uint64_t nSatIndex, uint32_t nBlockHeight) const;

    /** Get the subsidy (coins per block) at a given height */
    virtual uint64_t GetBlockSubsidy(uint32_t nHeight) const;

    /** Get the total supply minted up to a given height */
    virtual uint64_t GetTotalSupplyAtHeight(uint32_t nHeight) const;

    /** Check if a height represents a difficulty adjustment boundary */
    virtual bool IsDifficultyAdjustmentBoundary(uint32_t nHeight) const;

    /** Check if a height represents a halving epoch boundary */
    virtual bool IsHalvingBoundary(uint32_t nHeight) const;
};

/**
 * Feature flag management for ordinals.
 * All ordinal functionality is gated behind these flags.
 */
struct OrdinalConfig {
    bool fEnableOrdinals;       // Master switch (default: false)
    bool fEnableIndexer;        // Enable ordinal indexing
    bool fEnableInscriptions;   // Enable inscription creation/transfer
    bool fEnableRarityTracking; // Enable rarity classification
    std::string strIndexerBackend; // Indexer backend type (default: "leveldb")

    OrdinalConfig()
        : fEnableOrdinals(false)
        , fEnableIndexer(false)
        , fEnableInscriptions(false)
        , fEnableRarityTracking(false)
        , strIndexerBackend("leveldb") {}

    /** Load configuration from command-line args */
    void LoadFromArgs();

    /** Check if any ordinal feature is active */
    bool IsActive() const { return fEnableOrdinals; }
};

/** Global ordinal configuration (set during init) */
extern OrdinalConfig gOrdinalConfig;

} // namespace ordinals

#endif // STONE_ORDINALS_H
