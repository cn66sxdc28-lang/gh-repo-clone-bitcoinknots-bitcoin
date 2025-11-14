// Copyright (c) 2025 The Bitcoin Knots developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <node/settings_manager.h>
#include <node/context.h>
#include <common/args.h>
#include <common/settings_metadata.h>
#include <interfaces/settings_notifications.h>
#include <kernel/mempool_options.h>
#include <net.h>
#include <net_processing.h>
#include <node/interface_ui.h>
#include <policy/policy.h>
#include <policy/settings.h>
#include <policy/settings_globals.h>
#include <sync.h>
#include <tinyformat.h>
#include <util/fs.h>
#include <util/moneystr.h>
#include <util/strencodings.h>
#include <util/time.h>
#include <validation.h>

#include <fstream>
#include <mutex>

namespace node {

class SettingsManager::Impl {
public:
    NodeContext& m_node;
    mutable RecursiveMutex m_settings_mutex;
    std::map<std::string, std::function<bool(const UniValue&)>> m_runtime_handlers;

    explicit Impl(NodeContext& node) : m_node(node) {
        RegisterDefaultHandlers();
    }

    void RegisterDefaultHandlers() {
        // Wallet settings
        m_runtime_handlers["walletrbf"] = [this](const UniValue& value) {
            return ApplyWalletRBF(value.get_bool());
        };

        m_runtime_handlers["spendzeroconfchange"] = [this](const UniValue& value) {
            return ApplySpendZeroConfChange(value.get_bool());
        };

        // Mempool settings
        m_runtime_handlers["maxmempool"] = [this](const UniValue& value) {
            return ApplyMaxMempool(value.getInt<int>());
        };

        m_runtime_handlers["mempoolreplacement"] = [this](const UniValue& value) {
            return ApplyMempoolReplacement(value.get_str());
        };

        m_runtime_handlers["mempoolexpiry"] = [this](const UniValue& value) {
            return ApplyMempoolExpiry(value.getInt<int>());
        };

        // Policy settings
        m_runtime_handlers["rejectunknownscripts"] = [this](const UniValue& value) {
            return ApplyRejectPolicy("rejectunknownscripts", value.get_bool());
        };

        m_runtime_handlers["rejectparasites"] = [this](const UniValue& value) {
            return ApplyRejectPolicy("rejectparasites", value.get_bool());
        };

        m_runtime_handlers["rejecttokens"] = [this](const UniValue& value) {
            return ApplyRejectPolicy("rejecttokens", value.get_bool());
        };

        m_runtime_handlers["rejectspkreuse"] = [this](const UniValue& value) {
            return ApplyRejectPolicy("rejectspkreuse", value.get_bool());
        };

        m_runtime_handlers["rejectbarepubkey"] = [this](const UniValue& value) {
            return ApplyRejectPolicy("rejectbarepubkey", value.get_bool());
        };

        m_runtime_handlers["rejectbaremultisig"] = [this](const UniValue& value) {
            return ApplyRejectPolicy("rejectbaremultisig", value.get_bool());
        };

        // Relay settings
        m_runtime_handlers["minrelaytxfee"] = [this](const UniValue& value) {
            return ApplyMinRelayTxFee(value.get_str());
        };

        m_runtime_handlers["incrementalrelayfee"] = [this](const UniValue& value) {
            return ApplyIncrementalRelayFee(value.get_str());
        };

        m_runtime_handlers["bytespersigop"] = [this](const UniValue& value) {
            return ApplyBytesPerSigOp(value.getInt<int>());
        };

        // Data carrier settings
        m_runtime_handlers["datacarriersize"] = [this](const UniValue& value) {
            return ApplyDataCarrierSize(value.getInt<int>());
        };

        m_runtime_handlers["datacarriercost"] = [this](const UniValue& value) {
            return ApplyDataCarrierCost(value.get_str());
        };

        // Dust settings
        m_runtime_handlers["dustrelayfee"] = [this](const UniValue& value) {
            return ApplyDustRelayFee(value.get_str());
        };
    }

    bool ApplyWalletRBF(bool enable) {
        LOCK(m_settings_mutex);
        gArgs.ForceSetArg("-walletrbf", enable ? "1" : "0");
        // Notify wallet of RBF change
        uiInterface.NotifySettingChanged("walletrbf", UniValue(enable));
        return true;
    }

    bool ApplySpendZeroConfChange(bool enable) {
        LOCK(m_settings_mutex);
        gArgs.ForceSetArg("-spendzeroconfchange", enable ? "1" : "0");
        uiInterface.NotifySettingChanged("spendzeroconfchange", UniValue(enable));
        return true;
    }

