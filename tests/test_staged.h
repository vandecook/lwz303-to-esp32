// 0.10.0: number entities only stage changes; one button writes them block by block.
void staged_tests() {
  struct Staged : Test {
    using LWZ2Component::WriteStage;
    using LWZ2Component::write_stage_;
    using LWZ2Component::write_command_;
    using LWZ2Component::write_expected_;
    using LWZ2Component::write_response_;
    using LWZ2Component::write_failed_;
    using LWZ2Component::staged_;
    using LWZ2Component::batch_active_;
  };
  auto setup = [](Staged &t, text_sensor::TextSensor &status, LWZSetpointNumber &day, LWZFanStageNumber &fan,
                  LWZParameterNumber &p3, LWZHeatingCurveNumber &gradient, LWZHeatingCurveNumber &low) {
    t.set_parameter_overview(true); t.set_firmware("2.16"); t.set_device_model("SOL");
    t.set_write_status_text_sensor(&status);
    day.set_parent(&t, 0); t.set_setpoint_number(0, &day);
    fan.set_parent(&t, 0); t.set_fan_stage_number(0, &fan);
    p3.set_parent(&t, 3); t.set_parameter_number(3, &p3);
    gradient.set_parent(&t, 0); t.set_heating_curve_number(0, &gradient);
    low.set_parent(&t, 1); t.set_heating_curve_number(1, &low);
  };
  std::vector<uint8_t> b17(20, 0);
  b17[0] = 0; b17[1] = 210;   // P1 21.0
  b17[4] = 0; b17[5] = 200;   // P3 20.0
  b17[12] = 1;                // P7 1
  b17[19] = 0x2b;             // retained neighbour (escaping byte)
  std::vector<uint8_t> b05(22, 0x10);
  b05[0] = 0; b05[1] = 4;     // P13 0.4
  b05[2] = 0; b05[3] = 25;    // P14 2.5
  {
    Staged t; text_sensor::TextSensor status;
    LWZSetpointNumber day; LWZFanStageNumber fan; LWZParameterNumber p3;
    LWZHeatingCurveNumber gradient, low;
    setup(t, status, day, fan, p3, gradient, low);
    t.parse_frame_(0x17, frame(0x17, b17)); t.parse_frame_(0x05, frame(0x05, b05));
    assert(day.state == 21.0f && fan.state == 1 && p3.state == 20.0f);
    number::Number *n = &day;
    n->control(21.1f);  // Permission starts off: nothing staged, display unchanged.
    assert(t.staged_.empty() && day.state == 21.0f && status.state.find("rejected:") == 0);
    t.set_writes_enabled(true);
    // Several steps in a row are possible now; nothing goes to the LWZ yet.
    for (float v : {21.1f, 21.2f, 21.3f}) n->control(v);
    static_cast<number::Number *>(&fan)->control(2);
    static_cast<number::Number *>(&p3)->control(20.5f);
    static_cast<number::Number *>(&gradient)->control(0.6f);
    static_cast<number::Number *>(&low)->control(3.0f);
    static_cast<number::Number *>(&low)->control(2.5f);  // Changed back: no longer staged.
    static_cast<number::Number *>(&fan)->control(4);     // Out of range: rejected, previous stage kept.
    assert(t.write_stage_ == Staged::WriteStage::NONE && t.tx.empty());
    assert(t.staged_.size() == 4 && std::abs(t.staged_[1] - 21.3f) < 0.001f && t.staged_[7] == 2);
    assert(std::abs(day.state - 21.3f) < 0.001f && fan.state == 2 && low.state == 2.5f);
    assert(t.staged_summary() == "4 geaendert: P1=21.3, P3=20.5, P7=2, P13=0.6");
    // Routine polls do not overwrite staged values.
    t.parse_frame_(0x17, frame(0x17, b17));
    assert(std::abs(day.state - 21.3f) < 0.001f && fan.state == 2 && std::abs(p3.state - 20.5f) < 0.001f);
    // Commit: block 17 first (lowest P number), all three staged fields in one SET.
    assert(t.commit_staged() && t.write_stage_ == Staged::WriteStage::READ && t.write_command_ == 0x17);
    n->control(21.4f);  // No staging while the batch runs.
    assert(std::abs(t.staged_[1] - 21.3f) < 0.001f);
    t.write_response_(frame(0x17, b17));
    auto want17 = b17; want17[1] = 213; want17[5] = 205; want17[12] = 2;
    assert(t.write_stage_ == Staged::WriteStage::SET && t.write_expected_ == want17);
    t.write_response_(frame(0x17, {}));
    assert(t.write_stage_ == Staged::WriteStage::VERIFY);
    t.write_response_(frame(0x17, want17));
    // Next block follows directly.
    assert(t.write_stage_ == Staged::WriteStage::READ && t.write_command_ == 0x05 && t.staged_.size() == 1);
    t.write_response_(frame(0x05, b05));
    auto want05 = b05; want05[1] = 6;
    assert(t.write_stage_ == Staged::WriteStage::SET && t.write_expected_ == want05);
    t.write_response_(frame(0x05, {}));
    t.write_response_(frame(0x05, want05));
    assert(t.write_stage_ == Staged::WriteStage::NONE && t.staged_.empty() && !t.batch_active_);
    assert(status.state == "verified: staged changes written (2 block(s) set, 0 already matching)");
    assert(t.staged_summary() == "keine");
    assert(!t.commit_staged() && status.state.find("rejected:") == 0);
    assert(t.tx.empty());
  }
  {
    // Device already holds the value: no SET. Failed readback: block dropped, batch stops, rest kept.
    Staged t; text_sensor::TextSensor status;
    LWZSetpointNumber day; LWZFanStageNumber fan; LWZParameterNumber p3;
    LWZHeatingCurveNumber gradient, low;
    setup(t, status, day, fan, p3, gradient, low);
    t.parse_frame_(0x17, frame(0x17, b17)); t.parse_frame_(0x05, frame(0x05, b05));
    t.set_writes_enabled(true);
    static_cast<number::Number *>(&gradient)->control(0.5f);
    assert(t.commit_staged());
    auto already = b05; already[1] = 5;
    t.write_response_(frame(0x05, already));
    assert(t.write_stage_ == Staged::WriteStage::NONE && t.staged_.empty());
    assert(status.state == "verified: staged changes written (0 block(s) set, 1 already matching)");

    static_cast<number::Number *>(&day)->control(22.0f);
    static_cast<number::Number *>(&gradient)->control(0.7f);
    assert(t.commit_staged() && t.write_command_ == 0x17);
    t.write_response_(frame(0x17, b17));
    t.write_failed_("lost SET ACK");  // Never resent; readback decides.
    assert(t.write_stage_ == Staged::WriteStage::VERIFY);
    t.parse_frame_(0x17, frame(0x17, b17));  // Readback shows the device value.
    t.write_response_(frame(0x17, b17));
    assert(t.write_stage_ == Staged::WriteStage::NONE && !t.batch_active_);
    assert(status.state.find("FAILED:") == 0 && status.state.find("1 staged change(s) kept") != std::string::npos);
    assert(t.staged_.size() == 1 && t.staged_.count(13) && day.state == 21.0f);
    // A READ that cannot be used keeps the block staged.
    assert(t.commit_staged());
    t.write_response_(frame(0x05, std::vector<uint8_t>(5)));
    assert(status.state.find("rejected:") == 0 && t.staged_.count(13) && std::abs(gradient.state - 0.7f) < 0.001f);
    // 0.14.0: a read that fails before any SET keeps the block staged; the shown value stays consistent.
    assert(t.commit_staged());
    t.write_failed_("test read timeout");
    assert(t.write_stage_ == Staged::WriteStage::NONE && !t.batch_active_ && t.staged_.count(13));
    assert(status.state.find("FAILED:") == 0 && status.state.find("nothing sent to the LWZ") != std::string::npos);
    assert(std::abs(gradient.state - 0.7f) < 0.001f && t.staged_summary().find("P13") != std::string::npos);
    // Discard restores the value shown before staging (the device already held 0.5).
    t.discard_staged();
    assert(t.staged_.empty() && std::abs(gradient.state - 0.5f) < 0.001f);
    // Turning write permission off drops staged changes.
    static_cast<number::Number *>(&p3)->control(21.0f);
    assert(t.staged_.size() == 1 && p3.state == 21.0f);
    t.set_writes_enabled(false);
    assert(t.staged_.empty() && p3.state == 20.0f);
    assert(t.tx.empty());
  }
  {
    // 0.10.1: P78 Bivalenzpunkt is signed; negative values are staged and written as two's complement.
    Staged t; text_sensor::TextSensor status; sensor::Sensor shown; LWZParameterNumber setting;
    t.set_parameter_overview(true); t.set_firmware("2.16"); t.set_device_model("SOL");
    t.set_write_status_text_sensor(&status);
    t.set_parameter_sensor(78, &shown); setting.set_parent(&t, 78); t.set_parameter_number(78, &setting);
    std::vector<uint8_t> b06(23, 0x10); b06[20] = 0xff; b06[21] = 0x9c;  // P78 -10.0
    t.parse_frame_(0x06, frame(0x06, b06));
    assert(shown.state == -10.0f && setting.state == -10.0f);
    t.set_writes_enabled(true);
    number::Number *n = &setting;
    n->control(-10.5f);  // Below the FHEM range: rejected.
    assert(t.staged_.empty());
    n->control(-5.0f);
    assert(t.staged_.size() == 1 && t.staged_summary() == "1 geaendert: P78=-5.0");
    assert(t.commit_staged() && t.write_command_ == 0x06);
    t.write_response_(frame(0x06, b06));
    auto want06 = b06; want06[20] = 0xff; want06[21] = 0xce;  // -50 raw
    assert(t.write_stage_ == Staged::WriteStage::SET && t.write_expected_ == want06);
    t.write_response_(frame(0x06, {}));
    t.write_response_(frame(0x06, want06));
    assert(t.write_stage_ == Staged::WriteStage::NONE && t.staged_.empty());
    assert(status.state.find("verified:") == 0);
    t.parse_frame_(0x06, frame(0x06, want06));  // Next routine poll shows the device value.
    assert(shown.state == -5.0f && setting.state == -5.0f);
    assert(t.tx.empty());
  }
  {
    // 0.12.0: P47 Verdichter-Wiederanlaufverzoegerung (block 03, one byte, offset 8) is writable; neighbours stay intact.
    Staged t; text_sensor::TextSensor status; sensor::Sensor shown; LWZParameterNumber setting;
    t.set_parameter_overview(true); t.set_firmware("2.16"); t.set_device_model("SOL");
    t.set_write_status_text_sensor(&status);
    t.set_parameter_sensor(47, &shown); setting.set_parent(&t, 47); t.set_parameter_number(47, &setting);
    std::vector<uint8_t> b03(10, 0x11); b03[8] = 0; b03[9] = 60;  // P47 0 min, P48 60 % (neighbour)
    t.parse_frame_(0x03, frame(0x03, b03));
    assert(shown.state == 0.0f && setting.state == 0.0f);
    t.set_writes_enabled(true);
    number::Number *n = &setting;
    n->control(21.0f);  // Above the manufacturer range 0..20: rejected.
    assert(t.staged_.empty());
    n->control(20.0f);
    assert(t.staged_.size() == 1 && t.staged_summary() == "1 geaendert: P47=20");
    assert(t.commit_staged() && t.write_command_ == 0x03);
    t.write_response_(frame(0x03, b03));
    auto want03 = b03; want03[8] = 20;
    assert(t.write_stage_ == Staged::WriteStage::SET && t.write_expected_ == want03);
    t.write_response_(frame(0x03, {}));
    t.write_response_(frame(0x03, want03));
    assert(t.write_stage_ == Staged::WriteStage::NONE && t.staged_.empty());
    assert(status.state.find("verified:") == 0);
    t.parse_frame_(0x03, frame(0x03, want03));
    assert(shown.state == 20.0f && setting.state == 20.0f);
    assert(t.tx.empty());
  }
  {
    // 0.12.2: P34 (block 07, offset 2, two bytes signed) is writable; P32/P33 neighbours stay intact.
    Staged t; text_sensor::TextSensor status; sensor::Sensor shown; LWZParameterNumber setting;
    t.set_parameter_overview(true); t.set_firmware("2.16"); t.set_device_model("SOL");
    t.set_write_status_text_sensor(&status);
    t.set_parameter_sensor(34, &shown); setting.set_parent(&t, 34); t.set_parameter_number(34, &setting);
    std::vector<uint8_t> b07(10, 0x11); b07[2] = 0xff; b07[3] = 0xce;  // P34 -5.0
    t.parse_frame_(0x07, frame(0x07, b07));
    assert(shown.state == -5.0f && setting.state == -5.0f);
    t.set_writes_enabled(true);
    number::Number *n = &setting;
    n->control(-10.5f);  // Below the catalogue range: rejected.
    assert(t.staged_.empty());
    n->control(-10.0f);
    assert(t.staged_.size() == 1 && t.staged_summary() == "1 geaendert: P34=-10.0");
    assert(t.commit_staged() && t.write_command_ == 0x07);
    t.write_response_(frame(0x07, b07));
    auto want07 = b07; want07[2] = 0xff; want07[3] = 0x9c;  // -100 raw
    assert(t.write_stage_ == Staged::WriteStage::SET && t.write_expected_ == want07);
    t.write_response_(frame(0x07, {}));
    t.write_response_(frame(0x07, want07));
    assert(t.write_stage_ == Staged::WriteStage::NONE && t.staged_.empty());
    assert(status.state.find("verified:") == 0);
    t.parse_frame_(0x07, frame(0x07, want07));
    assert(shown.state == -10.0f && setting.state == -10.0f);
    assert(t.tx.empty());
  }
  std::cout << "PASS v0.10: staged parameter changes, multi-step edits, one SET per block, no-op blocks, failure handling, discard, signed P78, P47 block 03, signed P34 block 07\n";
}
