// Copyright (c) 2025 The Stone Developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef STONE_ORDINALS_INSCRIPTION_H
#define STONE_ORDINALS_INSCRIPTION_H

#include "ordinals/ordinals.h"

#include <map>
#include <mutex>

namespace ordinals {

/**
 * Maximum inscription content size (400 KB).
 * This limit prevents excessive blockchain bloat while allowing
 * meaningful inscriptions (images, text, small files).
 */
static const size_t MAX_INSCRIPTION_SIZE = 400 * 1024;

/**
 * Allowed content types for inscriptions.
 * Extension point: add new content types here as needed.
 */
static const std::vector<std::string> ALLOWED_CONTENT_TYPES = {
    "text/plain",
    "text/html",
    "image/png",
    "image/jpeg",
    "image/gif",
    "image/webp",
    "image/svg+xml",
    "application/json",
    "application/octet-stream"
};

/**
 * Validates inscription content before storage.
 */
bool ValidateInscriptionContent(const std::string& contentType,
                                const std::vector<uint8_t>& content);

/**
 * Default inscription manager implementation.
 * Uses an in-memory store as a scaffold; production deployments
 * should use persistent storage.
 */
class DefaultInscriptionManager : public IInscriptionManager {
public:
    DefaultInscriptionManager();
    ~DefaultInscriptionManager() override = default;

    bool Initialize() override;
    bool StoreInscription(const Inscription& inscription) override;
    bool GetInscription(const uint256& hashTx, Inscription& inscription) const override;
    std::vector<Inscription> GetInscriptionsForOrdinal(uint64_t nSatIndex) const override;
    bool TransferInscription(const uint256& hashTx, const COutPoint& newOutpoint) override;
    uint64_t GetInscriptionCount() const override;

private:
    mutable std::mutex cs_inscriptions;

    /** Map from tx hash to inscription */
    std::map<uint256, Inscription> mapInscriptions;

    /** Map from sat index to list of inscription tx hashes */
    std::map<uint64_t, std::vector<uint256>> mapSatToInscriptions;

    /** Map from inscription tx hash to current outpoint (owner) */
    std::map<uint256, COutPoint> mapInscriptionOwner;
};

/**
 * Parse an inscription from transaction witness/script data.
 *
 * Inscriptions in Stone use a protocol envelope in the transaction's
 * scriptSig or witness data:
 *
 *   OP_FALSE OP_IF
 *     OP_PUSH "ord"
 *     OP_PUSH <content-type>
 *     OP_PUSH <content>
 *   OP_ENDIF
 *
 * Extension point: modify this parser to support additional
 * envelope formats or metadata fields.
 */
bool ParseInscriptionFromScript(const CScript& script, Inscription& inscription);

} // namespace ordinals

#endif // STONE_ORDINALS_INSCRIPTION_H
