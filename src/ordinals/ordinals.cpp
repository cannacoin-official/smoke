// Copyright (c) 2025 The Stone Developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "ordinals/ordinals.h"
#include "util.h"

namespace ordinals {

// Global configuration instance
OrdinalConfig gOrdinalConfig;

std::string RarityTierToString(RarityTier tier)
{
    switch (tier) {
    case RarityTier::COMMON:    return "common";
    case RarityTier::GENESIS:   return "genesis";
    case RarityTier::UNCOMMON:  return "uncommon";
    case RarityTier::RARE:      return "rare";
    case RarityTier::LEGENDARY: return "legendary";
    default:                    return "unknown";
    }
}

RarityTier RarityTierFromString(const std::string& str)
{
    if (str == "genesis")   return RarityTier::GENESIS;
    if (str == "uncommon")  return RarityTier::UNCOMMON;
    if (str == "rare")      return RarityTier::RARE;
    if (str == "legendary") return RarityTier::LEGENDARY;
    return RarityTier::COMMON;
}

// --- RarityEngine implementation ---

static const uint32_t DIFFICULTY_ADJUSTMENT_INTERVAL = 2016;
static const uint32_t HALVING_INTERVAL = 210000;
static const uint64_t INITIAL_SUBSIDY = 50 * 100000000ULL; // 50 coins in satoshis

RarityTier RarityEngine::ComputeRarity(uint64_t nSatIndex, uint32_t nBlockHeight) const
{
    // Genesis block satoshis
    if (nBlockHeight == 0) {
        return RarityTier::GENESIS;
    }

    // First satoshi of a halving epoch
    if (IsHalvingBoundary(nBlockHeight)) {
        uint64_t blockStart = GetTotalSupplyAtHeight(nBlockHeight - 1);
        if (nSatIndex == blockStart) {
            return RarityTier::LEGENDARY;
        }
    }

    // First satoshi after difficulty adjustment
    if (IsDifficultyAdjustmentBoundary(nBlockHeight)) {
        uint64_t blockStart = GetTotalSupplyAtHeight(nBlockHeight - 1);
        if (nSatIndex == blockStart) {
            return RarityTier::RARE;
        }
    }

    // First satoshi of any block (uncommon)
    uint64_t blockStart = (nBlockHeight > 0) ? GetTotalSupplyAtHeight(nBlockHeight - 1) : 0;
    if (nSatIndex == blockStart) {
        return RarityTier::UNCOMMON;
    }

    return RarityTier::COMMON;
}

uint64_t RarityEngine::GetBlockSubsidy(uint32_t nHeight) const
{
    uint32_t halvings = nHeight / HALVING_INTERVAL;
    if (halvings >= 64) return 0;
    return INITIAL_SUBSIDY >> halvings;
}

uint64_t RarityEngine::GetTotalSupplyAtHeight(uint32_t nHeight) const
{
    uint64_t total = 0;
    uint32_t currentHeight = 0;

    while (currentHeight <= nHeight) {
        uint32_t halvings = currentHeight / HALVING_INTERVAL;
        uint32_t nextBoundary = (halvings + 1) * HALVING_INTERVAL;
        uint32_t blocksInEra = std::min(nextBoundary, nHeight + 1) - currentHeight;
        uint64_t subsidy = GetBlockSubsidy(currentHeight);
        total += subsidy * blocksInEra;
        currentHeight += blocksInEra;
    }

    return total;
}

bool RarityEngine::IsDifficultyAdjustmentBoundary(uint32_t nHeight) const
{
    return (nHeight % DIFFICULTY_ADJUSTMENT_INTERVAL == 0) && (nHeight > 0);
}

bool RarityEngine::IsHalvingBoundary(uint32_t nHeight) const
{
    return (nHeight % HALVING_INTERVAL == 0) && (nHeight > 0);
}

// --- OrdinalConfig implementation ---

void OrdinalConfig::LoadFromArgs()
{
    fEnableOrdinals = GetBoolArg("-enableordinals", false);
    fEnableIndexer = GetBoolArg("-enableordinalindexer", false);
    fEnableInscriptions = GetBoolArg("-enableinscriptions", false);
    fEnableRarityTracking = GetBoolArg("-enableraritytracking", false);
    strIndexerBackend = GetArg("-ordinalindexerbackend", "leveldb");

    // If master switch is off, disable all sub-features
    if (!fEnableOrdinals) {
        fEnableIndexer = false;
        fEnableInscriptions = false;
        fEnableRarityTracking = false;
    }

    if (fEnableOrdinals) {
        LogPrintf("Ordinals: system enabled (indexer=%s, inscriptions=%s, rarity=%s, backend=%s)\n",
                  fEnableIndexer ? "on" : "off",
                  fEnableInscriptions ? "on" : "off",
                  fEnableRarityTracking ? "on" : "off",
                  strIndexerBackend);
    }
}

} // namespace ordinals
