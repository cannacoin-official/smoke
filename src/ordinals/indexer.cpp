// Copyright (c) 2025 The Stone Developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "ordinals/indexer.h"
#include "util.h"

#include <algorithm>

namespace ordinals {

DefaultOrdinalIndexer::DefaultOrdinalIndexer()
    : nCurrentHeight(0)
{
}

bool DefaultOrdinalIndexer::Initialize()
{
    std::lock_guard<std::mutex> lock(cs_indexer);
    nCurrentHeight = 0;
    mapSatToOutpoint.clear();
    mapOutpointToSatRanges.clear();
    LogPrintf("Ordinals: Default indexer initialized\n");
    return true;
}

bool DefaultOrdinalIndexer::IndexBlock(uint32_t nHeight, const uint256& hashBlock,
                                       const std::vector<CTransaction>& vtx)
{
    std::lock_guard<std::mutex> lock(cs_indexer);

    if (vtx.empty()) return false;

    // Index coinbase/coinstake (first transaction mints new sats)
    IndexCoinbase(nHeight, vtx[0]);

    // Index all other transactions (transfers of existing sats)
    for (size_t i = 1; i < vtx.size(); i++) {
        IndexTransaction(vtx[i]);
    }

    nCurrentHeight = nHeight;
    return true;
}

bool DefaultOrdinalIndexer::DisconnectBlock(uint32_t nHeight, const uint256& hashBlock)
{
    std::lock_guard<std::mutex> lock(cs_indexer);

    // In a production implementation, this would revert the ordinal
    // assignments made in the disconnected block. For the scaffold,
    // we simply note the height regression.
    if (nCurrentHeight > 0) {
        nCurrentHeight--;
    }

    LogPrintf("Ordinals: Disconnected block at height %u\n", nHeight);
    return true;
}

bool DefaultOrdinalIndexer::GetOrdinalLocation(uint64_t nSatIndex, COutPoint& outpoint) const
{
    std::lock_guard<std::mutex> lock(cs_indexer);

    auto it = mapSatToOutpoint.find(nSatIndex);
    if (it == mapSatToOutpoint.end()) {
        return false;
    }
    outpoint = it->second;
    return true;
}

RarityTier DefaultOrdinalIndexer::GetRarity(uint64_t nSatIndex) const
{
    // Determine which block height this sat belongs to
    // For the scaffold, we use a simplified lookup
    return rarityEngine.ComputeRarity(nSatIndex, 0);
}

std::vector<Ordinal> DefaultOrdinalIndexer::GetOrdinalsForOutput(const COutPoint& outpoint) const
{
    std::lock_guard<std::mutex> lock(cs_indexer);
    std::vector<Ordinal> result;

    auto it = mapOutpointToSatRanges.find(outpoint);
    if (it == mapOutpointToSatRanges.end()) {
        return result;
    }

    for (const auto& range : it->second) {
        for (uint64_t i = range.first; i < range.second; i++) {
            Ordinal ord;
            ord.nSatIndex = i;
            ord.tier = rarityEngine.ComputeRarity(i, 0);
            result.push_back(ord);
        }
    }

    return result;
}

uint32_t DefaultOrdinalIndexer::GetIndexHeight() const
{
    std::lock_guard<std::mutex> lock(cs_indexer);
    return nCurrentHeight;
}

bool DefaultOrdinalIndexer::IsSynced() const
{
    // In production, compare with chainActive.Height()
    return true;
}

void DefaultOrdinalIndexer::IndexCoinbase(uint32_t nHeight, const CTransaction& tx)
{
    // Calculate the starting sat index for this block
    uint64_t startSat = rarityEngine.GetTotalSupplyAtHeight(nHeight > 0 ? nHeight - 1 : 0);
    uint64_t subsidy = rarityEngine.GetBlockSubsidy(nHeight);

    // Assign new sats to coinbase outputs using FIFO ordering
    uint64_t currentSat = startSat;
    for (size_t i = 0; i < tx.vout.size(); i++) {
        COutPoint outpoint(tx.GetHash(), i);
        uint64_t outputSats = tx.vout[i].nValue;
        uint64_t endSat = currentSat + outputSats;

        // Record the sat range for this output
        mapOutpointToSatRanges[outpoint].push_back(std::make_pair(currentSat, endSat));

        // Record individual sat locations (in production, use ranges only)
        // For the scaffold, we only track the first sat of each output
        mapSatToOutpoint[currentSat] = outpoint;

        currentSat = endSat;
        if (currentSat >= startSat + subsidy) break;
    }
}

void DefaultOrdinalIndexer::IndexTransaction(const CTransaction& tx)
{
    // Collect all sat ranges from inputs (FIFO order)
    std::vector<std::pair<uint64_t, uint64_t>> inputRanges;

    for (const auto& vin : tx.vin) {
        COutPoint prevOut = vin.prevout;
        auto it = mapOutpointToSatRanges.find(prevOut);
        if (it != mapOutpointToSatRanges.end()) {
            for (const auto& range : it->second) {
                inputRanges.push_back(range);
            }
            // Remove the spent output
            mapOutpointToSatRanges.erase(it);
        }
    }

    // Assign sat ranges to outputs in FIFO order
    size_t rangeIdx = 0;
    uint64_t rangeOffset = 0;

    for (size_t i = 0; i < tx.vout.size(); i++) {
        COutPoint outpoint(tx.GetHash(), i);
        uint64_t remaining = tx.vout[i].nValue;

        while (remaining > 0 && rangeIdx < inputRanges.size()) {
            uint64_t rangeStart = inputRanges[rangeIdx].first + rangeOffset;
            uint64_t rangeEnd = inputRanges[rangeIdx].second;
            uint64_t available = rangeEnd - rangeStart;

            if (available <= remaining) {
                // Consume entire remaining range
                mapOutpointToSatRanges[outpoint].push_back(
                    std::make_pair(rangeStart, rangeEnd));
                remaining -= available;
                rangeIdx++;
                rangeOffset = 0;
            } else {
                // Partial range consumption
                mapOutpointToSatRanges[outpoint].push_back(
                    std::make_pair(rangeStart, rangeStart + remaining));
                rangeOffset += remaining;
                remaining = 0;
            }
        }

        // Update sat-to-outpoint map for first sat of each output
        if (!mapOutpointToSatRanges[outpoint].empty()) {
            mapSatToOutpoint[mapOutpointToSatRanges[outpoint][0].first] = outpoint;
        }
    }
}

} // namespace ordinals
