// This file is part of aasdk library project.
//
// aasdk is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 3 of the License, or
// (at your option) any later version.
//
// aasdk is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with aasdk. If not, see <http://www.gnu.org/licenses/>.

#include <gtest/gtest.h>

#include <string>

#include <aap_protobuf/service/control/message/UpdateUiConfigRequest.pb.h>
#include <aap_protobuf/service/media/sink/MediaMessageId.pb.h>
#include <aap_protobuf/service/media/sink/MediaSinkService.pb.h>
#include <aap_protobuf/service/media/video/message/UiConfigRequest.pb.h>
#include <aap_protobuf/service/media/video/message/UpdateHuUiConfigResponse.pb.h>
#include <aap_protobuf/service/media/video/message/VideoFocusRequestNotification.pb.h>

// Hand-written bytes: a wrong field number or type fails here even though
// a plain encode/decode round trip would still pass.
namespace {

namespace sink = aap_protobuf::service::media::sink;
namespace shared = aap_protobuf::service::media::shared::message;
namespace video = aap_protobuf::service::media::video::message;

template<std::size_t N>
std::string bytes(const char (&literal)[N]) {
  return std::string(literal, N - 1);
}

TEST(VideoThemingMessages, MessageIds) {
  EXPECT_EQ(sink::MEDIA_MESSAGE_UI_CONFIG_REQUEST, 0x8011);
  EXPECT_EQ(sink::MEDIA_MESSAGE_UPDATE_HU_UI_CONFIG_RESPONSE, 0x8012);
}

TEST(VideoThemingMessages, ReadsLightAndDarkColours) {
  video::UiConfigRequest request;
  ASSERT_TRUE(request.ParseFromString(bytes(
      "\x0a\x1a"
      "\x0a\x0b\x0a\x01" "a" "\x12\x06\x08\xa4\xa1\x9d\xfb\x0f"
      "\x12\x0b\x0a\x01" "b" "\x12\x06\x08\xff\xff\xff\xff\x0f")));
  ASSERT_EQ(request.config().primary_configs_size(), 1);
  EXPECT_EQ(request.config().primary_configs(0).key(), "a");
  EXPECT_EQ(request.config().primary_configs(0).config_value().value(), 0xFF6750A4u);
  ASSERT_EQ(request.config().secondary_configs_size(), 1);
  EXPECT_EQ(request.config().secondary_configs(0).key(), "b");
  EXPECT_EQ(request.config().secondary_configs(0).config_value().value(), 0xFFFFFFFFu);
}

TEST(VideoThemingMessages, WritesThemingReply) {
  video::UpdateHuUiConfigResponse response;
  response.set_status(video::THEMING_TOKENS_ACCEPTED);
  EXPECT_EQ(response.SerializeAsString(), bytes("\x08\x01"));
}

TEST(VideoThemingMessages, ReadsNewerFocusReasons) {
  video::VideoFocusRequestNotification request;
  ASSERT_TRUE(request.ParseFromString(bytes("\x10\x01\x18\x04")));
  EXPECT_EQ(request.reason(), video::USER_SELECTION);
  ASSERT_TRUE(request.ParseFromString(bytes("\x10\x01\x18\x03")));
  EXPECT_EQ(request.reason(), video::LAST_MODE);
}

TEST(VideoThemingMessages, WritesUiConfigExtensions) {
  aap_protobuf::service::control::message::UpdateUiConfigRequest request;
  auto *config = request.mutable_ui_config();
  config->add_hidden_ui_elements(shared::UI_ELEMENT_CLOCK);
  config->add_resize_actions()->set_action(shared::ACTION_RESIZE_TO_LARGER);
  config->add_margin_configs()->mutable_insets()->set_left(7);
  config->mutable_blended_ui_config()->mutable_corner_radii()->set_bottom_right(9);
  EXPECT_EQ(request.SerializeAsString(), bytes(
      "\x0a\x12"
      "\x28\x01"
      "\x32\x02\x08\x02"
      "\x3a\x04\x0a\x02\x18\x07"
      "\x42\x04\x0a\x02\x20\x09"));
}

TEST(VideoThemingMessages, ColourSchemeIsOnlySentWhenSet) {
  sink::MediaSinkService service;
  EXPECT_TRUE(service.SerializeAsString().empty());
  service.set_color_scheme_support(sink::message::COLOR_SCHEME_MATERIAL_YOU_V2);
  EXPECT_EQ(service.SerializeAsString(), bytes("\x48\x02"));
}

}  // namespace
