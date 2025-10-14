// Copyright (c) 2025 The Bitcoin Knots developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_COMMON_SETTINGS_METADATA_H
#define BITCOIN_COMMON_SETTINGS_METADATA_H

#include <string>
#include <map>
#include <vector>
#include <univalue.h>

namespace common {

// Setting metadata structure
struct SettingMetadata {
    std::string name;
    std::string description;
    std::string category;
    std::string type; // bool, int, string, amount
    bool restart_required;
    UniValue default_value;
    UniValue constraints; // min, max, enum values, etc.
    bool is_sensitive; // Should be masked in exports
    bool requires_elevated_permission; // Needs special permissions to modify
};

// Get metadata for all settings
std::map<std::string, SettingMetadata> GetAllSettingsMetadata();

// Get metadata for a specific setting
SettingMetadata GetSettingMetadataStruct(const std::string& setting_name);

// Validate a setting value against its metadata
bool ValidateSettingValue(const std::string& setting_name, const UniValue& value, std::string& error);

// Get all settings in a category
std::vector<std::string> GetSettingsInCategory(const std::string& category);

// Check if a setting exists
bool IsValidSetting(const std::string& setting_name);

} // namespace common

#endif // BITCOIN_COMMON_SETTINGS_METADATA_H