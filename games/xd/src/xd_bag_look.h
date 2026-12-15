#ifndef XD_BAG_LOOK_H
#define XD_BAG_LOOK_H

#include <imgui.h>

#include <string>
#include <vector>

namespace xd::baglook {

struct ShopRow {
  std::string label, value;
};
struct Shop {
  std::string title;
  std::string prompt;
  std::vector<ShopRow> rows;
  int cursor = 0;
  std::string balanceLabel;
  std::string currency, balance;
  std::string inBag;
  std::string description;
  bool note = false;
  float descAge = 0.f;
};

void DrawShop(ImDrawList* dl, const Shop& shop, int& first);
int ShopRowsShown();

}

#endif