    bool ApplyMaxMempool(int size_mb) {
        LOCK(m_settings_mutex);
        if (m_node.mempool) {
            // Update mempool size limit
            m_node.mempool->m_opts.max_size_bytes = size_mb * 1000000;
            gArgs.ForceSetArg("-maxmempool", strprintf("%d", size_mb));
            uiInterface.NotifySettingChanged("maxmempool", UniValue(size_mb));
            return true;
        }
        return false;
    }

    bool ApplyMempoolReplacement(const std::string& policy) {
        LOCK(m_settings_mutex);
        if (m_node.mempool) {
            // Parse replacement policy
            m_node.mempool->m_opts.full_rbf = (policy == "full");
            m_node.mempool->m_opts.permit_bare_pubkey = (policy != "never");
            gArgs.ForceSetArg("-mempoolreplacement", policy);
            uiInterface.NotifySettingChanged("mempoolreplacement", UniValue(policy));
            return true;
        }
        return false;
    }

    bool ApplyMempoolExpiry(int hours) {
        LOCK(m_settings_mutex);
        if (m_node.mempool) {
            m_node.mempool->m_opts.expiry = std::chrono::hours{hours};
            gArgs.ForceSetArg("-mempoolexpiry", strprintf("%d", hours));
            uiInterface.NotifySettingChanged("mempoolexpiry", UniValue(hours));
            return true;
        }
        return false;
    }

    bool ApplyRejectPolicy(const std::string& policy_name, bool enable) {
        LOCK(m_settings_mutex);
        gArgs.ForceSetArg("-" + policy_name, enable ? "1" : "0");

        // Update global policy flags
        if (policy_name == "rejectunknownscripts") {
            g_reject_unknown_scripts = enable;
        } else if (policy_name == "rejectparasites") {
            g_reject_parasites = enable;
        } else if (policy_name == "rejecttokens") {
            g_reject_tokens = enable;
        } else if (policy_name == "rejectspkreuse") {
            g_reject_spkreuse = enable;
        } else if (policy_name == "rejectbarepubkey") {
            g_reject_bare_pubkey = enable;
        } else if (policy_name == "rejectbaremultisig") {
            g_reject_bare_multisig = enable;
        }

        uiInterface.NotifySettingChanged(policy_name, UniValue(enable));
        return true;
    }

    bool ApplyMinRelayTxFee(const std::string& fee_str) {
        LOCK(m_settings_mutex);
        CAmount fee;
        if (ParseMoney(fee_str, fee)) {
            ::minRelayTxFee = CFeeRate(fee);
            gArgs.ForceSetArg("-minrelaytxfee", fee_str);
            uiInterface.NotifySettingChanged("minrelaytxfee", UniValue(fee_str));
            return true;
        }
        return false;
    }

    bool ApplyIncrementalRelayFee(const std::string& fee_str) {
        LOCK(m_settings_mutex);
        CAmount fee;
        if (ParseMoney(fee_str, fee)) {
            ::incrementalRelayFee = CFeeRate(fee);
            gArgs.ForceSetArg("-incrementalrelayfee", fee_str);
            uiInterface.NotifySettingChanged("incrementalrelayfee", UniValue(fee_str));
            return true;
        }
        return false;
    }

    bool ApplyBytesPerSigOp(int bytes) {
        LOCK(m_settings_mutex);
        nBytesPerSigOp = bytes;
        gArgs.ForceSetArg("-bytespersigop", strprintf("%d", bytes));
        uiInterface.NotifySettingChanged("bytespersigop", UniValue(bytes));
        return true;
    }

    bool ApplyDataCarrierSize(int size) {
        LOCK(m_settings_mutex);
        g_max_datacarrier_bytes = size;
        gArgs.ForceSetArg("-datacarriersize", strprintf("%d", size));
        uiInterface.NotifySettingChanged("datacarriersize", UniValue(size));
        return true;
    }

    bool ApplyDataCarrierCost(const std::string& cost_str) {
        LOCK(m_settings_mutex);
        double cost = std::stod(cost_str);
        g_datacarrier_cost = cost;
        gArgs.ForceSetArg("-datacarriercost", cost_str);
        uiInterface.NotifySettingChanged("datacarriercost", UniValue(cost_str));
        return true;
    }

    bool ApplyDustRelayFee(const std::string& fee_str) {
        LOCK(m_settings_mutex);
        CAmount fee;
        if (ParseMoney(fee_str, fee)) {
            dustRelayFee = CFeeRate(fee);
            gArgs.ForceSetArg("-dustrelayfee", fee_str);
            uiInterface.NotifySettingChanged("dustrelayfee", UniValue(fee_str));
            return true;
        }
        return false;
    }

