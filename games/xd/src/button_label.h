#ifndef XD_BUTTON_LABEL_H
#define XD_BUTTON_LABEL_H

#include <array>
#include <cstdint>
#include <optional>
#include <string>

#include <controls.h>

namespace xd::buttonlabel {

struct Info {
  std::string device;
  std::string text;
  std::string icon;
  std::string key;
  bool bound = false;
};

void UpdateView(const std::optional<std::string>& device, const std::array<engine::controls::ButtonLabel, engine::controls::kGcInputCount>& labels);

std::optional<engine::controls::GcInput> InputFromName(const std::string& name);

bool Lookup(engine::controls::GcInput input, Info& out);
bool Neutral();
std::string Device();

uint32_t Changes();
std::string PreviousDevice();

}

#endif
