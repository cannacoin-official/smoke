// Copyright (c) 2025 The Stone Developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef STONE_ORDINALS_INDEXER_H
#define STONE_ORDINALS_INDEXER_H

#include "ordinals/ordinals.h"

#include <map>
#include <mutex>

namespace ordinals {

/**
 * Default ordinal indexer implementation using an in-memory map.
 *
 * This is a scaffold implementation demonstrating the indexer interface.
 * Production deployments should use LevelDB or similar persistent storage
 * by implementing IOrdinalIndexer with a database backend.
 *
 * The indexer tracks the assignment of ordinals (individual satoshis)
 * to UTXOs as they move through the transaction graph. It follows
 * first-in-first-out (FIFO) ordering within transactions.
 */
class DefaultOrdinalIndexer : public IOrdinalIndexer {
public:
    DefaultOrdinalIndexer();
    ~DefaultOrdinalIndexer() override = default;

    bool Initialize() override;
    bool IndexBlock(uint32_t nHeight, const uint256& hashBlock,
                   const std::vector<CTransaction>& vtx) override;
    bool DisconnectBlock(uint32_t nHeight, const uint256& hashBlock) override;
    bool GetOrdinalLocation(uint64_t nSatIndex, COutPoint& outpoint) const override;
    RarityTier GetRarity(uint64_t nSatIndex) const override;
    std::vector<Ordinal> GetOrdinalsForOutput(const COutPoint& outpoint) const override;
    uint32_t GetIndexHeight() const override;
    bool IsSynced() const override;

private:
    mutable std::mutex cs_indexer;

    /** Current indexed height */
    uint32_t nCurrentHeight;

    /** Map from sat index to current UTXO location */
    std::map<uint64_t, COutPoint> mapSatToOutpoint;

    /** Map from outpoint to list of sat ranges held */
    std::map<COutPoint, std::vector<std::pair<uint64_t, uint64_t>>> mapOutpointToSatRanges;

    /** Rarity engine for classification */
    RarityEngine rarityEngine;

    /** Track new sats minted in a coinbase/coinstake transaction */
    void IndexCoinbase(uint32_t nHeight, const CTransaction& tx);

    /** Track sat transfers through a regular transaction */
    void IndexTransaction(const CTransaction& tx);
};

} // namespace ordinals

#endif // STONE_ORDINALS_INDEXER_H
