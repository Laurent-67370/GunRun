// What slug_shader_list.h asks of the other games' port/shading.h, here with the runtime's presenter (rex/ui/shades.h) behind it.
// The presenter makes the shaders at its next picture: until it has, a link has neither settings nor a problem (Done).
#pragma once
#include <algorithm>
#include <string>
#include <vector>

#include <rex/ui/shades.h>

#include "../menu/shader_params.h"

namespace port {
int NaturalSize(std::string file);  // (metalslugxx_shade.cpp)
class Shading {
 public:
  struct Link {
    std::string key, preset;
    int size = 0;
    std::string problem;
    std::vector<recomp::shaders::Parameter> parameters;
    int natural = 2;
    double milliseconds = 0;
    void* chain = nullptr;
    size_t frame = 0;
  };
  static bool Available(std::string& why) { return rex::ui::ShadesAvailable(why); }
  void LoadList(std::vector<Link> links, bool again = false) {
    std::vector<rex::ui::Shade> list;
    for (Link& l : links) {
      l.natural = NaturalSize(l.preset);
      list.push_back({l.key, l.preset, l.size, l.natural});
    }
    const bool same = !again && links.size() == links_.size() && std::equal(links.begin(), links.end(), links_.begin(), [](const Link& a, const Link& b) {
      return a.key == b.key && a.preset == b.preset && a.size == b.size;
    });
    if (same) return;
    links_ = std::move(links);
    number_ = rex::ui::SetShades(std::move(list), again);
    done_ = false;
  }
  // True once for each list, when its shaders have been made: the host then loads the list again for what is known now
  bool Done() {
    std::vector<rex::ui::ShadeState> states;
    if (done_ || !rex::ui::ShadesDone(number_, states)) return false;
    done_ = true;
    for (size_t i = 0; i < links_.size() && i < states.size(); ++i) {
      links_[i].problem = states[i].problem;
      links_[i].parameters.clear();
      for (const auto& p : states[i].parameters) links_[i].parameters.push_back({p.name, p.description, p.initial, p.minimum, p.maximum, p.step});
    }
    return true;
  }
  const std::vector<Link>& Links() const { return links_; }
  bool Loaded() const { return std::any_of(links_.begin(), links_.end(), [](const Link& l) { return l.problem.empty(); }); }
  void SetParameter(size_t link, const std::string& name, float value) {
    if (link < links_.size()) rex::ui::SetShadeValue(links_[link].key, name, value);
  }
  float framesPerSecond = 60;

 private:
  std::vector<Link> links_;
  uint32_t number_ = 0;
  bool done_ = true;
};
}  // namespace port
