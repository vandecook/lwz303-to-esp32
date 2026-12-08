from pathlib import Path
import re, gzip, hashlib, json
import esphome
from importlib.metadata import version

assert version('esphome') == '2026.10.2', 'Webserver-Quelle für diese ESPHome-Version zuerst prüfen'

root=Path.cwd()
header=Path(esphome.__file__).parent/'components/web_server/server_index_v3.h'
source=header.read_text(encoding='utf-8')
array=re.search(r'INDEX_GZ\[\].*?\{(.*?)\};',source,re.S).group(1)
html=gzip.decompress(bytes(int(v,16) for v in re.findall(r'0x([0-9a-fA-F]{2})',array))).decode('utf-8')
upstream=re.search(r'<script\b[^>]*type=module[^>]*>(.*?)</script>',html,re.S).group(1)

# v0.11.0: explanatory text per entity. The row template of the upstream entity table gets one extra
# line below the name (always visible) and a tooltip. Fail loudly if the template changed upstream.
icon=re.findall(r'\$\{(\w)\.icon\?(\w+)`<iconify-icon icon="\$\{\1\.icon\}" height="24px"></iconify-icon>`:(\w+)\}',upstream)
name_cell=re.compile(r'<div>\$\{(\w)\.device\?`\[\$\{\1\.device\}\] `:``\}\$\{\1\.name\}</div>')
assert len(icon)==1 and len(name_cell.findall(upstream))==1, 'Zeilenvorlage des ESPHome-Webservers hat sich geändert: Erklärtexte neu einbauen'
row, tag, nothing = icon[0]
assert name_cell.search(upstream).group(1)==row
small='display:block;white-space:normal;opacity:.65;font-size:.8em;line-height:1.3;margin-bottom:4px'
module=name_cell.sub(lambda m:(
    f'<div title="${{window.lwzHelp?.tip({row}.name)??{nothing}}}">${{{row}.device?`[${{{row}.device}}] `:``}}${{{row}.name}}'
    f'${{window.lwzHelp?.short({row}.name)?{tag}`<small class="lwz-entity-help" style="{small}">${{window.lwzHelp.short({row}.name)}}</small>`:{nothing}}}</div>'),upstream)

texts={k:v for k,v in json.loads((root/'web/entity-help.json').read_text(encoding='utf-8')).items() if not k.startswith('_')}
assert all(isinstance(v,list) and 1<=len(v)<=2 and all(isinstance(s,str) and s for s in v) for v in texts.values())
data=json.dumps(texts,ensure_ascii=False,separators=(',',':'))
entity_help=('window.lwzHelp=(()=>{const d='+data+';'
             'return Object.freeze({short:n=>d[n]?.[0],tip:n=>d[n]?d[n].join("\\n\\n"):undefined})})();\n')

help_js=(root/'web/lwz-help.js').read_text(encoding='utf-8')
combined=('// ESPHome webserver v3, bundled with ESPHome 2026.10.2.\n// Upstream license: ESPHOME-WEBSERVER-LICENSE.txt. '
          'LWZ entity help (web/entity-help.json) prepended, row template patched for it, LWZ help appended below.\n'
          +entity_help+module+'\n;\n'+help_js)
(root/'web/lwz-webserver-v3-with-help.js').write_text(combined,encoding='utf-8',newline='\n')
(root/'components/lwz2/web_help.js').write_text(combined,encoding='utf-8',newline='\n')
manifest={'source':'ESPHome 2026.10.2 components/web_server/server_index_v3.h','upstream':'https://github.com/esphome/esphome-webserver','header_sha256':hashlib.sha256(header.read_bytes()).hexdigest(),'upstream_module_sha256':hashlib.sha256(upstream.encode()).hexdigest(),'entity_help_sha256':hashlib.sha256((root/'web/entity-help.json').read_bytes()).hexdigest(),'help_sha256':hashlib.sha256(help_js.encode()).hexdigest(),'combined_sha256':hashlib.sha256(combined.encode()).hexdigest()}
(root/'web/SOURCES.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
(root/'components/lwz2/web_help_sources.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
(root/'components/lwz2/WEB_HELP_LICENSE.txt').write_bytes((root/'web/ESPHOME-WEBSERVER-LICENSE.txt').read_bytes())
print(f'Prepared bundled, offline ESPHome v3 frontend with static LWZ help and {len(texts)} entity texts')
