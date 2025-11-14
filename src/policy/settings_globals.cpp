// Copyright (c) 2025 The Bitcoin Knots developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <policy/settings_globals.h>
#include <policy/policy.h>

// Initialize global policy flags with defaults
std::atomic<bool> g_reject_unknown_scripts{false};
std::atomic<bool> g_reject_parasites{false};
std::atomic<bool> g_reject_tokens{false};
std::atomic<bool> g_reject_spkreuse{false};
std::atomic<bool> g_reject_bare_pubkey{true};
std::atomic<bool> g_reject_bare_multisig{true};

// Data carrier settings
std::atomic<unsigned> g_max_datacarrier_bytes{MAX_OP_RETURN_RELAY};
std::atomic<double> g_datacarrier_cost{1.0};

// SigOp settings
std::atomic<unsigned> nBytesPerSigOp{DEFAULT_BYTES_PER_SIGOP};