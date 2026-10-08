//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2024-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2024-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   attention-req.cpp
 *
 * @brief  Unit test for struct AttentionReq
 */

#include <string>
#include <fmt/compile.h>
#include <fmt/format.h>
#include <fmt/printf.h>
#include <sstream>

#include <gtest/gtest.h>

#include "events/attention-req.hpp"


namespace unittest {

std::string test_empty(const Events::AttentionReq &ev, const bool expect)
{
    bool r = ev.empty();
    if (expect != r)
    {
        return fmt::format(
            FMT_COMPILE("test_emtpy(): ev.emtpy() = {} [expected: {}]"),
            r,
            expect);
    }

    // This part of the test will only trigger if Events::AttentionReq::empty() fails
    r = (ClientAttentionType::UNSET == ev.type
         && ClientAttentionGroup::UNSET == ev.group
         && ev.Message().empty());
    if (expect != r)
    {
        return fmt::format(
            FMT_COMPILE("test_empty() - Member check: ({}, {}, {:?}), message.size={}) is {} [expected: {}]"),
            ev.type,
            ev.group,
            ev.message,
            ev.message.size(),
            (r ? "EMPTY" : "NON-EMPTY"),
            (expect ? "EMTPTY" : "NON-EMTPY"));
    }
    return "";
};


TEST(AttentionReq, init_empty)
{
    Events::AttentionReq empty;
    std::string res = test_empty(empty, true);
    EXPECT_TRUE(res.empty()) << res;
    EXPECT_TRUE(empty.empty()) << res;
}


TEST(AttentionReq, init_with_values)
{
    Events::AttentionReq populated1(ClientAttentionType::CREDENTIALS,
                                    ClientAttentionGroup::CHALLENGE_AUTH_PENDING,
                                    "Test attention 1");
    std::string res = test_empty(populated1, false);
    EXPECT_TRUE(res.empty()) << res;
    EXPECT_FALSE(populated1.empty()) << res;
}


TEST(AttentionReq, reset)
{
    Events::AttentionReq populated1(ClientAttentionType::CREDENTIALS,
                                    ClientAttentionGroup::OPEN_URL,
                                    "Test attention 2");
    populated1.reset();
    std::string res = test_empty(populated1, true);
    EXPECT_TRUE(res.empty()) << res;
    EXPECT_TRUE(populated1.empty()) << res;
}


TEST(AttentionReq, parse_gvariant_invalid_data)
{
    GVariantBuilder *params = glib2::Builder::Create("(uu)");
    glib2::Builder::Add<uint32_t>(params, 1);
    glib2::Builder::Add<uint32_t>(params, 2);
    GVariant *data = glib2::Builder::Finish(params);

    EXPECT_THROW(Events::AttentionReq parsed(data),
                 DBus::Exception);
    if (nullptr != data)
    {
        g_variant_unref(data);
    }
}


TEST(AttentionReq, parse_gvariant_valid_tuple)
{
    GVariantBuilder *params = glib2::Builder::Create("(uus)");
    glib2::Builder::Add(params, ClientAttentionType::CREDENTIALS);
    glib2::Builder::Add(params, ClientAttentionGroup::USER_PASSWORD);
    glib2::Builder::Add<std::string>(params, "Parse testing again");
    GVariant *data = glib2::Builder::Finish(params);
    Events::AttentionReq parsed(data);
    EXPECT_EQ(parsed.type, ClientAttentionType::CREDENTIALS);
    EXPECT_EQ(parsed.group, ClientAttentionGroup::USER_PASSWORD);
    EXPECT_EQ(parsed.message, "Parse testing again");

    g_variant_unref(data);
}


TEST(AttentionReq, GetGVariantTuple)
{
    Events::AttentionReq reverse(ClientAttentionType::CREDENTIALS,
                                 ClientAttentionGroup::CHALLENGE_STATIC,
                                 "Yet another test");
    GVariant *revparse = reverse.GetGVariant();
    glib2::Utils::checkParams(__func__, revparse, "(uus)", 3);

    auto type = glib2::Value::Extract<ClientAttentionType>(revparse, 0);
    auto group = glib2::Value::Extract<ClientAttentionGroup>(revparse, 1);
    auto msg = glib2::Value::Extract<std::string>(revparse, 2);

    EXPECT_EQ(group, reverse.group);
    EXPECT_EQ(type, reverse.type);
    EXPECT_EQ(msg, reverse.message);

    g_variant_unref(revparse);
}


TEST(AttentionReq, string_type)
{
    for (int tidx = 0; tidx < ClientAttentionTypeCount; tidx++)
    {
        Events::AttentionReq ev(static_cast<ClientAttentionType>(tidx),
                                ClientAttentionGroup::UNSET,
                                "Testing string extraction");
        // Stop instantly on errors. If the indexes are out of sync,
        // the ClientAttentionType enums need to be aligned with ClientAttentionType_str
        ASSERT_STREQ(ev.Type().c_str(), ClientAttentionType_str[tidx].c_str());
    }
}


TEST(AttentionReq, string_group)
{
    for (int gidx = 0; gidx < ClientAttentionGroupCount; gidx++)
    {
        Events::AttentionReq ev(ClientAttentionType::UNSET,
                                static_cast<ClientAttentionGroup>(gidx),
                                "Testing string extraction");
        // Stop instantly on errors. If the indexes are out of sync,
        // the ClientAttentionGroup enums need to be aligned with ClientAttentionGroup_str
        ASSERT_STREQ(ev.Group().c_str(), ClientAttentionGroup_str[gidx].c_str());
    }
}


TEST(AttentionReq, stringstream)
{
    Events::AttentionReq status(ClientAttentionType::CREDENTIALS,
                                ClientAttentionGroup::PK_PASSPHRASE,
                                "Private Key passphrase");

    std::stringstream chk;
    chk << status;
    std::string expect("AttentionReq('User Credentials', 'Private key passphrase'): "
                       "'Private Key passphrase'");
    EXPECT_EQ(chk.str(), expect);
}


TEST(AttentionReq, fmt)
{
    Events::AttentionReq status(ClientAttentionType::ACCESS_PERM,
                                ClientAttentionGroup::HTTP_PROXY_CREDS,
                                "Weird test");
    std::string num = fmt::format(FMT_COMPILE("{:n}"), status);
    std::string num_expect("AttentionReq(3, 2): \"Weird test\"");
    EXPECT_EQ(num, num_expect);

    std::string str = fmt::format(FMT_COMPILE("{}"), status);
    std::string str_expect("AttentionReq('Requesting access permission', 'HTTP proxy credentials'): 'Weird test'");
    EXPECT_EQ(str, str_expect);
}


TEST(ClientAttentionType, fmt)
{
    for (int tidx = 0; tidx < ClientAttentionTypeCount; tidx++)
    {
        // Stop instantly on errors. If the indexes are out of sync,
        // the ClientAttentionType enums need to be aligned with ClientAttentionType_str

        auto type = static_cast<ClientAttentionType>(tidx);
        std::string type_num = fmt::format(FMT_COMPILE("{}"), type);
        std::string expect_num = std::to_string(tidx);
        ASSERT_EQ(type_num, expect_num);

        std::string type_str = fmt::format(FMT_COMPILE("{:s}"), type);
        ASSERT_EQ(type_str, ClientAttentionType_str[tidx]);
    }
}


TEST(ClientAttentionGroup, fmt)
{
    for (int tidx = 0; tidx < ClientAttentionGroupCount; tidx++)
    {
        // Stop instantly on errors. If the indexes are out of sync,
        // the ClientAttentionType enums need to be aligned with ClientAttentionType_str

        auto group = static_cast<ClientAttentionGroup>(tidx);
        std::string group_num = fmt::format(FMT_COMPILE("{}"), group);
        std::string expect_num = std::to_string(tidx);
        ASSERT_EQ(group_num, expect_num);

        std::string group_str = fmt::format(FMT_COMPILE("{:s}"), group);
        ASSERT_EQ(group_str, ClientAttentionGroup_str[tidx]);
    }
}


} // namespace unittest
