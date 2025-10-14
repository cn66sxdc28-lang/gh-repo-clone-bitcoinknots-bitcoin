// Copyright (c) 2025 The Bitcoin Knots developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <boost/test/unit_test.hpp>

#include <common/settings_metadata.h>
#include <common/settings_json.h>
#include <rpc/server.h>
#include <rpc/client.h>
#include <node/context.h>
#include <test/util/setup_common.h>
#include <univalue.h>

BOOST_FIXTURE_TEST_SUITE(rpc_settings_tests, TestingSetup)

BOOST_AUTO_TEST_CASE(test_settings_metadata)
{
    // Test that metadata is available for all key settings
    auto metadata = common::GetSettingMetadataStruct("walletrbf");
    BOOST_CHECK(!metadata.description.empty());
    BOOST_CHECK_EQUAL(metadata.type, "bool");
    BOOST_CHECK_EQUAL(metadata.category, "wallet");

    metadata = common::GetSettingMetadataStruct("maxmempool");
    BOOST_CHECK(!metadata.description.empty());
    BOOST_CHECK_EQUAL(metadata.type, "int");
    BOOST_CHECK_EQUAL(metadata.category, "mempool");

    // Test policy settings
    metadata = common::GetSettingMetadataStruct("rejectparasites");
    BOOST_CHECK(!metadata.description.empty());
    BOOST_CHECK_EQUAL(metadata.type, "bool");
    BOOST_CHECK_EQUAL(metadata.category, "script");
}

BOOST_AUTO_TEST_CASE(test_settings_validation)
{
    std::string error;

    // Test valid boolean value
    BOOST_CHECK(common::ValidateSettingValue("walletrbf", UniValue(true), error));
    BOOST_CHECK(common::ValidateSettingValue("walletrbf", UniValue(false), error));

    // Test valid integer value
    BOOST_CHECK(common::ValidateSettingValue("maxmempool", UniValue(300), error));

    // Test invalid integer range
    BOOST_CHECK(!common::ValidateSettingValue("maxmempool", UniValue(0), error));
    BOOST_CHECK(!common::ValidateSettingValue("maxmempool", UniValue(100000), error));

    // Test valid string enum value
    BOOST_CHECK(common::ValidateSettingValue("mempoolreplacement", UniValue("full"), error));
    BOOST_CHECK(common::ValidateSettingValue("mempoolreplacement", UniValue("never"), error));

    // Test invalid string enum value
    BOOST_CHECK(!common::ValidateSettingValue("mempoolreplacement", UniValue("invalid"), error));
}

BOOST_AUTO_TEST_CASE(test_get_all_settings_metadata)
{
    auto all_metadata = common::GetAllSettingsMetadata();

    // Check that we have metadata for key settings
    BOOST_CHECK(all_metadata.find("walletrbf") != all_metadata.end());
    BOOST_CHECK(all_metadata.find("maxmempool") != all_metadata.end());
    BOOST_CHECK(all_metadata.find("mempoolreplacement") != all_metadata.end());

    // Check policy settings
    BOOST_CHECK(all_metadata.find("rejectunknownscripts") != all_metadata.end());
    BOOST_CHECK(all_metadata.find("rejectparasites") != all_metadata.end());
    BOOST_CHECK(all_metadata.find("rejecttokens") != all_metadata.end());
    BOOST_CHECK(all_metadata.find("rejectspkreuse") != all_metadata.end());

    // Check that each setting has required fields
    for (const auto& [name, meta] : all_metadata) {
        BOOST_CHECK(!meta.name.empty());
        BOOST_CHECK(!meta.description.empty());
        BOOST_CHECK(!meta.category.empty());
        BOOST_CHECK(!meta.type.empty());
    }
}

