#include <gtest/gtest.h>

#include <stdexcept>

#include "config/config.h"
#include "proxy/aes_test.h"
#include "proxy/socks.h"

class ConfigTest : public ::testing::Test {
protected:
  void SetUp() override {
    _c = Config::loadConfig("config/test_config.json");
  }

  Config::Config _c;
};

TEST_F(ConfigTest, configTest) {
  ASSERT_EQ(_c.acceptors.size(), 2);
  ASSERT_EQ(_c.dialers.size(), 2);
  const auto &socks_in = _c.acceptors[0];
  const auto &ss_in = _c.acceptors[1];
  const auto &direct_out = _c.dialers[0];
  const auto &ss_out = _c.dialers[1];

  EXPECT_EQ(socks_in.tag, "my_socks");
  EXPECT_EQ(socks_in.protocol, "socks");
  ASSERT_TRUE(socks_in.detail.has_value());
  auto socks_detail = Config::parseDetail<Config::SocksConfig>(socks_in.detail);
  EXPECT_EQ(socks_detail.address, "127.0.0.1");
  EXPECT_EQ(socks_detail.port, 8888);

  EXPECT_EQ(ss_in.tag, "fake_shadowsocks_in");
  EXPECT_EQ(ss_in.protocol, "aes_128_cfb_test");
  ASSERT_TRUE(ss_in.detail.has_value());
  auto ss_in_detail = Config::parseDetail<Config::AESDetail>(ss_in.detail);
  EXPECT_EQ(ss_in_detail.address, "0.0.0.0");
  EXPECT_FALSE(ss_in_detail.type.has_value());
  EXPECT_EQ(ss_in_detail.port, 23333);
  EXPECT_EQ(ss_in_detail.password, "hello this is a cipher");

  EXPECT_EQ(direct_out.tag, "direct");
  EXPECT_EQ(direct_out.protocol, "direct");
  EXPECT_FALSE(direct_out.detail.has_value());

  EXPECT_EQ(ss_out.tag, "fake_shadowsocks_out");
  EXPECT_EQ(ss_out.protocol, "aes_128_cfb_test");
  ASSERT_TRUE(ss_out.detail.has_value());
  auto ss_out_detail = Config::parseDetail<Config::AESDetail>(ss_out.detail);
  EXPECT_EQ(ss_out_detail.address, "remote.com");
  ASSERT_TRUE(ss_out_detail.type.has_value());
  EXPECT_EQ(*ss_out_detail.type, "domain");
  EXPECT_EQ(ss_out_detail.port, 42);
  EXPECT_EQ(ss_out_detail.password, "hello this is a cipher");
}

TEST(ConfigValidationTest, missingFileThrows) {
  EXPECT_THROW(Config::loadConfig("config/nonexistent.json"), std::runtime_error);
}

TEST(ConfigValidationTest, missingDetailThrows) {
  std::optional<glz::raw_json> empty;
  EXPECT_THROW(Config::parseDetail<Config::SocksConfig>(empty), std::runtime_error);
}

TEST(ConfigValidationTest, missingRequiredFieldThrows) {
  std::optional<glz::raw_json> missing_port = glz::raw_json{R"({"address": "127.0.0.1"})"};
  EXPECT_THROW(Config::parseDetail<Config::SocksConfig>(missing_port), std::runtime_error);

  std::optional<glz::raw_json> missing_pw = glz::raw_json{R"({"address": "127.0.0.1", "port": 23333})"};
  EXPECT_THROW(Config::parseDetail<Config::AESDetail>(missing_pw), std::runtime_error);
}

TEST(ConfigValidationTest, unknownFieldThrows) {
  std::optional<glz::raw_json> extra_key = glz::raw_json{R"({"address": "127.0.0.1", "port": 8888, "type": "IPv4"})"};
  EXPECT_THROW(Config::parseDetail<Config::SocksConfig>(extra_key), std::runtime_error);
}

TEST(ConfigValidationTest, outOfRangePortThrows) {
  std::optional<glz::raw_json> bad_port = glz::raw_json{R"({"address": "127.0.0.1", "port": 70000})"};
  EXPECT_THROW(Config::parseDetail<Config::SocksConfig>(bad_port), std::runtime_error);
}

TEST(ConfigValidationTest, supportsJsoncComments) {
  std::optional<glz::raw_json> with_comments = glz::raw_json{R"({
    // listen address
    "address": "127.0.0.1",
    /* listen port */
    "port": 1080
  })"};
  auto cfg = Config::parseDetail<Config::SocksConfig>(with_comments);
  EXPECT_EQ(cfg.address, "127.0.0.1");
  EXPECT_EQ(cfg.port, 1080);
}
