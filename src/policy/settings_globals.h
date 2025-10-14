// Copyright (c) 2025 The Bitcoin Knots developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_POLICY_SETTINGS_GLOBALS_H
#define BITCOIN_POLICY_SETTINGS_GLOBALS_H

#include <atomic>

// Global policy flags for runtime configuration
extern std::atomic<bool> g_reject_unknown_scripts;
extern std::atomic<bool> g_reject_parasites;
extern std::atomic<bool> g_reject_tokens;
extern std::atomic<bool> g_reject_spkreuse;
extern std::atomic<bool> g_reject_bare_pubkey;
extern std::atomic<bool> g_reject_bare_multisig;

// Data carrier settings
extern std::atomic<unsigned> g_max_datacarrier_bytes;
extern std::atomic<double> g_datacarrier_cost;

// SigOp settings
extern std::atomic<unsigned> nBytesPerSigOp;

#endif // BITCOIN_POLICY_SETTINGS_GLOBALS_H