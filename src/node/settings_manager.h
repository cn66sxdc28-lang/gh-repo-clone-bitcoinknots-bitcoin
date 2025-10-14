// Copyright (c) 2025 The Bitcoin Knots developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_NODE_SETTINGS_MANAGER_H
#define BITCOIN_NODE_SETTINGS_MANAGER_H

#include <string>
#include <functional>
#include <map>
#include <memory>
#include <univalue.h>

class ArgsManager;

namespace node {

class NodeContext;

/**
 * Settings manager for runtime configuration changes
 * Handles applying settings changes without restart when possible
 */
class SettingsManager {
public:
    explicit SettingsManager(NodeContext& node);
    ~SettingsManager();

    /**
     * Apply a setting change at runtime
     * @param setting_name Name of the setting to change
     * @param value New value for the setting
     * @param persist Whether to persist the change to config file
     * @return Result object with success status and any messages
     */
    UniValue ApplySetting(const std::string& setting_name, const UniValue& value, bool persist = true);

    /**
     * Apply multiple settings changes atomically
     * @param settings Map of setting names to new values
     * @param persist Whether to persist changes to config file
     * @return Result object with success status for each setting
     */
    UniValue ApplySettings(const std::map<std::string, UniValue>& settings, bool persist = true);

    /**
     * Check if a setting can be applied at runtime
     * @param setting_name Name of the setting
     * @return true if the setting can be changed without restart
     */
    bool CanApplyAtRuntime(const std::string& setting_name);

    /**
     * Register a handler for runtime setting changes
     * @param setting_name Name of the setting
     * @param handler Function to call when setting changes
     */
    void RegisterRuntimeHandler(const std::string& setting_name,
                                std::function<bool(const UniValue&)> handler);

    /**
     * Persist current settings to configuration file
     * @param include_defaults Whether to include settings at default values
     * @return true if successful, false otherwise
     */
    bool PersistSettings(bool include_defaults = false);

    /**
     * Load settings from configuration file
     * @return true if successful, false otherwise
     */
    bool LoadSettings();

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace node

#endif // BITCOIN_NODE_SETTINGS_MANAGER_H