    bool PersistToFile(const std::map<std::string, UniValue>& settings) {
        fs::path config_path = gArgs.GetConfigFilePath();

        // Read existing config file
        std::vector<std::string> lines;
        std::map<std::string, size_t> setting_lines; // Track which line each setting is on

        if (fs::exists(config_path)) {
            std::ifstream file(config_path);
            std::string line;
            size_t line_num = 0;

            while (std::getline(file, line)) {
                lines.push_back(line);

                // Parse setting name if this is a setting line
                if (!line.empty() && line[0] != '#') {
                    size_t eq_pos = line.find('=');
                    if (eq_pos != std::string::npos) {
                        std::string key = line.substr(0, eq_pos);
                        // Remove leading dash if present
                        if (!key.empty() && key[0] == '-') {
                            key = key.substr(1);
                        }
                        setting_lines[key] = line_num;
                    }
                }
                line_num++;
            }
            file.close();
        }

        // Update existing lines or add new ones
        for (const auto& [key, value] : settings) {
            std::string line;
            if (value.isBool()) {
                line = key + "=" + (value.get_bool() ? "1" : "0");
            } else if (value.isNum()) {
                line = key + "=" + value.getValStr();
            } else {
                line = key + "=" + value.get_str();
            }

            auto it = setting_lines.find(key);
            if (it != setting_lines.end()) {
                // Update existing line
                lines[it->second] = line;
            } else {
                // Add new line
                lines.push_back(line);
            }
        }

        // Write back to file
        std::ofstream file(config_path);
        if (!file) {
            return false;
        }

        for (const auto& line : lines) {
            file << line << "\n";
        }

        file.close();
        return true;
    }
};

SettingsManager::SettingsManager(NodeContext& node)
    : m_impl(std::make_unique<Impl>(node)) {
}

SettingsManager::~SettingsManager() = default;

UniValue SettingsManager::ApplySetting(const std::string& setting_name,
                                       const UniValue& value,
                                       bool persist) {
    UniValue result(UniValue::VOBJ);

    // Validate the setting
    std::string error;
    if (!common::ValidateSettingValue(setting_name, value, error)) {
        result.pushKV("success", false);
        result.pushKV("error", error);
        return result;
    }

    // Get metadata to check if runtime application is possible
    auto metadata = common::GetSettingMetadataStruct(setting_name);

    // Try to apply at runtime if possible
    bool applied = false;
    if (!metadata.restart_required && CanApplyAtRuntime(setting_name)) {
        auto handler_it = m_impl->m_runtime_handlers.find(setting_name);
        if (handler_it != m_impl->m_runtime_handlers.end()) {
            applied = handler_it->second(value);
        }
    }

    // Persist if requested
    if (persist) {
        std::map<std::string, UniValue> settings;
        settings[setting_name] = value;
        m_impl->PersistToFile(settings);
    }

    result.pushKV("success", applied || !metadata.restart_required);
    result.pushKV("setting", setting_name);
    result.pushKV("new_value", value);
    result.pushKV("applied_at_runtime", applied);
    result.pushKV("restart_required", metadata.restart_required && !applied);
    result.pushKV("persisted", persist);
    result.pushKV("timestamp", GetTime());

    return result;
}

UniValue SettingsManager::ApplySettings(const std::map<std::string, UniValue>& settings,
                                        bool persist) {
    UniValue result(UniValue::VOBJ);
    UniValue results(UniValue::VARR);

    for (const auto& [name, value] : settings) {
        results.push_back(ApplySetting(name, value, false)); // Don't persist individually
    }

    // Persist all at once if requested
    if (persist) {
        m_impl->PersistToFile(settings);
    }

    result.pushKV("results", results);
    result.pushKV("persisted", persist);
    result.pushKV("timestamp", GetTime());

    return result;
}

bool SettingsManager::CanApplyAtRuntime(const std::string& setting_name) {
    return m_impl->m_runtime_handlers.find(setting_name) != m_impl->m_runtime_handlers.end();
}

void SettingsManager::RegisterRuntimeHandler(const std::string& setting_name,
                                            std::function<bool(const UniValue&)> handler) {
    m_impl->m_runtime_handlers[setting_name] = handler;
}

bool SettingsManager::PersistSettings(bool include_defaults) {
    std::map<std::string, UniValue> current_settings;

    // Get all current settings
    auto all_metadata = common::GetAllSettingsMetadata();
    for (const auto& [name, metadata] : all_metadata) {
        std::string arg_name = "-" + name;

        if (gArgs.IsArgSet(arg_name)) {
            // Get the current value
            if (metadata.type == "bool") {
                current_settings[name] = UniValue(gArgs.GetBoolArg(arg_name, false));
            } else if (metadata.type == "int") {
                current_settings[name] = UniValue(gArgs.GetIntArg(arg_name, 0));
            } else {
                current_settings[name] = UniValue(gArgs.GetArg(arg_name, ""));
            }
        } else if (include_defaults) {
            current_settings[name] = metadata.default_value;
        }
    }

    return m_impl->PersistToFile(current_settings);
}

bool SettingsManager::LoadSettings() {
    // This would reload settings from config file
    // For now, return true as settings are loaded at startup
    return true;
}

} // namespace node