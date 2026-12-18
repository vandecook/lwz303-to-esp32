#include "lwz2.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cinttypes>

namespace esphome::lwz2 {

static const char *const TAG = "lwz2";
static constexpr uint8_t FIRST_WEEKLY_PROGRAM_COMMAND = 0x0B;
struct WeeklyProgramEntities {
  const char *first;
  const char *second;
  const char *fresh;
};
static constexpr WeeklyProgramEntities WEEKLY_PROGRAMS[]{
    {"heating_weekly_program_hc1", "heating_weekly_program_hc2", "block_0B_fresh"},
    {"dhw_weekly_program", nullptr, "block_0C_fresh"},
    {"fan_weekly_program_1", "fan_weekly_program_2", "block_0D_fresh"},
};

void LWZ2Component::setup() {
  ESP_LOGI(TAG, "Starting LWZ component v0.15.0 (device FW independent of decoder profile)");
  parameters_invalidate_();
  this->frame_.reserve(128);
  for (auto command : {0xFB, 0xF3, 0xF4, 0xE8, 9, 0xEE, 0xFC, 0x17, 0x05, 0x0B, 0x0C, 0x0D}) {
    invalidate_block_(command);
    block_stale_[command] = true;
  }
  for (auto *n : setpoints_) if (n) n->publish_state(NAN);
  for (auto *n : heating_curve_) if (n) n->publish_state(NAN);
  publish_write_status_("disabled by default; hardware write test pending");
  v04_setup_();
  profiles_setup_();
  this->startup_ms_ = millis();
  this->setup_complete_ = true;
  if (this->communication_ok_binary_sensor_) this->communication_ok_binary_sensor_->publish_state(false);
  this->reset_schedule_();
  this->config_pending_ = true;
  this->firmware_pending_ = true;
  if (this->firmware_version_text_sensor_ != nullptr)
    this->firmware_version_text_sensor_->publish_state("warte auf Abfrage");
  if (this->communication_status_text_sensor_ != nullptr)
    this->communication_status_text_sensor_->publish_state("starting");
  if (this->last_error_text_sensor_ != nullptr)
    this->last_error_text_sensor_->publish_state("none");
  v06_publish_();
}

void LWZ2Component::dump_config() {
  ESP_LOGCONFIG(TAG, "LWZ 2.x:");
  const char *fw = this->firmware_ == FirmwareProfile::FW_206 ? "2.06" :
                   this->firmware_ == FirmwareProfile::FW_214 ? "2.14" :
                   this->firmware_ == FirmwareProfile::FW_216 ? "2.16 (vorlaeufig)" : "2.14j";
  ESP_LOGCONFIG(TAG, "  Firmware profile: %s", fw);
  ESP_LOGCONFIG(TAG, "  Status (FB) interval: %" PRIu32 " ms", this->status_interval_ms_);
  ESP_LOGCONFIG(TAG, "  Dynamic FB interval: %" PRIu32 " ms (enabled: %s)", this->dynamic_interval_ms_,
                this->dynamic_enabled_ ? "yes" : "no");
  ESP_LOGCONFIG(TAG, "  HC1 configuration (05) interval: %" PRIu32 " ms", this->config_interval_ms_);
  ESP_LOGCONFIG(TAG, "  Heating (F4) interval: %" PRIu32 " ms", this->heating_interval_ms_);
  ESP_LOGCONFIG(TAG, "  Fan (E8) interval: %" PRIu32 " ms", this->fan_interval_ms_);
  ESP_LOGCONFIG(TAG, "  Fan config (01) interval: %" PRIu32 " ms", this->fan_config_interval_ms_);
  ESP_LOGCONFIG(TAG, "  History (09) interval: %" PRIu32 " ms", this->history_interval_ms_);
  ESP_LOGCONFIG(TAG, "  Stale timeout: %" PRIu32 " ms", this->stale_after_ms_);
}

void LWZ2Component::set_firmware(const std::string &fw) {
  if (write_stage_ != WriteStage::NONE) {
    publish_write_status_("profile change rejected during write transaction");
    return;
  }
  FirmwareProfile next = FirmwareProfile::FW_214J;
  if (fw == "2.06")
    next = FirmwareProfile::FW_206;
  else if (fw == "2.14")
    next = FirmwareProfile::FW_214;
  else if (fw == "2.14j")
    next = FirmwareProfile::FW_214J;
  else if (fw == "2.16")
    next = FirmwareProfile::FW_216;
  else {
    ESP_LOGW(TAG, "Unsupported firmware profile '%s'; keeping current profile", fw.c_str());
    return;
  }

  if (next == this->firmware_)
    return;

  this->firmware_ = next;
  parameters_invalidate_();
  v04_invalidate_();
  for (auto command : {0xFB, 0xF3, 0xF4, 0xE8, 9, 0xEE, 0xFC, 0x17, 0x05, 0x0B, 0x0C, 0x0D})
    invalidate_block_(command);
  if (!this->setup_complete_)
    return;
  ESP_LOGI(TAG, "Firmware profile changed to %s", fw.c_str());
  this->state_ = CommState::IDLE;
  this->flush_rx_();
  this->consecutive_errors_ = 0;
  this->last_success_any_ms_ = 0;
  this->startup_ms_ = millis();
  this->last_fb_success_ms_ = 0;
  if (this->communication_ok_binary_sensor_) this->communication_ok_binary_sensor_->publish_state(false);
  this->compressor_ = this->heating_ = this->dhw_ = false;
  this->publish_stale_numeric_states_();
  if (this->hc1_gradient_sensor_) this->hc1_gradient_sensor_->publish_state(NAN);
  if (this->hc1_low_end_sensor_) this->hc1_low_end_sensor_->publish_state(NAN);
  if (this->config_updated_text_sensor_) this->config_updated_text_sensor_->publish_state("pending");
  this->stale_published_ = false;
  this->reset_schedule_();
  this->config_pending_ = true;
  this->firmware_pending_ = true;
  if (this->firmware_version_text_sensor_ != nullptr)
    this->firmware_version_text_sensor_->publish_state("warte auf Abfrage");
  if (this->communication_status_text_sensor_ != nullptr)
    this->communication_status_text_sensor_->publish_state("starting");
  v06_publish_();
}

void LWZ2Component::loop() {
  this->process_uart_();

  const uint32_t now = millis();
  if ((this->state_ == CommState::WAIT_WAKE_ACK || this->state_ == CommState::WAIT_CMD_ACK_1 ||
       this->state_ == CommState::WAIT_CMD_ACK_2 || this->state_ == CommState::READ_FRAME) &&
      this->time_reached_(now, this->state_deadline_ms_)) {
    this->handle_timeout_();
  }

  if (this->state_ == CommState::RETRY_WAIT && this->time_reached_(now, this->retry_at_ms_))
    this->restart_transaction_();

  this->update_communication_state_();
  this->v03_stale_();
  this->scheduler_();
  if (now - this->last_diagnostics_ms_ >= 1000) {
    this->last_diagnostics_ms_ = now;
    this->publish_diagnostics_();
    this->v04_tick_();
    this->profiles_tick_();
    this->v06_publish_();
  }
}

void LWZ2Component::reset_schedule_() {
  const uint32_t now = millis();
  this->next_fb_ms_ = now + 500;
  this->next_f4_ms_ = now + 1200;
  this->next_e8_ms_ = now + 2000;
  this->next_01_ms_ = now + 3000;
  this->next_09_ms_ = now + 4000;
  this->next_allowed_request_ms_ = now;
  for (unsigned i = 0; i < 4; i++) v03_due_[i] = now + 4500 + i * 500;
  for (unsigned i = 0; i < 7; i++) parameter_due_[i] = now + 10000 + i * 1500;
  for (unsigned i = 0; i < 3; i++) weekly_program_due_[i] = now + 8000 + i * 2000;
}

bool LWZ2Component::low_priority_01_wanted_() const {
  return parameters_enabled_ || this->raw_01_text_sensor_ || this->supply_stage1_airflow_sensor_ ||
      this->supply_stage2_airflow_sensor_ || this->supply_stage3_airflow_sensor_ ||
      this->exhaust_stage1_airflow_sensor_ || this->exhaust_stage2_airflow_sensor_ ||
      this->exhaust_stage3_airflow_sensor_;
}

void LWZ2Component::scheduler_() {
  if (this->state_ != CommState::IDLE)
    return;

  const uint32_t now = millis();
  if (!this->time_reached_(now, this->next_allowed_request_ms_))
    return;

  if (write_stage_ != WriteStage::NONE && v03_schedule_()) return;
  // Explicit requests first: initial 05 after boot/reinit, refresh buttons, firmware probe.
  if (this->config_pending_) {
    this->config_pending_ = false;
    this->start_transaction_(0x05);
    return;
  }
  if (manual_schedule_()) return;
  if (this->firmware_pending_) {
    this->firmware_pending_ = false;
    this->fd_failures_ = 0;
    this->fd_retry_ = false;
    // Use the source-backed 2.06 FDfirm decoder regardless of the chosen data layout.
    this->start_transaction_(0xFD);
    return;
  }
  if (this->fd_retry_ && this->time_reached_(now, this->fd_retry_at_ms_)) {
    this->fd_retry_ = false;
    this->start_transaction_(0xFD);
    return;
  }

  // Routine polls: earliest deadline first. When the bus cannot keep up (about 1.2 s per
  // transaction incl. the mandatory gap), every block is stretched evenly and none starves.
  bool found = false;
  uint8_t best = 0;
  uint32_t best_due = 0;
  int weekly = -1;
  auto consider = [&](uint8_t command, uint32_t due, bool enabled, int weekly_index = -1) {
    if (!enabled || !this->time_reached_(now, due)) return;
    if (found && static_cast<int32_t>(due - best_due) >= 0) return;
    found = true; best = command; best_due = due; weekly = weekly_index;
  };
  consider(0xFB, this->next_fb_ms_, true);
  for (unsigned i = 0; i < 2; i++) consider(i ? 0xF6 : 0xF2, v04_due_[i], true);
  for (unsigned i = 0; i < 4; i++) consider(EXTRA_COMMANDS[i], v03_due_[i], true);
  consider(0xF4, this->next_f4_ms_, true);
  consider(0xE8, this->next_e8_ms_, true);
  consider(0x05, this->next_config_ms_, true);
  for (unsigned i = 0; i < 3; i++) {
    const auto &entities = WEEKLY_PROGRAMS[i];
    const bool configured = v04_text_.count(entities.first) ||
        (entities.second && v04_text_.count(entities.second)) || v04_binary_.count(entities.fresh);
    consider(FIRST_WEEKLY_PROGRAM_COMMAND + i, weekly_program_due_[i], configured, int(i));
  }
  consider(0x01, this->next_01_ms_, low_priority_01_wanted_());
  consider(0x09, this->next_09_ms_, true);
  for (unsigned i = 0; i < 7; i++)
    consider(PARAMETER_COMMANDS[i], parameter_due_[i],
             parameters_enabled_ && (PARAMETER_COMMANDS[i] != 0x08 || device_model_ == "SOL"));
  if (!found) return;
  // Weekly programs are rescheduled on dispatch so even an unsupported block polls once per interval.
  if (weekly >= 0) weekly_program_due_[weekly] = now + config_interval_ms_;
  this->start_transaction_(best);
}

void LWZ2Component::start_transaction_(uint8_t command) {
  this->write_transaction_ = false;
  this->current_command_ = command;
  this->attempt_ = 1;
  this->restart_transaction_();
}

void LWZ2Component::restart_transaction_() {
  this->flush_rx_();
  this->frame_.clear();
  this->frame_dle_ = false;
  this->write_byte(0x02);
  this->state_ = CommState::WAIT_WAKE_ACK;
  this->state_deadline_ms_ = millis() + ACK_TIMEOUT_MS;
  ESP_LOGV(TAG, "TX wakeup for command 0x%02X (attempt %u/%u)", this->current_command_, this->attempt_, MAX_ATTEMPTS);
}

void LWZ2Component::send_command_frame_() {
  uint8_t checksum = static_cast<uint8_t>(0x01 + (sending_set_ ? 0x80 : 0) + current_command_);
  if (sending_set_) for (auto b : write_expected_) checksum += b;
  std::vector<uint8_t> body{0x01, static_cast<uint8_t>(sending_set_ ? 0x80 : 0), checksum, current_command_};
  if (sending_set_) body.insert(body.end(), write_expected_.begin(), write_expected_.end());

  for (uint8_t b : body) {
    if (b == 0x10) {
      this->write_byte(0x10);
      this->write_byte(0x10);
    } else if (b == 0x2B) {
      // FHEM's encoder/decoder uses the 2B 18 escaping for the protocol stream.
      this->write_byte(0x2B);
      this->write_byte(0x18);
    } else {
      this->write_byte(b);
    }
  }
  this->write_byte(0x10);
  this->write_byte(0x03);

  this->state_ = CommState::WAIT_CMD_ACK_1;
  this->state_deadline_ms_ = millis() + ACK_TIMEOUT_MS;
  ESP_LOGV(TAG, "TX request 0x%02X checksum 0x%02X", this->current_command_, checksum);
}

void LWZ2Component::process_uart_() {
  uint8_t b;
  size_t budget = 512;
  while (budget-- && this->available()) {
    if (!this->read_byte(&b))
      break;
    this->handle_byte_(b);
  }
}

void LWZ2Component::handle_byte_(uint8_t b) {
  switch (this->state_) {
    case CommState::WAIT_WAKE_ACK:
      if (b == 0x10) {
        this->send_command_frame_();
      } else if (b == 0x15) {
        this->fail_attempt_("NAK during wakeup");
      }
      break;

    case CommState::WAIT_CMD_ACK_1:
      if (b == 0x10) {
        this->state_ = CommState::WAIT_CMD_ACK_2;
        this->state_deadline_ms_ = millis() + ACK_TIMEOUT_MS;
      } else if (b == 0x02) {
        // FHEM also accepts a lone 0x02 here.
        this->write_byte(0x10);
        this->frame_.clear();
        this->frame_dle_ = false;
        this->state_ = CommState::READ_FRAME;
        this->state_deadline_ms_ = millis() + FRAME_TIMEOUT_MS;
      } else if (b == 0x15) {
        this->fail_attempt_("NAK after command");
      }
      break;

    case CommState::WAIT_CMD_ACK_2:
      if (b == 0x02) {
        this->write_byte(0x10);
        this->frame_.clear();
        this->frame_dle_ = false;
        this->state_ = CommState::READ_FRAME;
        this->state_deadline_ms_ = millis() + FRAME_TIMEOUT_MS;
      } else if (b == 0x15) {
        this->fail_attempt_("NAK while waiting for STX");
      }
      break;

    case CommState::READ_FRAME:
      if (this->frame_.size() >= 512) {
        this->fail_attempt_("response exceeds 512 bytes");
        break;
      }
      if (this->frame_dle_) {
        if (b == 0x03) {
          this->frame_dle_ = false;
          this->complete_frame_();
        } else if (b == 0x10) {
          this->frame_.push_back(0x10);
          this->frame_dle_ = false;
        } else {
          this->frame_dle_ = false;
          this->fail_attempt_("invalid DLE escape in response");
        }
      } else if (b == 0x10) {
        this->frame_dle_ = true;
      } else {
        this->frame_.push_back(b);
      }
      break;

    default:
      break;
  }
}

void LWZ2Component::handle_timeout_() {
  this->timeouts_++;
  const char *where = "communication";
  if (this->state_ == CommState::WAIT_WAKE_ACK)
    where = "wakeup ACK";
  else if (this->state_ == CommState::WAIT_CMD_ACK_1)
    where = "command ACK";
  else if (this->state_ == CommState::WAIT_CMD_ACK_2)
    where = "command STX";
  else if (this->state_ == CommState::READ_FRAME)
    where = "response frame";
  this->fail_attempt_(std::string("timeout waiting for ") + where);
}

void LWZ2Component::fail_attempt_(const std::string &reason) {
  ESP_LOGW(TAG, "Command 0x%02X attempt %u failed: %s", this->current_command_, this->attempt_, reason.c_str());
  if (!sending_set_ && this->attempt_ < MAX_ATTEMPTS) {
    this->retries_++;
    this->attempt_++;
    this->state_ = CommState::RETRY_WAIT;
    this->retry_at_ms_ = millis() + RETRY_DELAY_MS;
    return;
  }
  this->finalize_failure_(reason);
}

void LWZ2Component::finalize_failure_(const std::string &reason) {
  const uint32_t now = millis();
  this->v03_schedule_result_(current_command_);
  manual_result_(current_command_, false);
  if (write_transaction_) write_failed_(reason);
  this->total_errors_++;
  this->consecutive_errors_++;
  this->last_error_message_ = reason;
  if (this->current_command_ == 0xFD) {
    // The firmware probe is retried every 60 s, at most FD_MAX_FAILURES times in a row.
    const bool again = ++this->fd_failures_ < FD_MAX_FAILURES;
    this->fd_retry_ = again;
    this->fd_retry_at_ms_ = now + FD_RETRY_MS;
    if (this->firmware_version_text_sensor_)
      this->firmware_version_text_sensor_->publish_state(again ?
          "unbekannt (FD-Abfrage fehlgeschlagen, neuer Versuch folgt)" :
          "unbekannt (FD-Abfrage fehlgeschlagen, aufgegeben; Button zum erneuten Lesen)");
  }
  this->state_ = CommState::IDLE;
  this->flush_rx_();

  uint32_t backoff = 1000;
  if (this->consecutive_errors_ >= 6)
    backoff = 30000;
  else if (this->consecutive_errors_ >= 3)
    backoff = 10000;
  this->next_allowed_request_ms_ = now + backoff;

  // Re-schedule the failed block after the backoff rather than immediately hammering the controller.
  switch (this->current_command_) {
    case 0x05: this->next_config_ms_ = now + this->config_interval_ms_; break;
    case 0xFD: break;
    case 0xFB: this->next_fb_ms_ = now + backoff; break;
    case 0xF4: this->next_f4_ms_ = now + backoff; break;
    case 0xE8: this->next_e8_ms_ = now + backoff; break;
    case 0x01: this->next_01_ms_ = now + backoff; break;
    case 0x09: this->next_09_ms_ = now + backoff; break;
    default: break;
  }

  if (this->last_error_text_sensor_ != nullptr)
    this->last_error_text_sensor_->publish_state(reason);
  if (this->communication_status_text_sensor_ != nullptr)
    this->communication_status_text_sensor_->publish_state(
        this->stale_published_ ? "disconnected" : (this->consecutive_errors_ >= 3 ? "degraded" : "warning"));
}

void LWZ2Component::complete_frame_() {
  // FHEM 2.x transport acknowledges the completed response with one DLE (0x10).
  // The next transaction starts with its own STX (0x02).
  this->write_byte(0x10);

  const std::vector<uint8_t> clean = this->deescape_2b18_(this->frame_);
  std::string reason;
  if (!this->validate_frame_(clean, reason)) {
    this->fail_attempt_(reason);
    return;
  }

  const bool was_write = write_transaction_;
  if (!sending_set_) {
    this->publish_raw_(this->current_command_, clean);
    this->parse_frame_(this->current_command_, clean);
  }
  this->mark_success_();
  if (was_write) write_response_(clean);
}

void LWZ2Component::mark_success_() {
  const uint32_t now = millis();
  this->v03_schedule_result_(current_command_);
  this->successes_++;
  this->last_success_any_ms_ = now;
  if (this->last_success_text_sensor_ != nullptr) {
    // Minute resolution: a text that changes every second would add one HA recorder row per second.
    const std::string text = "boot+" + std::to_string(now / 60000) + "min";
    if (text != last_success_text_) { last_success_text_ = text; this->last_success_text_sensor_->publish_state(text); }
  }
  if (this->current_command_ == 0x05 && this->config_updated_text_sensor_ != nullptr)
    this->config_updated_text_sensor_->publish_state("boot+" + std::to_string(now / 1000) + "s");
  this->consecutive_errors_ = 0;
  if (this->current_command_ == 0xFB) this->stale_published_ = false;
  this->last_error_message_ = "none";
  this->state_ = CommState::IDLE;
  this->next_allowed_request_ms_ = now + MIN_REQUEST_GAP_MS;
  manual_result_(current_command_, true);

  switch (this->current_command_) {
    case 0x05: this->next_config_ms_ = now + this->config_interval_ms_; break;
    case 0xFD: break;
    case 0xFB:
      this->last_fb_success_ms_ = now;
      this->next_fb_ms_ = now + this->effective_interval();
      break;
    case 0xF4:
      this->last_f4_success_ms_ = now;
      this->next_f4_ms_ = now + this->effective_interval();
      break;
    case 0xE8:
      this->last_e8_success_ms_ = now;
      this->next_e8_ms_ = now + this->effective_interval();
      break;
    case 0x01:
      this->last_01_success_ms_ = now;
      this->next_01_ms_ = now + this->config_interval_ms_;
      break;
    case 0x09:
      this->last_09_success_ms_ = now;
      this->next_09_ms_ = now + this->config_interval_ms_;
      break;
    default:
      break;
  }

  // A configuration response cannot make stale live data trustworthy.
  if (this->current_command_ == 0xFB) {
    if (this->communication_ok_binary_sensor_ != nullptr)
      this->communication_ok_binary_sensor_->publish_state(true);
    if (this->communication_status_text_sensor_ != nullptr)
      this->communication_status_text_sensor_->publish_state("connected");
  }
  if (this->last_error_text_sensor_ != nullptr)
    this->last_error_text_sensor_->publish_state("none");
}

std::string LWZ2Component::effective_interval_reason() const {
  const bool compressor = trigger_compressor_ && compressor_;
  const bool heating = trigger_heating_ && heating_;
  const bool dhw = trigger_dhw_ && dhw_;
  const bool fast = dynamic_enabled_ && (compressor || heating || dhw);
  const uint32_t chosen = fast ? dynamic_interval_ms_ : status_interval_ms_;
  std::string text = std::string(fast ? "Schnellintervall " : "Standardintervall ") + std::to_string(chosen / 1000) + " s";
  if (fast) {
    std::string why;
    if (compressor) why += "Verdichter";
    if (heating) why += std::string(why.empty() ? "" : ", ") + "Heizbetrieb";
    if (dhw) why += std::string(why.empty() ? "" : ", ") + "Warmwasser";
    text += " (" + why + ")";
  }
  return text;
}

uint32_t LWZ2Component::effective_interval() const {
  const bool active = (this->trigger_compressor_ && this->compressor_) ||
                      (this->trigger_heating_ && this->heating_) || (this->trigger_dhw_ && this->dhw_);
  const uint32_t interval = this->dynamic_enabled_ && active ? this->dynamic_interval_ms_ : this->status_interval_ms_;
  // No cap for the fan diagnosis: its freshness window follows the configured intervals instead.
  return interval;
}

void LWZ2Component::publish_diagnostics_() {
  if (this->successful_queries_sensor_) this->successful_queries_sensor_->publish_state(this->successes_);
  if (this->failed_queries_sensor_) this->failed_queries_sensor_->publish_state(this->total_errors_);
  if (this->timeouts_sensor_) this->timeouts_sensor_->publish_state(this->timeouts_);
  if (this->retries_sensor_) this->retries_sensor_->publish_state(this->retries_);
}

void LWZ2Component::reset_counters() {
  this->successes_ = this->total_errors_ = this->timeouts_ = this->retries_ = 0;
  this->publish_diagnostics_();
  ESP_LOGI(TAG, "Communication counters reset (recovery state retained)");
}

void LWZ2Component::reinitialize() {
  if (write_stage_ != WriteStage::NONE) finish_write_("cancelled by reinitialization; readback required");
  // Reload existing UART settings; no LWZ parameters are changed.
  this->state_ = CommState::IDLE;
  this->frame_.clear();
  this->frame_dle_ = false;
  this->attempt_ = 0;
  this->current_command_ = 0;
  this->state_deadline_ms_ = this->retry_at_ms_ = 0;
  this->flush_rx_();
  if (this->parent_ != nullptr) this->parent_->load_settings(false);
  this->consecutive_errors_ = 0;
  this->startup_ms_ = millis();
  this->last_fb_success_ms_ = 0;
  this->compressor_ = this->heating_ = this->dhw_ = false;
  // Reinitialization clears evidence, not the last displayed measurements.
  for (unsigned c = 0; c < 256; c++) {
    block_seen_[c] = false;
    block_stale_[c] = true;
  }
  v04_invalidate_(false);
  this->stale_published_ = false;
  if (this->communication_ok_binary_sensor_) this->communication_ok_binary_sensor_->publish_state(false);
  if (this->communication_status_text_sensor_) this->communication_status_text_sensor_->publish_state("reinitializing");
  this->reset_schedule_();
  this->config_pending_ = true;  // Fresh 05 after reinit; other blocks follow reset_schedule_().
  this->firmware_pending_ = true;
  v06_publish_();
  ESP_LOGI(TAG, "RS232 protocol reinitialized");
}

void LWZ2Component::flush_rx_() {
  uint8_t dummy;
  size_t budget = 1024;
  while (budget-- && this->available()) {
    if (!this->read_byte(&dummy)) break;
  }
}

std::vector<uint8_t> LWZ2Component::deescape_2b18_(const std::vector<uint8_t> &in) const {
  std::vector<uint8_t> out;
  out.reserve(in.size());
  for (size_t i = 0; i < in.size(); i++) {
    if (in[i] == 0x2B && i + 1 < in.size() && in[i + 1] == 0x18) {
      out.push_back(0x2B);
      i++;
    } else {
      out.push_back(in[i]);
    }
  }
  return out;
}

bool LWZ2Component::validate_frame_(const std::vector<uint8_t> &frame, std::string &reason) const {
  if (frame.size() < 4) {
    reason = "response too short";
    return false;
  }
  if (frame[0] != 0x01) {
    reason = "invalid response header";
    return false;
  }
  if (frame[1] != (sending_set_ ? 0x80 : 0x00)) {
    char tmp[48];
    std::snprintf(tmp, sizeof(tmp), "LWZ error response 0x%02X", frame[1]);
    reason = tmp;
    return false;
  }
  if (frame[3] != this->current_command_) {
    char tmp[64];
    std::snprintf(tmp, sizeof(tmp), "response command mismatch: got 0x%02X expected 0x%02X", frame[3], this->current_command_);
    reason = tmp;
    return false;
  }
  uint16_t sum = 0;
  for (size_t i = 0; i < frame.size(); i++) {
    if (i != 2)
      sum += frame[i];
  }
  if (static_cast<uint8_t>(sum & 0xFF) != frame[2]) {
    char tmp[64];
    std::snprintf(tmp, sizeof(tmp), "checksum mismatch: calc 0x%02X got 0x%02X",
                  static_cast<unsigned>(sum & 0xFF), frame[2]);
    reason = tmp;
    return false;
  }
  if (sending_set_) return true;
  // Reject checksum-valid but truncated payloads before publishing or counting success.
  size_t minimum = 0;
  switch (this->current_command_) {
    case 0xFB: minimum = 21; break;
    case 0x05: minimum = 4; break;
    case 0xFD: minimum = 2; break;
    case 0xF3: minimum = 18; break;
    case 0xF2: minimum = 6; break;
    case 0xF6: minimum = 18; break;
    case 0xEE: minimum = 19; break;
    case 0xFC: minimum = 9; break;
    case 0x17: minimum = 20; break;
    case 0x03: minimum = 10; break;
    case 0x06: minimum = 23; break;
    case 0x07: minimum = 10; break;
    case 0x08: minimum = 10; break;
    case 0x0A: minimum = 9; break;
    case 0x0B:
    case 0x0D: minimum = 12; break;
    case 0x0C: minimum = 6; break;
    case 0x0E: minimum = 2; break;
    case 0x10: minimum = 9; break;
    case 0xF4: minimum = this->hc1_layout_ == FirmwareProfile::FW_214J ? 37 : 34; break;
    case 0xE8: minimum = 22; break;
    case 0x01: minimum = this->uses_206_layout_() ? 12 : 6; break;
    case 0x09: minimum = 10; break;
    default: reason = "unsupported command"; return false;
  }
  if (frame.size() < 4 + minimum) {
    reason = "truncated payload";
    return false;
  }
  return true;
}

std::string LWZ2Component::frame_to_hex_(const std::vector<uint8_t> &frame) const {
  static const char HEX[] = "0123456789ABCDEF";
  std::string s;
  s.reserve(frame.size() * 2);
  for (uint8_t b : frame) {
    s.push_back(HEX[(b >> 4) & 0x0F]);
    s.push_back(HEX[b & 0x0F]);
  }
  return s;
}

void LWZ2Component::publish_raw_(uint8_t command, const std::vector<uint8_t> &frame) {
  const std::string raw = this->frame_to_hex_(frame);
  ESP_LOGV(TAG, "RX 0x%02X: %s", command, raw.c_str());
  text_sensor::TextSensor *target = nullptr;
  if (command == 0xFB) target = this->raw_fb_text_sensor_;
  else if (command == 0xF4) target = this->raw_f4_text_sensor_;
  else if (command == 0xE8) target = this->raw_e8_text_sensor_;
  else if (command == 0x01) target = this->raw_01_text_sensor_;
  else if (command == 0x09) target = this->raw_09_text_sensor_;
  if (target != nullptr)
    target->publish_state(raw);
}

void LWZ2Component::parse_frame_(uint8_t command, const std::vector<uint8_t> &frame) {
  if (frame.size() <= 4)
    return;
  const uint8_t *data = frame.data() + 4;
  const size_t len = frame.size() - 4;
  block_success_[command] = millis();
  block_seen_[command] = true;
  block_stale_[command] = false;
  parameters_parse_(command, data, len);
  parse_selected_(command, data, len);
  v04_parse_(command, data, len);
  if (command == 0x17) {
    static const uint8_t offsets[]{0, 2, 6, 8};
    for (unsigned i = 0; i < 4; i++) if (setpoints_[i])
      setpoints_[i]->publish_state(len >= offsets[i] + 2 ? be16u_(data + offsets[i]) / 10.0f : NAN);
  }

  if (command == 0x05) {
    profiles_read_(data, len);
    for (unsigned i = 0; i < 3; i++) if (heating_curve_[i]) {
      const size_t offset = i * 2;
      const float value = i == 2 ? (len > 4 ? data[4] / 10.0f : NAN) :
          (len >= offset + 2 ? be16u_(data + offset) / 10.0f : NAN);
      heating_curve_[i]->publish_state(value);
    }
    if (this->hc1_gradient_sensor_) this->hc1_gradient_sensor_->publish_state(be16u_(data) / 10.0f);
    if (this->hc1_low_end_sensor_) this->hc1_low_end_sensor_->publish_state(be16u_(data + 2) / 10.0f);
  }
  // Staged values stay visible until written or discarded; the batch readback shows the device.
  if (!(batch_block_ && write_stage_ == WriteStage::VERIFY && command == write_command_))
    staged_republish_(command);
  if (command == 0xFD) {
    // FHEM FDfirm/hexdate: unsigned BE integer, decimal /100 and %100 (not BCD).
    // Exactly two bytes and 01.00..09.99 are a software plausibility policy,
    // not a verified list of all manufacturer versions or a layout detector.
    const unsigned version = len == 2 ? be16u_(data) : 0;
    std::string value = "unbekannt (unerwartete FD-Antwortlaenge)";
    if (len == 2) {
      char text[80];
      if (version >= 100 && version <= 999)
        std::snprintf(text, sizeof(text), "%02u.%02u", version / 100, version % 100);
      else
        std::snprintf(text, sizeof(text), "unbekannt (unplausible FD-Antwort 0x%04X)", version);
      value = text;
    }
    if (this->firmware_version_text_sensor_) this->firmware_version_text_sensor_->publish_state(value);
  } else if (command == 0xFB) this->parse_fb_(data, len);
  else if (command == 0xF4) this->parse_f4_(data, len);
  else if (command == 0xE8) this->parse_e8_(data, len);
  else if (command == 0x01) this->parse_01_(data, len);
  else if (command == 0x09) this->parse_09_(data, len);
  else if (command >= 0x0B && command <= 0x0D) publish_weekly_program_(command, data, len);
  v06_publish_();
}

void LWZ2Component::publish_weekly_program_(uint8_t command, const uint8_t *data, size_t len) {
  const auto &entities = WEEKLY_PROGRAMS[command - FIRST_WEEKLY_PROGRAM_COMMAND];
  static constexpr const char *DAYS[]{"Mo", "Di", "Mi", "Do", "Fr", "Sa", "So"};
  auto format_time = [](unsigned value) -> std::string {
    // FHEM hex2time decodes a big-endian integer containing decimal HHMM.
    const unsigned hour = value / 100;
    const unsigned minute = value % 100;
    if (hour >= 24 || minute >= 60) return "unbekannt";
    char time[6];
    std::snprintf(time, sizeof(time), "%02u:%02u", hour, minute);
    return time;
  };
  const char *keys[]{entities.first, entities.second};
  for (size_t slot = 0; slot < 2 && keys[slot]; slot++) {
    const size_t offset = slot * 6;
    if (len < offset + 6) {
      v04_publish_text_(keys[slot], "Nicht verfügbar");
      continue;
    }
    const uint8_t *entry = data + offset;
    const char *enabled = entry[5] == 1 ? "Aktiviert" : entry[5] == 0 ? "Deaktiviert" : "Aktivierung unbekannt";
    std::string days;
    for (size_t day = 0; day < 7; day++) {
      if ((entry[4] & (1u << day)) == 0) continue;
      if (!days.empty()) days += ", ";
      days += DAYS[day];
    }
    v04_publish_text_(keys[slot], std::string(enabled) + " | " + format_time(be16u_(entry)) + "–" +
        format_time(be16u_(entry + 2)) + " | " + (days.empty() ? "Keine Wochentage" : days));
  }
}

void LWZ2Component::parse_fb_(const uint8_t *d, size_t len) {
#define PUB_TEMP(member, offset) do { if (member##_sensor_ != nullptr) member##_sensor_->publish_state(len >= (offset) + 2 ? temp10_(d + (offset)) : NAN); } while (0)
  PUB_TEMP(outside_temperature, 2);
  PUB_TEMP(flow_temperature, 4);
  PUB_TEMP(return_temperature, 6);
  PUB_TEMP(hot_gas_temperature, 8);
  PUB_TEMP(dhw_temperature, 10);
  PUB_TEMP(flow_temperature_hc2, 12);
  PUB_TEMP(inside_temperature, 14);
  PUB_TEMP(evaporator_temperature, 16);
  PUB_TEMP(condenser_temperature, 18);
#undef PUB_TEMP

  if (len > 20) {
    const uint8_t upper = (d[20] >> 4) & 0x0F;
    const uint8_t lower = d[20] & 0x0F;
    const bool compressor = upper & 0x01;
    const bool booster1 = upper & 0x02;
    const bool solar = this->uses_206_layout_() ? false : (upper & 0x04);
    const bool booster2 = this->uses_206_layout_() ? (upper & 0x04) : (upper & 0x08);
    const bool heating_pump = lower & 0x01;
    const bool dhw_pump = lower & 0x02;
    const bool diverter = lower & 0x04;
    const bool heat_pipe = lower & 0x08;
    this->publish_status_bits_(compressor, heating_pump, dhw_pump, solar, booster1, booster2, diverter, heat_pipe);
    // Reference variant FHEM FBglob (generic, docs/references/fhem/00_THZ.pm): same byte, other bit assignment.
    this->publish_generic_valve_bits_(lower & 0x08, lower & 0x04, lower & 0x01, lower & 0x02);
  }

  if (this->exhaust_fan_power_sensor_ != nullptr)
    this->exhaust_fan_power_sensor_->publish_state(len > 22 ? d[22] : NAN);
  if (this->supply_fan_power_sensor_ != nullptr)
    this->supply_fan_power_sensor_->publish_state(len > 23 ? d[23] : NAN);
  if (this->main_fan_power_sensor_ != nullptr)
    this->main_fan_power_sensor_->publish_state(len > 24 ? static_cast<float>(d[24]) / 2.55f : NAN);
  if (this->exhaust_fan_speed_percent_sensor_ != nullptr)
    this->exhaust_fan_speed_percent_sensor_->publish_state(len > 26 ? d[26] : NAN);
  if (this->supply_fan_speed_percent_sensor_ != nullptr)
    this->supply_fan_speed_percent_sensor_->publish_state(len > 27 ? d[27] : NAN);
  if (this->main_fan_speed_percent_sensor_ != nullptr)
    this->main_fan_speed_percent_sensor_->publish_state(len > 28 ? d[28] : NAN);
}

void LWZ2Component::parse_f4_(const uint8_t *d, size_t len) {
  // Selected F4 fields are published by parse_selected_ with their own keys.
  // FB remains the only publisher of common temperatures and actuator states.
}

void LWZ2Component::parse_e8_(const uint8_t *d, size_t len) {
  if (this->supply_fan_speed_sensor_ != nullptr)
    this->supply_fan_speed_sensor_->publish_state(this->firmware_ != FirmwareProfile::FW_216 && len >= 12 ? be16u_(d + 10) : NAN);
  if (this->exhaust_fan_speed_sensor_ != nullptr)
    this->exhaust_fan_speed_sensor_->publish_state(this->firmware_ != FirmwareProfile::FW_216 && len >= 14 ? be16u_(d + 12) : NAN);
  if (len >= 16 && this->supply_fan_airflow_set_sensor_ != nullptr)
    this->supply_fan_airflow_set_sensor_->publish_state(be16u_(d + 14));
  if (len >= 18 && this->exhaust_fan_airflow_set_sensor_ != nullptr)
    this->exhaust_fan_airflow_set_sensor_->publish_state(be16u_(d + 16));
  if (this->supply_fan_speed_target_sensor_ != nullptr)
    this->supply_fan_speed_target_sensor_->publish_state(this->firmware_ != FirmwareProfile::FW_216 && len >= 20 ? be16u_(d + 18) : NAN);
  if (this->exhaust_fan_speed_target_sensor_ != nullptr)
    this->exhaust_fan_speed_target_sensor_->publish_state(this->firmware_ != FirmwareProfile::FW_216 && len >= 22 ? be16u_(d + 20) : NAN);
}

void LWZ2Component::parse_01_(const uint8_t *d, size_t len) {
  if (this->uses_206_layout_()) {
    if (len >= 2 && this->supply_stage1_airflow_sensor_ != nullptr) this->supply_stage1_airflow_sensor_->publish_state(be16u_(d + 0));
    if (len >= 4 && this->supply_stage2_airflow_sensor_ != nullptr) this->supply_stage2_airflow_sensor_->publish_state(be16u_(d + 2));
    if (len >= 6 && this->supply_stage3_airflow_sensor_ != nullptr) this->supply_stage3_airflow_sensor_->publish_state(be16u_(d + 4));
    if (len >= 8 && this->exhaust_stage1_airflow_sensor_ != nullptr) this->exhaust_stage1_airflow_sensor_->publish_state(be16u_(d + 6));
    if (len >= 10 && this->exhaust_stage2_airflow_sensor_ != nullptr) this->exhaust_stage2_airflow_sensor_->publish_state(be16u_(d + 8));
    if (len >= 12 && this->exhaust_stage3_airflow_sensor_ != nullptr) this->exhaust_stage3_airflow_sensor_->publish_state(be16u_(d + 10));
  } else {
    if (len >= 1 && this->supply_stage1_airflow_sensor_ != nullptr) this->supply_stage1_airflow_sensor_->publish_state(d[0]);
    if (len >= 2 && this->supply_stage2_airflow_sensor_ != nullptr) this->supply_stage2_airflow_sensor_->publish_state(d[1]);
    if (len >= 3 && this->supply_stage3_airflow_sensor_ != nullptr) this->supply_stage3_airflow_sensor_->publish_state(d[2]);
    if (len >= 4 && this->exhaust_stage1_airflow_sensor_ != nullptr) this->exhaust_stage1_airflow_sensor_->publish_state(d[3]);
    if (len >= 5 && this->exhaust_stage2_airflow_sensor_ != nullptr) this->exhaust_stage2_airflow_sensor_->publish_state(d[4]);
    if (len >= 6 && this->exhaust_stage3_airflow_sensor_ != nullptr) this->exhaust_stage3_airflow_sensor_->publish_state(d[5]);
  }
}

void LWZ2Component::parse_09_(const uint8_t *d, size_t len) {
  if (len >= 2 && this->operating_hours_1_sensor_ != nullptr) this->operating_hours_1_sensor_->publish_state(be16u_(d + 0));
  if (len >= 4 && this->operating_hours_2_sensor_ != nullptr) this->operating_hours_2_sensor_->publish_state(be16u_(d + 2));
  if (len >= 6 && this->heating_hours_sensor_ != nullptr) this->heating_hours_sensor_->publish_state(be16u_(d + 4));
  if (len >= 8 && this->dhw_hours_sensor_ != nullptr) this->dhw_hours_sensor_->publish_state(be16u_(d + 6));
  if (len >= 10 && this->cooling_hours_sensor_ != nullptr) this->cooling_hours_sensor_->publish_state(be16u_(d + 8));
}

void LWZ2Component::publish_generic_valve_bits_(bool diverter, bool heat_pipe, bool mixer_open, bool mixer_closed) {
  if (this->diverter_valve_generic_binary_sensor_ != nullptr)
    this->diverter_valve_generic_binary_sensor_->publish_state(diverter);
  if (this->heat_pipe_valve_generic_binary_sensor_ != nullptr)
    this->heat_pipe_valve_generic_binary_sensor_->publish_state(heat_pipe);
  if (this->mixer_open_generic_binary_sensor_ != nullptr)
    this->mixer_open_generic_binary_sensor_->publish_state(mixer_open);
  if (this->mixer_closed_generic_binary_sensor_ != nullptr)
    this->mixer_closed_generic_binary_sensor_->publish_state(mixer_closed);
}

void LWZ2Component::publish_status_bits_(bool compressor, bool heating_pump, bool dhw_pump, bool solar_pump,
                                         bool booster1, bool booster2, bool diverter, bool heat_pipe) {
  const uint32_t previous_interval = this->effective_interval();
  this->compressor_ = compressor;
  this->heating_ = heating_pump;
  this->dhw_ = dhw_pump;
  if (this->effective_interval() != previous_interval)
    this->next_fb_ms_ = millis() + this->effective_interval();
  if (this->compressor_binary_sensor_ != nullptr) this->compressor_binary_sensor_->publish_state(compressor);
  if (this->heating_circuit_pump_binary_sensor_ != nullptr) this->heating_circuit_pump_binary_sensor_->publish_state(heating_pump);
  if (this->dhw_pump_binary_sensor_ != nullptr) this->dhw_pump_binary_sensor_->publish_state(dhw_pump);
  // FHEM marks solarPump in FBglob206 as n.a.; don't invent a state for 2.06.
  if (!this->uses_206_layout_() && this->solar_pump_binary_sensor_ != nullptr)
    this->solar_pump_binary_sensor_->publish_state(solar_pump);
  if (this->booster_stage1_binary_sensor_ != nullptr) this->booster_stage1_binary_sensor_->publish_state(booster1);
  if (this->booster_stage2_binary_sensor_ != nullptr) this->booster_stage2_binary_sensor_->publish_state(booster2);
  if (this->diverter_valve_binary_sensor_ != nullptr) this->diverter_valve_binary_sensor_->publish_state(diverter);
  if (this->heat_pipe_valve_binary_sensor_ != nullptr) this->heat_pipe_valve_binary_sensor_->publish_state(heat_pipe);

  // Read-only semantic states: for these 2.x profiles the circuit pumps are the least ambiguous source.
  if (this->heating_active_binary_sensor_ != nullptr) this->heating_active_binary_sensor_->publish_state(heating_pump);
  if (this->dhw_active_binary_sensor_ != nullptr) this->dhw_active_binary_sensor_->publish_state(dhw_pump);
}

void LWZ2Component::update_communication_state_() {
  const uint32_t now = millis();
  const uint32_t threshold = std::max(this->stale_after_ms_, this->effective_interval() * 3);
  const uint32_t reference = this->last_fb_success_ms_ == 0 ? this->startup_ms_ : this->last_fb_success_ms_;
  if ((now - reference) > threshold) {
    if (!this->stale_published_) {
      this->stale_published_ = true;
      if (this->communication_ok_binary_sensor_ != nullptr)
        this->communication_ok_binary_sensor_->publish_state(false);
      if (this->communication_status_text_sensor_ != nullptr)
        this->communication_status_text_sensor_->publish_state("disconnected");
      // Keep displayed values; freshness is exposed independently.
    }
  }
}

void LWZ2Component::publish_stale_numeric_states_() {
#define INVALIDATE_NUMERIC(name) do { if (name##_sensor_ != nullptr) name##_sensor_->publish_state(NAN); } while (0)
  INVALIDATE_NUMERIC(outside_temperature);
  INVALIDATE_NUMERIC(flow_temperature);
  INVALIDATE_NUMERIC(return_temperature);
  INVALIDATE_NUMERIC(hot_gas_temperature);
  INVALIDATE_NUMERIC(dhw_temperature);
  INVALIDATE_NUMERIC(flow_temperature_hc2);
  INVALIDATE_NUMERIC(inside_temperature);
  INVALIDATE_NUMERIC(evaporator_temperature);
  INVALIDATE_NUMERIC(condenser_temperature);
  INVALIDATE_NUMERIC(supply_fan_power);
  INVALIDATE_NUMERIC(exhaust_fan_power);
  INVALIDATE_NUMERIC(main_fan_power);
  INVALIDATE_NUMERIC(supply_fan_speed_percent);
  INVALIDATE_NUMERIC(exhaust_fan_speed_percent);
  INVALIDATE_NUMERIC(main_fan_speed_percent);
  INVALIDATE_NUMERIC(supply_fan_speed);
  INVALIDATE_NUMERIC(exhaust_fan_speed);
  INVALIDATE_NUMERIC(supply_fan_airflow_set);
  INVALIDATE_NUMERIC(exhaust_fan_airflow_set);
  INVALIDATE_NUMERIC(supply_fan_speed_target);
  INVALIDATE_NUMERIC(exhaust_fan_speed_target);
#undef INVALIDATE_NUMERIC
}

uint32_t LWZ2Component::live_age_ms_() const {
  // Three slow-interval periods (or the configured minimum) so one missed poll is not a data gap.
  return std::max({diagnostic_max_age_ms_, stale_after_ms_,
                   std::max(status_interval_ms_, dynamic_interval_ms_) * 3});
}

uint32_t LWZ2Component::parameter_age_ms_() const {
  return std::max(stale_after_ms_, config_interval_ms_ * 3);
}

void LWZ2Component::reschedule_live_() {
  // A shorter interval pulls the next live polls forward; a longer one takes effect after them.
  const uint32_t interval = effective_interval();
  auto pull = [&](uint32_t &due, uint8_t command) {
    if (!block_seen_[command]) return;
    const uint32_t target = block_success_[command] + interval;
    if (static_cast<int32_t>(target - due) < 0) due = target;
  };
  next_fb_ms_ = last_fb_success_ms_ + interval;
  pull(next_f4_ms_, 0xF4);
  pull(next_e8_ms_, 0xE8);
  pull(v04_due_[0], 0xF2);
  pull(v04_due_[1], 0xF6);
  pull(v03_due_[0], 0xF3);
  pull(v03_due_[1], 0xEE);
}

void LWZ2Component::manual_add_(uint8_t command) {
  if (manual_pending_[command]) return;
  manual_pending_[command] = true;
  manual_total_++;
}

void LWZ2Component::refresh_config() {
  if (manual_done_ >= manual_total_) { manual_total_ = manual_done_ = 0; manual_failed_.clear(); }
  manual_add_(0x05);
}

void LWZ2Component::refresh_parameters() {
  if (manual_done_ >= manual_total_) { manual_total_ = manual_done_ = 0; manual_failed_.clear(); }
  for (uint8_t command : {0x05, 0x17, 0x09}) manual_add_(command);
  if (low_priority_01_wanted_()) manual_add_(0x01);
  if (parameters_enabled_)
    for (uint8_t command : PARAMETER_COMMANDS)
      if (command != 0x08 || device_model_ == "SOL") manual_add_(command);
  for (unsigned i = 0; i < 3; i++) {
    const auto &entities = WEEKLY_PROGRAMS[i];
    if (v04_text_.count(entities.first) || (entities.second && v04_text_.count(entities.second)) ||
        v04_binary_.count(entities.fresh))
      manual_add_(FIRST_WEEKLY_PROGRAM_COMMAND + i);
  }
}

void LWZ2Component::refresh_measurements() {
  if (manual_done_ >= manual_total_) { manual_total_ = manual_done_ = 0; manual_failed_.clear(); }
  for (uint8_t command : {0xFB, 0xF3, 0xF4, 0xE8, 0xF2, 0xF6, 0xEE, 0xFC}) manual_add_(command);
}

bool LWZ2Component::manual_schedule_() {
  if (manual_done_ >= manual_total_) return false;
  static constexpr uint8_t ORDER[]{0xFB, 0xF2, 0xF6, 0xF3, 0xEE, 0xF4, 0xE8, 0xFC, 0x05, 0x17, 0x01, 0x09,
                                   0x03, 0x06, 0x07, 0x08, 0x0A, 0x0E, 0x10, 0x0B, 0x0C, 0x0D};
  for (uint8_t command : ORDER) {
    if (!manual_pending_[command]) continue;
    start_transaction_(command);
    return true;
  }
  return false;
}

void LWZ2Component::manual_result_(uint8_t command, bool ok) {
  if (!manual_pending_[command]) return;
  manual_pending_[command] = false;
  manual_done_++;
  if (!ok) {
    char hex[4];
    std::snprintf(hex, sizeof(hex), "%02X", command);
    manual_failed_ += std::string(manual_failed_.empty() ? "" : ", ") + hex;
  }
}

std::string LWZ2Component::manual_refresh_status() const {
  if (manual_total_ == 0) return "keine manuelle Aktualisierung";
  const std::string progress = std::to_string(manual_done_) + "/" + std::to_string(manual_total_);
  if (manual_done_ < manual_total_) return "laeuft: " + progress + " Bloecke gelesen";
  if (manual_failed_.empty()) return "fertig: " + progress + " Bloecke gelesen";
  return "fertig: " + progress + "; fehlgeschlagen: " + manual_failed_;
}

uint32_t LWZ2Component::block_max_age_(uint8_t command) const {
  if (command == 0xFC) return std::max(stale_after_ms_, CLOCK_INTERVAL_MS * 3);
  if ((command >= 0x0B && command <= 0x0D) || command == 0x05 || command == 0x17 || command == 0x01 ||
      command == 0x09 || command == 0x03 || command == 0x06 || command == 0x07 || command == 0x08 ||
      command == 0x0A || command == 0x0E || command == 0x10)
    return parameter_age_ms_();
  // FB, F3, F4, E8, F2, F6, EE: live operating data.
  return live_age_ms_();
}

bool LWZ2Component::block_fresh_(uint8_t command) const {
  return block_seen_[command] && !block_stale_[command] &&
      millis() - block_success_[command] <= block_max_age_(command);
}

void LWZ2Component::v06_publish_() {
  parameters_publish_();
  const uint32_t now = millis();
  auto binary = [&](const char *key, bool value) {
    auto it = v04_binary_.find(key);
    if (it != v04_binary_.end()) it->second->publish_state(value);
  };
  std::string quality;
  for (uint8_t c : {0xFB, 0xF3, 0xF4, 0xE8, 0x09, 0xEE, 0xFC, 0x17, 0x05, 0xF2, 0xF6}) {
    char code[4]; std::snprintf(code, sizeof(code), "%02X", c);
    if (!quality.empty()) quality += "; ";
    quality += code;
    quality += "=";
    // No age in seconds: a counting value would change the state every second (HA recorder bloat).
    quality += !block_seen_[c] ? "fehlt" : block_fresh_(c) ? "frisch" : "veraltet";
    binary((std::string("block_") + code + "_fresh").c_str(), block_fresh_(c));
  }
  for (unsigned i = 0; i < 3; i++)
    binary(WEEKLY_PROGRAMS[i].fresh, block_fresh_(FIRST_WEEKLY_PROGRAM_COMMAND + i));
  if (quality != data_quality_last_) { data_quality_last_ = quality; v04_publish_text_("data_quality", quality); }
  // Require a recent FB observation as well as F2. Held compressor state is display-only.
  const bool live = block_fresh_(0xFB) && now - block_success_[0xFB] <= live_age_ms_();
  const bool control = block_fresh_(0xF2);
  std::string status = !live ? "Verdichterstatus fehlt/veraltet" :
      !control ? "F2 fehlt/veraltet" : "frisch; FHEM-Zuordnung vorlaeufig";
  bool classified = false;
  if (live && !compressor_) {
    v04_publish_text_("compressor_purpose", "Aus");
    status = "frischer Verdichterstatus";
    classified = true;
  } else if (live && control) {
    std::string purpose = "Nicht eindeutig zuordenbar";
    // Two matching request bytes avoid attributing a transitional/contradictory snapshot.
    if (heat_request_ == heat_request2_) {
      if (heat_request_ == 0) { purpose = "Warmwasser (vorlaeufig)"; classified = true; }
      else if (heat_request_ == 2) { purpose = "Heizung (vorlaeufig)"; classified = true; }
      else if (heat_request_ == 6) { purpose = "Abtauen (vorlaeufig)"; classified = true; }
    }
    v04_publish_text_("compressor_purpose", purpose);
    if (!classified) status = "frisch; Anforderung unbekannt oder widerspruechlich";
  }
  binary("compressor_purpose_valid", classified);
  v04_publish_text_("compressor_purpose_data_status", status);
  if (control) {
    // Stage interpretation is only supported for SOL, and describes requests, not heat delivery.
    std::string demand = "Nicht zugeordnet (Modell unbekannt/i)";
    if (device_model_ == "SOL") {
      const bool known = requested_hc_ >= 0 && requested_hc_ <= 5 && requested_dhw_ >= 0 && requested_dhw_ <= 3;
      demand = !known ? "Unbekannte Anforderungscodes" :
          requested_hc_ > 0 && requested_dhw_ > 0 ? "Heizung und Warmwasser angefordert" :
          requested_hc_ > 0 ? "Nur Heizung angefordert" : requested_dhw_ > 0 ? "Nur Warmwasser angefordert" : "Keine Anforderung";
    }
    v04_publish_text_("simultaneous_demand", demand);
  }
  publish_defrost_state_();
}

void LWZ2Component::publish_defrost_state_() {
  const bool fresh = block_fresh_(0xF2);
  const bool present = defrost_evaporator_raw_ >= 0;
  const bool known = defrost_evaporator_raw_ == 0x10 || defrost_evaporator_raw_ == 0x30;
  auto valid = v04_binary_.find("defrost_evaporator_valid");
  if (valid != v04_binary_.end()) valid->second->publish_state(fresh && present && known);
  if (!fresh || !present) {
    // Missing observations never turn a retained ON into OFF.
    v04_publish_text_("defrost_evaporator_data_status", !fresh ?
        "F2 fehlt/veraltet; letzte Anzeige unbestaetigt" : "F2 frisch; Abtau-Rohbyte fehlt; letzte Anzeige unbestaetigt");
    v04_publish_text_("defrost_request_comparison", "Nicht vergleichbar: Abtauquelle fehlt/veraltet");
    return;
  }
  char code[8]; std::snprintf(code, sizeof(code), "0x%02X", unsigned(defrost_evaporator_raw_));
  v04_publish_text_("defrost_evaporator_data_status", std::string("F2 frisch; Rohbyte ") + code +
      (known ? "; FHEM-Zuordnung vorlaeufig" : "; unbekannter Code"));
  auto active = v04_binary_.find("defrost_evaporator_active");
  if (!known) {
    if (active != v04_binary_.end()) active->second->invalidate_state();
    v04_publish_text_("defrost_evaporator_status", std::string("Unbekannt (F2 ") + code + ")");
    v04_publish_text_("defrost_request_comparison", "Nicht vergleichbar: unbekannter Abtaucode");
    return;
  }
  const bool defrost = defrost_evaporator_raw_ == 0x30;
  if (active != v04_binary_.end()) active->second->publish_state(defrost);
  v04_publish_text_("defrost_evaporator_status", defrost ?
      "Ja" : "Nein");
  // This comparison is diagnostic only; a fresh direct code remains independently valid.
  const bool request_known = heat_request_ == 0 || heat_request_ == 2 || heat_request_ == 5 || heat_request_ == 6;
  std::string comparison;
  if (heat_request_ != heat_request2_) comparison = "Widerspruch zwischen heatRequest und heatRequest2";
  else if (!request_known) comparison = "Nicht vergleichbar: unbekannter Anforderungscode";
  else if (defrost == (heat_request_ == 6)) comparison = "Stimmig mit Betriebsanforderung";
  else comparison = defrost ? "Widerspruch: Abtauzustand Ein, keine Abtauanforderung" :
      "Widerspruch: Abtauzustand Aus, Abtauanforderung aktiv";
  v04_publish_text_("defrost_request_comparison", comparison);
}

int16_t LWZ2Component::be16s_(const uint8_t *p) {
  return static_cast<int16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}

uint16_t LWZ2Component::be16u_(const uint8_t *p) {
  return static_cast<uint16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}

float LWZ2Component::temp10_(const uint8_t *p) {
  return static_cast<float>(be16s_(p)) / 10.0f;
}

}  // namespace esphome::lwz2
