# Ordinals Architecture — Cannacoin Stone ($STONE)

## Overview

The Stone Ordinals system provides a native framework for tracking individual satoshis (ordinals) through the UTXO graph, enabling inscriptions and rarity classification. The system is:

- **Modular**: Each component (indexer, inscriptions, rarity) is independent
- **Isolated from consensus**: Ordinal tracking is purely informational and does not affect block validation
- **Feature-gated**: All functionality is disabled by default and opt-in via configuration flags

## Architecture

```
┌─────────────────────────────────────────────────────────┐
│                   Stone Core Daemon                       │
├─────────────────────────────────────────────────────────┤
│                                                          │
│  ┌─────────────┐   ┌──────────────┐   ┌─────────────┐  │
│  │  Ordinal    │   │  Inscription │   │   Rarity    │  │
│  │  Indexer    │   │   Manager    │   │   Engine    │  │
│  │             │   │              │   │             │  │
│  │ IOrdinal-   │   │ IInscription-│   │ RarityEngine│  │
│  │ Indexer     │   │ Manager      │   │ (virtual)   │  │
│  └──────┬──────┘   └──────┬───────┘   └──────┬──────┘  │
│         │                  │                   │         │
│         └──────────────────┼───────────────────┘         │
│                            │                             │
│                    ┌───────▼────────┐                    │
│                    │  OrdinalConfig │                    │
│                    │  (Feature Flags)│                    │
│                    └────────────────┘                    │
│                                                          │
├─────────────────────────────────────────────────────────┤
│           Core Consensus (UNMODIFIED)                    │
└─────────────────────────────────────────────────────────┘
```

## Components

### 1. Ordinal Indexer (`IOrdinalIndexer`)

**Location:** `src/ordinals/indexer.h`, `src/ordinals/indexer.cpp`

Tracks the ownership of individual satoshis as they move through the UTXO graph. Uses First-In-First-Out (FIFO) ordering to assign sat ranges to transaction outputs.

**Interface:**
```cpp
class IOrdinalIndexer {
    bool Initialize();
    bool IndexBlock(height, hash, transactions);
    bool DisconnectBlock(height, hash);
    bool GetOrdinalLocation(satIndex, outpoint);
    RarityTier GetRarity(satIndex);
    vector<Ordinal> GetOrdinalsForOutput(outpoint);
    uint32_t GetIndexHeight();
    bool IsSynced();
};
```

**Extension Point:** Implement `IOrdinalIndexer` with a persistent backend (LevelDB, RocksDB, PostgreSQL) for production use. The default implementation (`DefaultOrdinalIndexer`) uses in-memory storage for development/testing.

### 2. Inscription Manager (`IInscriptionManager`)

**Location:** `src/ordinals/inscription.h`, `src/ordinals/inscription.cpp`

Handles the creation, storage, and transfer of inscriptions. Inscriptions are arbitrary data (up to 400 KB) bound to a specific ordinal.

**Inscription Envelope Format:**
```
OP_FALSE OP_IF
  OP_PUSH "ord"
  OP_PUSH <content-type>   (e.g., "image/png")
  OP_PUSH <content>        (raw bytes, may span multiple pushes)
OP_ENDIF
```

**Interface:**
```cpp
class IInscriptionManager {
    bool Initialize();
    bool StoreInscription(inscription);
    bool GetInscription(txHash, inscription);
    vector<Inscription> GetInscriptionsForOrdinal(satIndex);
    bool TransferInscription(txHash, newOutpoint);
    uint64_t GetInscriptionCount();
};
```

**Extension Point:** Implement `IInscriptionManager` for custom storage, content indexing, or inscription search functionality.

### 3. Rarity Engine (`RarityEngine`)

**Location:** `src/ordinals/ordinals.h`, `src/ordinals/ordinals.cpp`

Classifies ordinals into rarity tiers based on their position in the total supply and the block in which they were minted.

**Extension Point:** Override `ComputeRarity()` to implement custom classification rules. The base implementation uses Bitcoin-style rarity (adapted for Stone's emission schedule).

## Rarity Definitions

| Tier | Classification Rule | Approximate Frequency |
|------|--------------------|-----------------------|
| **GENESIS** | Satoshis from block 0 | Once (genesis block only) |
| **LEGENDARY** | First satoshi of each halving epoch | Every 210,000 blocks |
| **RARE** | First satoshi after a difficulty adjustment | Every 2,016 blocks |
| **UNCOMMON** | First satoshi of any block | Every block |
| **COMMON** | All other satoshis | Default |

### Rarity Hierarchy

```
LEGENDARY > RARE > UNCOMMON > GENESIS > COMMON
```

Note: Genesis satoshis are classified separately as they represent the chain's origin; they are not ranked in the standard rarity hierarchy.

## Tracking Logic

### Sat Assignment (FIFO)

When a transaction has multiple inputs and outputs, satoshis are assigned using strict First-In-First-Out ordering:

1. Collect all sat ranges from inputs in order (input 0 first, then input 1, etc.)
2. Assign sat ranges to outputs in order (output 0 first, then output 1, etc.)
3. Sats consumed by fees go to the miner/staker

### Coinbase/Coinstake Handling

New satoshis are minted in coinbase (PoW) or coinstake (PoS) transactions:
- The starting sat index = total supply minted in all previous blocks
- New sats are assigned to coinbase/coinstake outputs in FIFO order

### Reorg Handling

When a chain reorganization occurs:
- `DisconnectBlock()` reverts ordinal assignments for the disconnected block
- `IndexBlock()` re-applies assignments for the new chain tip
- Inscriptions follow their bound ordinal through the reorg

## Configuration

### Feature Flags

All ordinal features are disabled by default. Enable via `stone.conf` or command line:

```ini
# Master switch - must be enabled for any sub-feature to work
enableordinals=1

# Individual feature toggles
enableordinalindexer=1      # Track sat ownership
enableinscriptions=1        # Enable inscription creation/transfer
enableraritytracking=1      # Classify ordinals by rarity

# Backend configuration
ordinalindexerbackend=leveldb  # Storage backend (default: leveldb)
```

### Command Line

```bash
stoned -enableordinals=1 -enableordinalindexer=1 -enableraritytracking=1
```

## Extension Points Summary

| Component | Interface | Purpose |
|-----------|-----------|---------|
| Indexer Backend | `IOrdinalIndexer` | Custom storage for ordinal-to-UTXO mappings |
| Inscription Storage | `IInscriptionManager` | Custom inscription database/search |
| Rarity Rules | `RarityEngine::ComputeRarity()` | Custom rarity classification |
| Inscription Parser | `ParseInscriptionFromScript()` | Custom envelope format support |
| Content Validation | `ValidateInscriptionContent()` | Custom content type/size rules |

## File Layout

```
src/ordinals/
├── ordinals.h           # Core types, interfaces, and config
├── ordinals.cpp         # Core implementation and rarity engine
├── indexer.h            # IOrdinalIndexer interface + default impl
├── indexer.cpp          # Default indexer implementation
├── inscription.h        # IInscriptionManager interface + parser
└── inscription.cpp      # Default inscription manager implementation
```

## Future Work

1. **RPC Endpoints**: Add `getordinal`, `getinscription`, `listordinals` RPC commands
2. **Persistent Storage**: LevelDB-backed indexer for production deployments
3. **P2P Inscription Relay**: Relay inscription transactions to peers with ordinal awareness
4. **Wallet Integration**: Display ordinal ownership and rarity in the Qt wallet
5. **REST API**: Add ordinal query endpoints to the REST interface
