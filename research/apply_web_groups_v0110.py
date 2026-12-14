"""v0.11.0: assign every entity of the four YAMLs to a web_server sorting group.

Only the local web UI changes. Names, IDs, domains and list order stay as they are.
Entities are identified by their lwz2 key, their `id:` or, for list entries without id, their name.
The script is idempotent and fails if an entity has no group or a mapping entry matches nothing.

    python research/apply_web_groups_v0110.py
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
FILES = ("lwz303.yaml", "lwz303-local.yaml", "lwz303-sol-example.yaml", "lwz303-sol-local.yaml")

GROUPS = [  # (id, name, weight)
    ("lwz_status", "Status", 10),
    ("lwz_faults", "Fehlermeldungen", 11),
    ("lwz_write", "Änderungen schreiben", 15),
    ("lwz_heating", "Heizung Ist / Soll", 20),
    ("lwz_heating_config", "Heizung Einstellungen", 21),
    ("lwz_profiles", "Heizkurvenprofile", 22),
    ("lwz_dhw", "Warmwasser Ist / Soll", 30),
    ("lwz_dhw_config", "Warmwasser Einstellungen", 31),
    ("lwz_fan", "Lüftung Ist / Soll", 40),
    ("lwz_fan_config", "Lüftung Einstellungen", 41),
    ("lwz_statistics", "Statistik", 50),
    ("lwz_expert", "Expertenparameter", 80),
    ("lwz_raw", "Expertenwerte und Rohdaten", 85),
    ("lwz_system", "System und Diagnose", 90),
    ("lwz_communication", "Abfrage und Datenqualität", 91),
]

P = lambda *numbers: [f"parameter_p{n:02d}" for n in numbers]

ASSIGN = {
    "lwz_status": [
        "s_program_op_mode", "s_h_c1_season_mode", "hc_stage_text", "dhw_stage_text", "simultaneous_demand",
        "compressor", "compressor_purpose", "defrost_evaporator_active", "defrost_evaporator_status",
        "heating_circuit_pump", "dhw_pump", "diverter_valve",
        "booster_stage1", "booster_stage2", "s_global_booster_stage3",
    ],
    "lwz_faults": [
        "exhaust_fault", "supply_fault", "exhaust_status", "supply_status",
        "exhaust_fault_count", "supply_fault_count", "exhaust_fault_begin", "exhaust_fault_end",
        "supply_fault_begin", "supply_fault_end", "fault_reset_reason", "lwz_reset_fan_faults",
        "s_global_high_pressure_sensor", "s_global_low_pressure_sensor", "s_global_evaporator_ice_monitor",
        "s_global_signal_anode", "lwz_error_memory",
    ],
    "lwz_write": [
        "lwz_write_permission", "Ausstehende Parameteränderungen", "Geänderte Parameter in LWZ schreiben",
        "Geänderte Parameter verwerfen", "write_status",
    ],
    "lwz_heating": [
        "outside_temperature", "s_global_outside_temp_filtered", "flow_temperature", "return_temperature",
        "s_h_c1_heat_temp", "s_h_c1_heat_set_temp", "s_h_c1_room_set_temp", "inside_temperature",
        "s_h_c1_inside_temp", "s_h_c1_hc_op_mode", "s_program_prog_state_h_c",
    ],
    "lwz_heating_config": [
        "heating_day_setpoint", "heating_night_setpoint", "p01-p12_p03_room_temp_standby",
        "p01-p12_p10_h_c_temp_manual", "hc1_gradient", "hc1_low_end", "hc1_room_influence",
        *P(3, 10, 19, 31, 49, 50, 54, 55, 56, 57, 58, 59, 78, 79), "parameter_p78_setting", "parameter_p47_setting",
        "heating_weekly_program_hc1", "heating_weekly_program_hc2",
    ],
    "lwz_profiles": [
        "profile_slot", "profile_name", "profile_gradient", "profile_low_end", "profile_room_influence",
        "profile_selected", "profile_recognized", "profile_last_applied", "profile_action_status",
        "lwz_profile_save", "lwz_profile_discard", "lwz_profile_copy", "lwz_profile_apply", "lwz_profile_refresh",
    ],
    "lwz_dhw": [
        "dhw_temperature", "s_d_h_w_dhw_set_temp", "s_d_h_w_dhw_op_mode", "s_program_prog_state_d_h_w",
        "s_d_h_w_pasteurisation_mode", "s_d_h_w_dhw_booster_stage",
    ],
    "lwz_dhw_config": [
        "dhw_day_setpoint", "dhw_night_setpoint", "p01-p12_p06_d_h_wset_temp_standby",
        "p01-p12_p11_d_h_wset_temp_manual", *P(6, 11, 32, 33, 34, 35, 36, 84), "parameter_p34_setting", "dhw_weekly_program",
    ],
    "lwz_fan": [
        "current_fan_stage", "fan_run_reason", "s_program_prog_state_f_a_n",
        "supply_fan_speed_percent", "exhaust_fan_speed_percent", "main_fan_speed_percent",
        "supply_fan_speed", "exhaust_fan_speed", "supply_fan_speed_target", "exhaust_fan_speed_target",
    ],
    "lwz_fan_config": [
        "fan_stage_day", "fan_stage_night", "p01-p12_p09_fan_stage_standby", "p01-p12_p12_fan_stage_manual",
        *P(9, 12, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 48), "fan_weekly_program_1", "fan_weekly_program_2",
    ],
    "lwz_statistics": ["operating_hours_1", "operating_hours_2", "heating_hours", "dhw_hours"],
    "lwz_expert": [
        *P(16, 17, 18, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 47, 70, 71, 72, 73, 74, 75, 77, 80, 81, 82),
        "parameter_p84_solar",
    ],
    "lwz_raw": [
        "hot_gas_temperature", "evaporator_temperature", "condenser_temperature", "heat_pipe_valve",
        "s_global_mixer_open", "s_global_mixer_closed", "s_global_oven_fireplace",
        "s_h_c1_integral_heat", "s_h_c1_integral_switch", "s_h_c1_on_hysteresis_no", "s_h_c1_off_hysteresis_no",
        "s_h_c1_hc_booster_stage", "s_h_c1_hc_stage", "hc_stage", "dhw_stage", "heat_request", "heat_request2",
        "defrost_evaporator_raw", "defrost_request_comparison",
        "s_fan_supply_fan_speed200", "s_fan_exhaust_fan_speed200",
    ],
    "lwz_system": [
        "Projektversion", "ESPHome-Version", "firmware_version", "lwz_query_firmware", "lwz_firmware",
        "lwz_device_model", "hc1_decoder_layout", "lwz_speed_source", "lwz_uptime_readable", "lwz_uptime_seconds",
        "ESP32 Uhrzeit", "clock_mode", "Unklare Uhrzeit als Winterzeit bestaetigen",
        "Unklare Uhrzeit als Sommerzeit bestaetigen", "Uhr Stunde +1 korrigieren", "Uhr Stunde -1 korrigieren",
        "s_timedate_weekday", "s_timedate_p_clock_hour", "s_timedate_p_clock_minutes", "s_timedate_sec",
        "s_timedate_p_clock_year", "s_timedate_p_clock_month", "s_timedate_p_clock_day",
        "persistence_status", "restart_confirm", "ESP32 neu starten", "RS232 neu initialisieren",
        "WLAN-Signal", "IP-Adresse", "WLAN-SSID", "MAC-Adresse",
    ],
    "lwz_communication": [
        "normal_interval", "dynamic_interval", "config_interval", "dynamic_enabled",
        "trigger_compressor", "trigger_heating", "trigger_dhw", "Aktives Status-Abfrageintervall",
        "Status-Abfrageintervall Grund", "Messwerte jetzt aktualisieren", "Parameter jetzt aktualisieren",
        "Heizungsparameter jetzt aktualisieren", "Manuelle Aktualisierung",
        "communication_ok", "communication_status", "last_error", "successful_queries", "failed_queries",
        "timeouts", "retries", "last_success", "Kommunikationszähler zurücksetzen", "data_quality",
        *[f"block_{b}_fresh" for b in ("FB", "F3", "F4", "E8", "09", "EE", "FC", "17", "05", "F2", "F6",
                                        "0B", "0C", "0D")],
        "config_updated", "parameters_data_status", "parameters_valid", "profile_data_status",
        "defrost_evaporator_valid", "defrost_evaporator_data_status",
        "compressor_purpose_data_status", "compressor_purpose_valid",
        "exhaust_data_status", "supply_data_status", "fan_stage_diagnostics",
    ],
}

# Order inside a group where the name order is not helpful.
WEIGHTS = {
    "lwz_write_permission": 1, "Ausstehende Parameteränderungen": 2, "Geänderte Parameter in LWZ schreiben": 3,
    "Geänderte Parameter verwerfen": 4, "write_status": 5,
    "exhaust_fault": 1, "supply_fault": 2,
    "s_program_op_mode": 1, "compressor": 2, "defrost_evaporator_active": 3,
}

ENTITY_DOMAINS = ("select", "number", "switch", "button", "sensor", "binary_sensor", "text_sensor")
NOT_ENTITIES = {"lwz2": {"parameter_overview", "id", "web_help", "uart_id", "firmware", "hc1_layout",
                         "device_model", "fan_speed_source", "diagnostic_max_age", "status_interval",
                         "stale_after"}}


def lookup():
    table = {}
    for group, idents in ASSIGN.items():
        for ident in idents:
            if ident in table:
                sys.exit(f"{ident} ist mehreren Gruppen zugeordnet")
            table[ident] = group
    return table


def entities(lines):
    """Yield (identifiers, first_line, end_line, indent) for each entity block."""
    top, i = None, 0
    blocks = []
    while i < len(lines):
        line = lines[i]
        m = re.match(r"^([a-z_0-9]+):", line)
        if m:
            top = m.group(1)
        elif top == "lwz2" and (m := re.match(r"^  ([A-Za-z0-9_\-]+):\s*$", line)) and m.group(1) not in NOT_ENTITIES["lwz2"]:
            blocks.append([[m.group(1)], i, None, "    "])
        elif top in ENTITY_DOMAINS and line.startswith("  - "):
            blocks.append([[], i, None, "    "])
        i += 1
    # Close blocks and collect ids/names of list entries.
    for n, block in enumerate(blocks):
        start = block[1]
        end = start + 1
        while end < len(lines):
            line = lines[end]
            if re.match(r"^\S", line) or re.match(r"^  \S", line) and not line.startswith("    "):
                break
            end += 1
        block[2] = end
        body = lines[start:end]
        if not block[0]:
            for line in body:
                if m := re.match(r"^(?:  - |    )id:\s*(\S+)", line):
                    block[0].append(m.group(1))
                if m := re.match(r'^(?:  - |    )name:\s*"?([^"]+?)"?\s*$', line):
                    block[0].append(m.group(1))
    return blocks


def subentities(lines, block):
    """wifi_info entries contain several named sub-entities (ip_address, ssid, ...)."""
    start, end = block[1], block[2]
    if "wifi_info" not in lines[start]:
        return None
    subs = []
    for i in range(start + 1, end):
        if re.match(r"^    [a-z_]+:\s*$", lines[i]):
            j = i + 1
            name = None
            while j < end and lines[j].startswith("      "):
                if m := re.match(r'^      name:\s*"?([^"]+?)"?\s*$', lines[j]):
                    name = m.group(1)
                j += 1
            subs.append([[name], i, j, "      "])
    return subs


def apply_group(lines, block, group, weight):
    idents, start, end, indent = block
    body = lines[start:end]
    # Drop existing web_server blocks of this entity.
    out, skip, old = [], False, None
    for line in body:
        if line == f"{indent}web_server:":
            skip, old = True, len(out)
            continue
        if skip and line.startswith(indent + "  "):
            continue
        skip = False
        out.append(line)
    # Keep the position of an existing block; otherwise insert right after the name line.
    if old is None:
        old = next((k for k, line in enumerate(out) if re.match(rf"^(?:  - |{indent})name:", line)), 0) + 1
    insert = [f"{indent}web_server:", f"{indent}  sorting_group_id: {group}"]
    if weight is not None:
        insert.append(f"{indent}  sorting_weight: {weight}")
    out[old:old] = insert
    return out


def sorting_groups_block():
    out = ["web_server:", "  sorting_groups:"]
    for gid, name, weight in GROUPS:
        out += [f"    - id: {gid}", f'      name: "{name}"', f"      sorting_weight: {weight}"]
    return out


def process(path, table):
    lines = path.read_text(encoding="utf-8").split("\n")
    # Replace the sorting_groups list.
    s = lines.index("web_server:")
    e = s + 1
    while not re.match(r"^  (?!sorting_groups|  |- )\S", lines[e]):
        e += 1
    lines[s:e] = sorting_groups_block()
    used, missing = set(), []
    blocks = entities(lines)
    targets = []
    for block in blocks:
        subs = subentities(lines, block)
        targets += subs if subs is not None else [block]
    for block in sorted(targets, key=lambda b: b[1], reverse=True):
        match = next((ident for ident in block[0] if ident in table), None)
        if match is None:
            missing.append(block[0] or [lines[block[1]].strip()])
            continue
        used.add(match)
        lines[block[1]:block[2]] = apply_group(lines, block, table[match], WEIGHTS.get(match))
    if missing:
        sys.exit(f"{path.name}: ohne Gruppe: {missing}")
    path.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    return used, len(targets)


def main():
    table = lookup()
    group_ids = {g for g, _, _ in GROUPS}
    assert set(ASSIGN) <= group_ids, set(ASSIGN) - group_ids
    for name in FILES:
        used, count = process(ROOT / name, table)
        unused = sorted(set(table) - used)
        if unused:
            sys.exit(f"{name}: Zuordnung ohne Entität: {unused}")
        print(f"{name}: {count} Entitäten gruppiert")


if __name__ == "__main__":
    main()
