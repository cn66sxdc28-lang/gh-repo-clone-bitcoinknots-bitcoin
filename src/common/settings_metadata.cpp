// Copyright (c) 2025 The Bitcoin Knots developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <common/settings_metadata.h>
#include <kernel/mempool_options.h>
#include <policy/policy.h>
#include <tinyformat.h>
#include <util/moneystr.h>
#include <util/strencodings.h>
#include <validation.h>

namespace common {

std::map<std::string, SettingMetadata> GetAllSettingsMetadata() {
    std::map<std::string, SettingMetadata> metadata;

    // Wallet settings
    metadata["walletrbf"] = {
        "walletrbf",
        "Enable Replace-By-Fee for wallet transactions",
        "wallet",
        "bool",
        false,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["spendzeroconfchange"] = {
        "spendzeroconfchange",
        "Allow spending unconfirmed change outputs",
        "wallet",
        "bool",
        false,
        UniValue(true),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["mintxfee"] = {
        "mintxfee",
        "Minimum fee rate in satoshi per kilobyte for wallet transactions",
        "wallet",
        "amount",
        false,
        UniValue("0.00001"),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 0);
            c.pushKV("max", "1.0");
            return c;
        }(),
        false,
        false
    };

    metadata["walletbroadcast"] = {
        "walletbroadcast",
        "Automatically broadcast new transactions to the network",
        "wallet",
        "bool",
        false,
        UniValue(true),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["avoidpartialspends"] = {
        "avoidpartialspends",
        "Group inputs from the same address together to avoid partial spends",
        "wallet",
        "bool",
        false,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    // Mempool settings
    metadata["mempoolreplacement"] = {
        "mempoolreplacement",
        "Transaction replacement policy (never, fee, optin, full)",
        "mempool",
        "string",
        false,
        UniValue("fee,optin"),
        []{
            UniValue c(UniValue::VOBJ);
            UniValue allowed(UniValue::VARR);
            allowed.push_back("never");
            allowed.push_back("fee");
            allowed.push_back("optin");
            allowed.push_back("fee,optin");
            allowed.push_back("full");
            c.pushKV("enum", allowed);
            return c;
        }(),
        false,
        false
    };

    metadata["maxmempool"] = {
        "maxmempool",
        "Maximum mempool size in MB",
        "mempool",
        "int",
        false,
        UniValue(DEFAULT_MAX_MEMPOOL_SIZE_MB),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1);
            c.pushKV("max", 10000);
            return c;
        }(),
        false,
        false
    };

    metadata["mempoolexpiry"] = {
        "mempoolexpiry",
        "Time in hours after which transactions expire from mempool",
        "mempool",
        "int",
        false,
        UniValue(DEFAULT_MEMPOOL_EXPIRY_HOURS),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1);
            c.pushKV("max", 999999);
            return c;
        }(),
        false,
        false
    };

    metadata["mempooltruc"] = {
        "mempooltruc",
        "Accept v3 transactions with topologically restricted until confirmation",
        "mempool",
        "bool",
        false,
        UniValue(true),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["maxorphantx"] = {
        "maxorphantx",
        "Maximum number of orphan transactions to keep in memory",
        "mempool",
        "int",
        false,
        UniValue(DEFAULT_MAX_ORPHAN_TRANSACTIONS),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 0);
            c.pushKV("max", 1000);
            return c;
        }(),
        false,
        false
    };

    // Policy settings (critical for issue #130)
    metadata["rejectunknownscripts"] = {
        "rejectunknownscripts",
        "Reject transactions with unknown script versions",
        "script",
        "bool",
        false,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["rejectparasites"] = {
        "rejectparasites",
        "Reject transactions that appear to be parasitic spam",
        "script",
        "bool",
        false,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["rejecttokens"] = {
        "rejecttokens",
        "Reject transactions creating or transferring tokens",
        "script",
        "bool",
        false,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["rejectspkreuse"] = {
        "rejectspkreuse",
        "Reject transactions that reuse addresses",
        "script",
        "bool",
        false,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["rejectbarepubkey"] = {
        "rejectbarepubkey",
        "Reject bare public key outputs",
        "script",
        "bool",
        false,
        UniValue(true),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["rejectbaremultisig"] = {
        "rejectbaremultisig",
        "Reject bare multisig outputs",
        "script",
        "bool",
        false,
        UniValue(true),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["maxscriptsize"] = {
        "maxscriptsize",
        "Maximum script size in bytes",
        "script",
        "int",
        false,
        UniValue(1650),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 0);
            c.pushKV("max", 10000);
            return c;
        }(),
        false,
        false
    };

    // Relay settings
    metadata["limitancestorcount"] = {
        "limitancestorcount",
        "Maximum number of unconfirmed ancestors",
        "transaction",
        "int",
        false,
        UniValue(DEFAULT_ANCESTOR_LIMIT),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1);
            c.pushKV("max", 1000);
            return c;
        }(),
        false,
        false
    };

    metadata["limitancestorsize"] = {
        "limitancestorsize",
        "Maximum kilobytes of unconfirmed ancestors",
        "transaction",
        "int",
        false,
        UniValue(DEFAULT_ANCESTOR_SIZE_LIMIT_KVB),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1);
            c.pushKV("max", 10000);
            return c;
        }(),
        false,
        false
    };

    metadata["limitdescendantcount"] = {
        "limitdescendantcount",
        "Maximum number of unconfirmed descendants",
        "transaction",
        "int",
        false,
        UniValue(DEFAULT_DESCENDANT_LIMIT),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1);
            c.pushKV("max", 1000);
            return c;
        }(),
        false,
        false
    };

    metadata["limitdescendantsize"] = {
        "limitdescendantsize",
        "Maximum kilobytes of unconfirmed descendants",
        "transaction",
        "int",
        false,
        UniValue(DEFAULT_DESCENDANT_SIZE_LIMIT_KVB),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1);
            c.pushKV("max", 10000);
            return c;
        }(),
        false,
        false
    };

    metadata["bytespersigop"] = {
        "bytespersigop",
        "Equivalent bytes per sigop in transactions for relay and mining",
        "transaction",
        "int",
        false,
        UniValue(DEFAULT_BYTES_PER_SIGOP),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1);
            c.pushKV("max", 10000);
            return c;
        }(),
        false,
        false
    };

    metadata["bytespersigopstrict"] = {
        "bytespersigopstrict",
        "Equivalent bytes per sigop in transactions for mining (strict version)",
        "transaction",
        "int",
        false,
        UniValue(DEFAULT_BYTES_PER_SIGOP),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1);
            c.pushKV("max", 10000);
            return c;
        }(),
        false,
        false
    };

    metadata["incrementalrelayfee"] = {
        "incrementalrelayfee",
        "Fee rate increment for mempool limiting and replacement in BTC/kB",
        "relay",
        "amount",
        false,
        UniValue("0.00001"),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", "0");
            c.pushKV("max", "1.0");
            return c;
        }(),
        false,
        false
    };

    metadata["minrelaytxfee"] = {
        "minrelaytxfee",
        "Minimum fee rate in BTC/kB for transaction relay",
        "relay",
        "amount",
        false,
        UniValue("0.00001"),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", "0");
            c.pushKV("max", "1.0");
            return c;
        }(),
        false,
        false
    };

    // Data carrier settings
    metadata["datacarriercost"] = {
        "datacarriercost",
        "Equivalent bytes cost per actual data byte in data carrier outputs",
        "data_carrier",
        "string",
        false,
        UniValue("1.0"),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", "0.0");
            c.pushKV("max", "1000.0");
            return c;
        }(),
        false,
        false
    };

    metadata["datacarriersize"] = {
        "datacarriersize",
        "Maximum size of data in data carrier transactions",
        "data_carrier",
        "int",
        false,
        UniValue(MAX_OP_RETURN_RELAY),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 0);
            c.pushKV("max", MAX_OP_RETURN_RELAY);
            return c;
        }(),
        false,
        false
    };

    metadata["rejectnonstddatacarrier"] = {
        "rejectnonstddatacarrier",
        "Reject non-standard data carrier transactions",
        "data_carrier",
        "bool",
        false,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    // Dust settings
    metadata["dustrelayfee"] = {
        "dustrelayfee",
        "Fee rate used to define dust outputs in BTC/kB",
        "dust",
        "amount",
        false,
        UniValue("0.00003"),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", "0");
            c.pushKV("max", "1.0");
            return c;
        }(),
        false,
        false
    };

    metadata["dustdynamic"] = {
        "dustdynamic",
        "Use dynamic dust threshold based on fee rates",
        "dust",
        "string",
        false,
        UniValue("1"),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    // Block creation settings
    metadata["blockmaxweight"] = {
        "blockmaxweight",
        "Maximum block weight for mining",
        "block_creation",
        "int",
        true,
        UniValue((int)DEFAULT_BLOCK_MAX_WEIGHT),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1000);
            c.pushKV("max", MAX_BLOCK_WEIGHT);
            return c;
        }(),
        false,
        false
    };

    metadata["blockmaxsize"] = {
        "blockmaxsize",
        "Maximum block size for mining",
        "block_creation",
        "int",
        true,
        UniValue((int)DEFAULT_BLOCK_MAX_SIZE),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1000);
            c.pushKV("max", MAX_BLOCK_SERIALIZED_SIZE);
            return c;
        }(),
        false,
        false
    };

    metadata["blockmintxfee"] = {
        "blockmintxfee",
        "Minimum fee rate in BTC/kB for transactions in created blocks",
        "block_creation",
        "amount",
        false,
        UniValue("0"),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", "0");
            c.pushKV("max", "1.0");
            return c;
        }(),
        false,
        false
    };

    metadata["blockprioritysize"] = {
        "blockprioritysize",
        "Size in bytes reserved for high priority transactions",
        "block_creation",
        "int",
        false,
        UniValue(0),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 0);
            c.pushKV("max", MAX_BLOCK_SERIALIZED_SIZE);
            return c;
        }(),
        false,
        false
    };

    // Network settings
    metadata["listen"] = {
        "listen",
        "Accept connections from outside",
        "network",
        "bool",
        true,
        UniValue(true),
        UniValue(UniValue::VNULL),
        false,
        true
    };

    metadata["server"] = {
        "server",
        "Accept JSON-RPC commands",
        "network",
        "bool",
        true,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["port"] = {
        "port",
        "Listen for connections on this port",
        "network",
        "int",
        true,
        UniValue(8333),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 1);
            c.pushKV("max", 65535);
            return c;
        }(),
        false,
        true
    };

    metadata["maxconnections"] = {
        "maxconnections",
        "Maximum number of peer connections",
        "network",
        "int",
        true,
        UniValue(DEFAULT_MAX_PEER_CONNECTIONS),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 0);
            c.pushKV("max", 10000);
            return c;
        }(),
        false,
        true
    };

    metadata["maxuploadtarget"] = {
        "maxuploadtarget",
        "Maximum upload target in MB per day (0 = no limit)",
        "network",
        "int",
        false,
        UniValue(0),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 0);
            c.pushKV("max", 1000000);
            return c;
        }(),
        false,
        true
    };

    // Mining settings
    metadata["corepolicy"] = {
        "corepolicy",
        "Core policy script for advanced transaction selection",
        "mining",
        "string",
        false,
        UniValue(""),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    // Prune settings
    metadata["prune"] = {
        "prune",
        "Prune block storage to this many MB (0 = disable pruning)",
        "prune",
        "int",
        true,
        UniValue(0),
        []{
            UniValue c(UniValue::VOBJ);
            c.pushKV("min", 0);
            c.pushKV("max", 1000000);
            return c;
        }(),
        false,
        false
    };

    metadata["txindex"] = {
        "txindex",
        "Maintain a full transaction index",
        "prune",
        "bool",
        true,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["blockfilterindex"] = {
        "blockfilterindex",
        "Maintain a block filter index",
        "prune",
        "bool",
        true,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    metadata["coinstatsindex"] = {
        "coinstatsindex",
        "Maintain a coin statistics index",
        "prune",
        "bool",
        true,
        UniValue(false),
        UniValue(UniValue::VNULL),
        false,
        false
    };

    return metadata;
}

SettingMetadata GetSettingMetadataStruct(const std::string& setting_name) {
    auto all_metadata = GetAllSettingsMetadata();
    auto it = all_metadata.find(setting_name);
    if (it != all_metadata.end()) {
        return it->second;
    }
    // Return empty metadata for unknown setting
    return SettingMetadata{setting_name, "", "", "", false, UniValue(UniValue::VNULL), UniValue(UniValue::VNULL), false, false};
}

bool ValidateSettingValue(const std::string& setting_name, const UniValue& value, std::string& error) {
    auto metadata = GetSettingMetadataStruct(setting_name);

    if (metadata.description.empty()) {
        error = "Unknown setting: " + setting_name;
        return false;
    }

    // Type validation
    if (metadata.type == "bool") {
        if (!value.isBool() && !value.isNum() && !value.isStr()) {
            error = "Setting " + setting_name + " must be a boolean";
            return false;
        }
        if (value.isStr()) {
            std::string str_val = value.get_str();
            if (str_val != "true" && str_val != "false" && str_val != "0" && str_val != "1") {
                error = "Invalid boolean value for " + setting_name;
                return false;
            }
        }
    } else if (metadata.type == "int") {
        if (!value.isNum() && !value.isStr()) {
            error = "Setting " + setting_name + " must be an integer";
            return false;
        }

        // Check constraints
        if (!metadata.constraints.isNull()) {
            int64_t int_val;
            if (value.isNum()) {
                int_val = value.getInt<int64_t>();
            } else {
                if (!ParseInt64(value.get_str(), &int_val)) {
                    error = "Invalid integer value for " + setting_name;
                    return false;
                }
            }

            if (metadata.constraints.exists("min")) {
                int64_t min_val = metadata.constraints["min"].getInt<int64_t>();
                if (int_val < min_val) {
                    error = strprintf("%s must be at least %d", setting_name, min_val);
                    return false;
                }
            }
            if (metadata.constraints.exists("max")) {
                int64_t max_val = metadata.constraints["max"].getInt<int64_t>();
                if (int_val > max_val) {
                    error = strprintf("%s must be at most %d", setting_name, max_val);
                    return false;
                }
            }
        }
    } else if (metadata.type == "string") {
        if (!value.isStr()) {
            error = "Setting " + setting_name + " must be a string";
            return false;
        }

        // Check enum constraints
        if (!metadata.constraints.isNull() && metadata.constraints.exists("enum")) {
            std::string str_val = value.get_str();
            bool found = false;
            for (const auto& allowed : metadata.constraints["enum"].getValues()) {
                if (allowed.get_str() == str_val) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                error = "Invalid value for " + setting_name + ". Allowed values: ";
                bool first = true;
                for (const auto& allowed : metadata.constraints["enum"].getValues()) {
                    if (!first) error += ", ";
                    error += allowed.get_str();
                    first = false;
                }
                return false;
            }
        }
    } else if (metadata.type == "amount") {
        if (!value.isStr() && !value.isNum()) {
            error = "Setting " + setting_name + " must be a valid amount";
            return false;
        }

        // Validate amount format
        CAmount amount;
        std::string str_val = value.isStr() ? value.get_str() : value.getValStr();
        if (!ParseMoney(str_val, amount)) {
            error = "Invalid amount format for " + setting_name;
            return false;
        }

        // Check constraints
        if (!metadata.constraints.isNull()) {
            if (metadata.constraints.exists("min")) {
                CAmount min_amount;
                ParseMoney(metadata.constraints["min"].get_str(), min_amount);
                if (amount < min_amount) {
                    error = strprintf("%s must be at least %s", setting_name, metadata.constraints["min"].get_str());
                    return false;
                }
            }
            if (metadata.constraints.exists("max")) {
                CAmount max_amount;
                ParseMoney(metadata.constraints["max"].get_str(), max_amount);
                if (amount > max_amount) {
                    error = strprintf("%s must be at most %s", setting_name, metadata.constraints["max"].get_str());
                    return false;
                }
            }
        }
    }

    return true;
}

std::vector<std::string> GetSettingsInCategory(const std::string& category) {
    std::vector<std::string> settings;
    auto all_metadata = GetAllSettingsMetadata();

    for (const auto& [name, metadata] : all_metadata) {
        if (metadata.category == category) {
            settings.push_back(name);
        }
    }

    return settings;
}

bool IsValidSetting(const std::string& setting_name) {
    auto metadata = GetSettingMetadataStruct(setting_name);
    return !metadata.description.empty();
}

} // namespace common