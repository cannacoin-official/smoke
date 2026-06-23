// Copyright (c) 2025 The Stone Developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "ordinals/inscription.h"
#include "script/script.h"
#include "util.h"

#include <algorithm>

namespace ordinals {

bool ValidateInscriptionContent(const std::string& contentType,
                                const std::vector<uint8_t>& content)
{
    // Check content size
    if (content.empty() || content.size() > MAX_INSCRIPTION_SIZE) {
        return false;
    }

    // Validate content type is in allowed list
    bool validType = false;
    for (const auto& allowed : ALLOWED_CONTENT_TYPES) {
        if (contentType == allowed) {
            validType = true;
            break;
        }
    }

    if (!validType) {
        LogPrintf("Ordinals: Rejected inscription with content type: %s\n", contentType);
        return false;
    }

    return true;
}

// --- DefaultInscriptionManager implementation ---

DefaultInscriptionManager::DefaultInscriptionManager()
{
}

bool DefaultInscriptionManager::Initialize()
{
    std::lock_guard<std::mutex> lock(cs_inscriptions);
    mapInscriptions.clear();
    mapSatToInscriptions.clear();
    mapInscriptionOwner.clear();
    LogPrintf("Ordinals: Inscription manager initialized\n");
    return true;
}

bool DefaultInscriptionManager::StoreInscription(const Inscription& inscription)
{
    std::lock_guard<std::mutex> lock(cs_inscriptions);

    if (inscription.IsNull()) {
        return false;
    }

    if (!ValidateInscriptionContent(inscription.strContentType, inscription.vContent)) {
        return false;
    }

    // Store the inscription
    mapInscriptions[inscription.hashTx] = inscription;

    // Index by sat
    mapSatToInscriptions[inscription.nSatIndex].push_back(inscription.hashTx);

    LogPrintf("Ordinals: Stored inscription %s (type=%s, size=%u bytes, sat=%llu)\n",
              inscription.hashTx.ToString().substr(0, 8),
              inscription.strContentType,
              inscription.GetContentSize(),
              inscription.nSatIndex);

    return true;
}

bool DefaultInscriptionManager::GetInscription(const uint256& hashTx,
                                               Inscription& inscription) const
{
    std::lock_guard<std::mutex> lock(cs_inscriptions);

    auto it = mapInscriptions.find(hashTx);
    if (it == mapInscriptions.end()) {
        return false;
    }

    inscription = it->second;
    return true;
}

std::vector<Inscription> DefaultInscriptionManager::GetInscriptionsForOrdinal(
    uint64_t nSatIndex) const
{
    std::lock_guard<std::mutex> lock(cs_inscriptions);
    std::vector<Inscription> result;

    auto it = mapSatToInscriptions.find(nSatIndex);
    if (it == mapSatToInscriptions.end()) {
        return result;
    }

    for (const auto& txHash : it->second) {
        auto inscIt = mapInscriptions.find(txHash);
        if (inscIt != mapInscriptions.end()) {
            result.push_back(inscIt->second);
        }
    }

    return result;
}

bool DefaultInscriptionManager::TransferInscription(const uint256& hashTx,
                                                     const COutPoint& newOutpoint)
{
    std::lock_guard<std::mutex> lock(cs_inscriptions);

    auto it = mapInscriptions.find(hashTx);
    if (it == mapInscriptions.end()) {
        return false;
    }

    mapInscriptionOwner[hashTx] = newOutpoint;
    return true;
}

uint64_t DefaultInscriptionManager::GetInscriptionCount() const
{
    std::lock_guard<std::mutex> lock(cs_inscriptions);
    return mapInscriptions.size();
}

// --- Inscription parsing ---

bool ParseInscriptionFromScript(const CScript& script, Inscription& inscription)
{
    // Look for the ordinal envelope pattern:
    // OP_FALSE OP_IF OP_PUSH "ord" OP_PUSH <content-type> OP_PUSH <content> OP_ENDIF
    //
    // This is a scaffold parser. Production implementation should handle
    // multi-push content (for data > 520 bytes) and validate the envelope
    // more rigorously.

    CScript::const_iterator it = script.begin();
    opcodetype opcode;
    std::vector<uint8_t> data;

    // Scan for OP_FALSE OP_IF sequence
    bool foundEnvelope = false;
    while (it < script.end()) {
        if (!script.GetOp(it, opcode, data)) break;

        if (opcode == OP_FALSE) {
            // Check next opcode is OP_IF
            CScript::const_iterator next = it;
            opcodetype nextOp;
            std::vector<uint8_t> nextData;
            if (script.GetOp(next, nextOp, nextData) && nextOp == OP_IF) {
                it = next;
                foundEnvelope = true;
                break;
            }
        }
    }

    if (!foundEnvelope) return false;

    // Read the "ord" marker
    std::vector<uint8_t> marker;
    if (!script.GetOp(it, opcode, marker)) return false;
    if (std::string(marker.begin(), marker.end()) != "ord") return false;

    // Read content type
    std::vector<uint8_t> contentTypeData;
    if (!script.GetOp(it, opcode, contentTypeData)) return false;
    inscription.strContentType = std::string(contentTypeData.begin(), contentTypeData.end());

    // Read content (may be multiple pushes for large data)
    inscription.vContent.clear();
    while (it < script.end()) {
        std::vector<uint8_t> chunk;
        if (!script.GetOp(it, opcode, chunk)) break;
        if (opcode == OP_ENDIF) break;
        inscription.vContent.insert(inscription.vContent.end(), chunk.begin(), chunk.end());
    }

    return !inscription.vContent.empty();
}

} // namespace ordinals
