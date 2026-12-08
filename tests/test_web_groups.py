"""v0.11.0: every entity has a web group, and the entity help texts reach the bundled web UI."""
from pathlib import Path
import json
import re
import unittest
import yaml

ROOT = Path(__file__).resolve().parents[1]
FILES = ('lwz303.yaml', 'lwz303-local.yaml', 'lwz303-sol-example.yaml', 'lwz303-sol-local.yaml')
DOMAINS = ('select', 'number', 'switch', 'button', 'sensor', 'text_sensor')


def config(name):
    return yaml.safe_load(re.sub(r'!secret\s+\S+', '"validation-only"', (ROOT / name).read_text(encoding='utf-8')))


def entities(cfg):
    """Yield every named entity of the configuration, including wifi_info sub-entities."""
    for value in cfg['lwz2'].values():
        if isinstance(value, dict) and 'name' in value:
            yield value
    for domain in DOMAINS:
        for entry in cfg.get(domain, []):
            if 'name' in entry:
                yield entry
            for sub in entry.values():
                if isinstance(sub, dict) and 'name' in sub:
                    yield sub


def help_texts():
    data = json.loads((ROOT / 'web/entity-help.json').read_text(encoding='utf-8'))
    return {k: v for k, v in data.items() if not k.startswith('_')}


class WebGroupTest(unittest.TestCase):
    def test_every_entity_has_a_defined_group(self):
        for name in FILES:
            cfg = config(name)
            groups = {g['id']: g for g in cfg['web_server']['sorting_groups']}
            self.assertEqual(len(groups), 15, name)
            weights = [g['sorting_weight'] for g in groups.values()]
            self.assertEqual(len(weights), len(set(weights)), name)
            # The upstream frontend puts ungrouped entities into its default blocks (weights 0-2) above all groups.
            self.assertGreater(min(weights), 2, name)
            used = set()
            for entity in entities(cfg):
                group = entity.get('web_server', {}).get('sorting_group_id')
                self.assertIn(group, groups, (name, entity['name']))
                used.add(group)
            self.assertEqual(used, set(groups), name)

    def test_variants_share_names_and_groups(self):
        reference = {e['name']: e['web_server'] for e in entities(config(FILES[0]))}
        for name in FILES[1:]:
            self.assertEqual({e['name']: e['web_server'] for e in entities(config(name))}, reference, name)

    def test_wifi_entities_were_appended(self):
        cfg = config('lwz303.yaml')
        self.assertEqual(cfg['sensor'][-1]['platform'], 'wifi_signal')
        self.assertEqual(cfg['text_sensor'][-1]['platform'], 'wifi_info')


class EntityHelpTest(unittest.TestCase):
    def test_texts_belong_to_existing_entities(self):
        texts = help_texts()
        for name in FILES:
            names = {e['name'] for e in entities(config(name))}
            self.assertEqual(set(texts) - names, set(), name)
        for key, value in texts.items():
            self.assertTrue(isinstance(value, list) and 1 <= len(value) <= 2, key)
            self.assertLessEqual(len(value[0]), 120, key)

    def test_every_parameter_and_setting_is_explained(self):
        texts = help_texts()
        cfg = config('lwz303.yaml')
        catalogue = json.loads((ROOT / 'components/lwz2/parameters.json').read_text(encoding='utf-8'))
        keys = {r['key'] for r in catalogue['parameters']} | {r['setting_key'] for r in catalogue['parameters'] if r.get('setting_key')}
        for key in keys:
            self.assertIn(cfg['lwz2'][key]['name'], texts, key)
        for entity in entities(cfg):
            if entity.get('web_server', {}).get('sorting_group_id') in ('lwz_write', 'lwz_heating_config', 'lwz_dhw_config',
                                                                         'lwz_fan_config', 'lwz_expert'):
                self.assertIn(entity['name'], texts)

    def test_bundle_contains_current_texts_and_patched_row(self):
        bundle = (ROOT / 'components/lwz2/web_help.js').read_text(encoding='utf-8')
        self.assertEqual(bundle, (ROOT / 'web/lwz-webserver-v3-with-help.js').read_text(encoding='utf-8'))
        embedded = re.search(r'^window\.lwzHelp=\(\(\)=>\{const d=(\{.*?\});return', bundle, re.M)
        self.assertIsNotNone(embedded, 'research/build_web_help.py ausführen')
        self.assertEqual(json.loads(embedded.group(1)), help_texts(), 'research/build_web_help.py ausführen')
        self.assertEqual(bundle.count('window.lwzHelp?.tip('), 1)
        self.assertEqual(bundle.count('class="lwz-entity-help"'), 1)


if __name__ == '__main__':
    unittest.main()
