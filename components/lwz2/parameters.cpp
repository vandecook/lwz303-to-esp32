#include "lwz2.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace esphome::lwz2 {

const ParameterRule *LWZ2Component::parameter_rule_(uint8_t id) const {
  for (const auto &r : PARAMETER_RULES) if (r.id == id) return &r;
  return nullptr;
}
ParameterRule LWZ2Component::parameter_layout_(const ParameterRule &rule) const {
  auto r = rule;
  if (r.command == 0x01 && !uses_206_layout_()) {
    // FHEM 01pxx214 stores P37..42 in bytes, P43..46 in words, P75 in one byte.
    if (r.id >= 37 && r.id <= 42) { r.offset = r.id - 37; r.length = 1; }
    else if (r.id >= 43 && r.id <= 46) r.offset = 6 + (r.id - 43) * 2;
    else if (r.id == 75) { r.offset = 14; r.length = 1; }
    // Last source field: hex position 32, length 2 -> payload length 15.
    r.minimum = r.minimum_214;
  }
  return r;
}
bool LWZ2Component::parameter_supported_(const ParameterRule &r) const {
  return !r.sol_only || device_model_ == "SOL";
}
void LWZ2Component::parameters_invalidate_() {
  for (auto &entry : parameter_numbers_) entry.second->publish_state(NAN);
  for (auto &entry : parameter_sensors_) entry.second->publish_state(NAN);
  std::fill(std::begin(parameter_lengths_), std::end(parameter_lengths_), 0);
  if (parameters_valid_) parameters_valid_->publish_state(false);
}
void LWZ2Component::parameters_parse_(uint8_t command, const uint8_t *data, size_t len) {
  parameter_lengths_[command] = len;
  for (const auto &base : PARAMETER_RULES) {
    const auto r = parameter_layout_(base);
    if (r.command != command) continue;
    const bool supported = parameter_supported_(r);
    // Gaps preserve the last observation; model-inapplicable fields are never presented as data.
    if (supported && len < size_t(r.offset + r.length)) continue;
    uint16_t raw = 0;
    if (supported) for (uint8_t i=0; i<r.length; i++) raw = (raw << 8) | data[r.offset+i];
    const float value = !supported ? NAN : (r.is_signed ? float(int16_t(raw)) : float(raw)) / r.divisor;
    auto n = parameter_numbers_.find(r.id);
    if (n != parameter_numbers_.end()) n->second->publish_state(value);
    auto s = parameter_sensors_.find(r.id);
    if (s != parameter_sensors_.end()) s->second->publish_state(value);
  }
}
void LWZ2Component::parameters_publish_() {
  if (!parameters_enabled_) return;
  unsigned ready=0, total=0;
  for (const auto &base : PARAMETER_RULES) {
    const auto r = parameter_layout_(base);
    if (!parameter_supported_(r)) continue;
    total++;
    if (block_fresh_(r.command) && parameter_lengths_[r.command] >= size_t(r.offset+r.length)) ready++;
  }
  if (parameters_valid_) parameters_valid_->publish_state(ready == total && total != 0);
  if (parameters_status_) parameters_status_->publish_state(std::to_string(ready)+"/"+std::to_string(total)+
      " Parameter frisch; P86: kein belegter 2.x-Zugriff" +
      (device_model_ == "unknown" ? "; Modell unbekannt, SOL-Felder ausgeblendet" : ""));
}
bool LWZ2Component::parameters_schedule_(uint32_t late_ms) {
  if (!parameters_enabled_) return false;
  for (unsigned i=0; i<7; i++) {
    if (PARAMETER_COMMANDS[i] == 0x08 && device_model_ != "SOL") continue;
    if (time_reached_(millis(), parameter_due_[i] + late_ms)) {
      start_transaction_(PARAMETER_COMMANDS[i]); return true;
    }
  }
  return false;
}
void LWZ2Component::parameters_result_(uint8_t command) {
  for (unsigned i=0; i<7; i++) if (command == PARAMETER_COMMANDS[i])
    parameter_due_[i] = millis() + config_interval_ms_;
}
bool LWZ2Component::request_parameter(uint8_t id, float value) {
  const auto *base = parameter_rule_(id);
  if (!parameters_enabled_ || !base || !base->writable || !parameter_supported_(*base) ||
      !writes_enabled_ || write_stage_ != WriteStage::NONE || !std::isfinite(value)) {
    publish_write_status_("rejected: parameter unavailable, disabled, busy or invalid"); return false;
  }
  const auto r = parameter_layout_(*base);
  const float scaled = value * r.divisor;
  if (value < r.lower || value > r.upper || std::fabs(scaled - std::round(scaled)) > 0.001f ||
      !raw_fits_(r, scaled)) {
    publish_write_status_("rejected: parameter range or step"); return false;
  }
  write_parameter_ = id; write_value_ = value; write_command_ = r.command;
  write_stage_ = WriteStage::READ;
  publish_write_status_("pending: fresh parameter block read"); return true;
}