BOOST_AUTO_TEST_CASE(test_settings_in_category)
{
    // Test getting settings by category
    auto wallet_settings = common::GetSettingsInCategory("wallet");
    BOOST_CHECK(std::find(wallet_settings.begin(), wallet_settings.end(), "walletrbf") != wallet_settings.end());
    BOOST_CHECK(std::find(wallet_settings.begin(), wallet_settings.end(), "spendzeroconfchange") != wallet_settings.end());

    auto mempool_settings = common::GetSettingsInCategory("mempool");
    BOOST_CHECK(std::find(mempool_settings.begin(), mempool_settings.end(), "maxmempool") != mempool_settings.end());
    BOOST_CHECK(std::find(mempool_settings.begin(), mempool_settings.end(), "mempoolreplacement") != mempool_settings.end());

    auto script_settings = common::GetSettingsInCategory("script");
    BOOST_CHECK(std::find(script_settings.begin(), script_settings.end(), "rejectparasites") != script_settings.end());
    BOOST_CHECK(std::find(script_settings.begin(), script_settings.end(), "rejecttokens") != script_settings.end());
}

BOOST_AUTO_TEST_CASE(test_is_valid_setting)
{
    // Test valid settings
    BOOST_CHECK(common::IsValidSetting("walletrbf"));
    BOOST_CHECK(common::IsValidSetting("maxmempool"));
    BOOST_CHECK(common::IsValidSetting("rejectparasites"));

    // Test invalid settings
    BOOST_CHECK(!common::IsValidSetting("nonexistentsetting"));
    BOOST_CHECK(!common::IsValidSetting("invalidsetting"));
}

BOOST_AUTO_TEST_CASE(test_settings_json_conversion)
{
    // Test GetSettingMetadata JSON output
    UniValue metadata = common::GetSettingMetadata("walletrbf");
    BOOST_CHECK(!metadata.exists("error"));
    BOOST_CHECK(metadata.exists("description"));
    BOOST_CHECK(metadata.exists("type"));
    BOOST_CHECK(metadata.exists("category"));
    BOOST_CHECK(metadata.exists("restart_required"));
    BOOST_CHECK(metadata.exists("default_value"));

    // Test policy setting metadata
    metadata = common::GetSettingMetadata("rejecttokens");
    BOOST_CHECK(!metadata.exists("error"));
    BOOST_CHECK(metadata.exists("description"));
    BOOST_CHECK_EQUAL(metadata["type"].get_str(), "bool");
    BOOST_CHECK_EQUAL(metadata["category"].get_str(), "script");
}

BOOST_AUTO_TEST_CASE(test_amount_validation)
{
    std::string error;

    // Test valid amount values
    BOOST_CHECK(common::ValidateSettingValue("minrelaytxfee", UniValue("0.00001"), error));
    BOOST_CHECK(common::ValidateSettingValue("dustrelayfee", UniValue("0.00003"), error));

    // Test amount constraints
    BOOST_CHECK(!common::ValidateSettingValue("minrelaytxfee", UniValue("10"), error)); // Too high
    BOOST_CHECK(!common::ValidateSettingValue("minrelaytxfee", UniValue("-1"), error)); // Negative
}

BOOST_AUTO_TEST_CASE(test_constraint_validation)
{
    std::string error;

    // Test integer constraints
    BOOST_CHECK(common::ValidateSettingValue("limitancestorcount", UniValue(25), error));
    BOOST_CHECK(!common::ValidateSettingValue("limitancestorcount", UniValue(0), error)); // Below minimum
    BOOST_CHECK(!common::ValidateSettingValue("limitancestorcount", UniValue(10000), error)); // Above maximum

    // Test datacarriersize constraints
    BOOST_CHECK(common::ValidateSettingValue("datacarriersize", UniValue(40), error));
    BOOST_CHECK(!common::ValidateSettingValue("datacarriersize", UniValue(-1), error));
    BOOST_CHECK(!common::ValidateSettingValue("datacarriersize", UniValue(100), error)); // Above MAX_OP_RETURN_RELAY
}

BOOST_AUTO_TEST_SUITE_END()