bool LWZ2Component::raw_fits_(const ParameterRule &r, float scaled) {
  // Signed fields (P78) are sent as two's complement; the cast to uint16_t at write time wraps.
  if (r.is_signed) return scaled >= (r.length == 1 ? -128 : -32768) && scaled <= (r.length == 1 ? 127 : 32767);
  return scaled >= 0 && scaled <= (r.length == 1 ? 255 : 65535);
}
float LWZ2Component::shown_value_(uint8_t id) const {
  auto n = parameter_numbers_.find(id);
  if (n != parameter_numbers_.end()) return n->second->state;
  for (unsigned i = 0; i < 4; i++) if (SETPOINT_PARAMETERS[i] == id && setpoints_[i]) return setpoints_[i]->state;
  for (unsigned i = 0; i < 2; i++) if (FAN_STAGE_PARAMETERS[i] == id && fan_stages_[i]) return fan_stages_[i]->state;
  for (unsigned i = 0; i < 3; i++) if (HEATING_CURVE_PARAMETERS[i] == id && heating_curve_[i]) return heating_curve_[i]->state;
  return NAN;
}
void LWZ2Component::staged_publish_(uint8_t id, float value) {
  auto n = parameter_numbers_.find(id);
  if (n != parameter_numbers_.end()) n->second->publish_state(value);
  for (unsigned i = 0; i < 4; i++) if (SETPOINT_PARAMETERS[i] == id && setpoints_[i]) setpoints_[i]->publish_state(value);
  for (unsigned i = 0; i < 2; i++) if (FAN_STAGE_PARAMETERS[i] == id && fan_stages_[i]) fan_stages_[i]->publish_state(value);
  for (unsigned i = 0; i < 3; i++) if (HEATING_CURVE_PARAMETERS[i] == id && heating_curve_[i]) heating_curve_[i]->publish_state(value);
}
void LWZ2Component::staged_republish_(uint8_t command) {
  for (const auto &entry : staged_) {
    const auto *base = parameter_rule_(entry.first);
    if (base && parameter_layout_(*base).command == command) staged_publish_(entry.first, entry.second);
  }
}
bool LWZ2Component::staged_in_block_(uint8_t command) const {
  for (const auto &entry : staged_) {
    const auto *base = parameter_rule_(entry.first);
    if (base && parameter_layout_(*base).command == command) return true;
  }
  return false;
}
bool LWZ2Component::stage_parameter(uint8_t id, float value) {
  const auto *base = parameter_rule_(id);
  if (!base || !base->writable || !parameter_supported_(*base) || !std::isfinite(value)) {
    publish_write_status_("rejected: parameter unavailable or invalid value"); return false;
  }
  if (!writes_enabled_ || write_stage_ != WriteStage::NONE || batch_active_) {
    publish_write_status_("rejected: write permission off or write in progress; change not staged"); return false;
  }
  // The dedicated controls keep their narrower UI limits; everything else uses the parameter table.
  float lower = base->lower, upper = base->upper;
  if (id == 1 || id == 2) { lower = 15; upper = 25; }
  else if (id == 4 || id == 5) { lower = 35; upper = 55; }
  else if (id == 13) upper = 1;
  else if (id == 14) upper = 5;
  const auto r = parameter_layout_(*base);
  const float scaled = value * r.divisor;
  if (value < lower || value > upper || std::fabs(scaled - std::round(scaled)) > 0.001f ||
      !raw_fits_(r, scaled)) {
    publish_write_status_("rejected: parameter range or step; change not staged"); return false;
  }
  if (!staged_.count(id)) staged_original_[id] = shown_value_(id);
  const float original = staged_original_[id];
  if (std::isfinite(original) && std::fabs(original - value) * r.divisor < 0.5f) {
    staged_.erase(id); staged_original_.erase(id);  // Changed back: nothing left to write.
  } else staged_[id] = value;
  staged_publish_(id, value);
  publish_write_status_(staged_.empty() ? "ready: no staged changes" :
      "staged: " + std::to_string(staged_.size()) + " change(s); press the write button to send them");
  return true;
}
bool LWZ2Component::commit_staged() {
  if (staged_.empty()) { publish_write_status_("rejected: no staged changes"); return false; }
  if (!writes_enabled_ || write_stage_ != WriteStage::NONE || batch_active_) {
    publish_write_status_("rejected: write permission off or write in progress"); return false;
  }
  batch_active_ = true; batch_written_ = 0; batch_unchanged_ = 0;
  return batch_next_();
}
bool LWZ2Component::batch_next_() {
  // Lowest staged P number first; each block is written once with all its staged fields.
  const ParameterRule *first = nullptr;
  for (const auto &entry : staged_) if ((first = parameter_rule_(entry.first))) break;
  if (!first) {
    batch_active_ = false;
    publish_write_status_("verified: staged changes written (" + std::to_string(batch_written_) + " block(s) set, " +
                          std::to_string(batch_unchanged_) + " already matching)");
    return true;
  }
  const uint8_t command = parameter_layout_(*first).command;
  unsigned count = 0;
  for (const auto &entry : staged_) {
    const auto *base = parameter_rule_(entry.first);
    if (base && parameter_layout_(*base).command == command) count++;
  }
  char hex[3]; std::snprintf(hex, sizeof(hex), "%02X", command);
  write_command_ = command; write_parameter_ = -1; write_index_ = 0; clock_shift_ = 0;
  batch_block_ = true; write_stage_ = WriteStage::READ;
  publish_write_status_(std::string("pending: fresh read of block ") + hex + " for " + std::to_string(count) +
                        " staged change(s)");
  return true;
}
void LWZ2Component::discard_staged() {
  if (staged_.empty()) return;
  const auto originals = staged_original_;
  staged_.clear(); staged_original_.clear();
  for (const auto &entry : originals) staged_publish_(entry.first, entry.second);
  if (write_stage_ == WriteStage::NONE) publish_write_status_("ready: staged changes discarded");
}
std::string LWZ2Component::staged_summary() const {
  if (staged_.empty()) return batch_active_ ? "Schreibvorgang laeuft" : "keine";
  std::string text = (batch_active_ ? "wird geschrieben: " : std::to_string(staged_.size()) + " geaendert: ");
  bool first = true;
  for (const auto &entry : staged_) {
    const auto *base = parameter_rule_(entry.first);
    char item[32];
    std::snprintf(item, sizeof(item), "P%u=%.*f", unsigned(entry.first), base && base->divisor == 10 ? 1 : 0, entry.second);
    text += (first ? "" : ", ") + std::string(item);
    first = false;
  }
  return text;
}
}  // namespace esphome::lwz2
