"""Verify that every shipped combat and menu string has an English translation."""
from pathlib import Path
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
def source(name):
    return (root / 'Source/Sillage' / name).read_text(encoding='utf-8-sig')

version = re.search(r'(?m)^ProjectVersion=(\d+\.\d+\.\d+(?:-(?:alpha|beta|rc)\.\d+(?:\.\d{1,2})?)?)$',
                    (root / 'Config/DefaultGame.ini').read_text(encoding='utf-8-sig'))[1]
base, _, stage = version.partition('-')
parts = stage.split('.')
revision = int(parts[1]) if len(parts)>1 else 0
if len(parts)==3 or (parts[0]=='alpha' and revision>=16):
    revision = revision*100 + (int(parts[2]) if len(parts)==3 else 0)
resource_version = f'{base}.{revision}'
if f'"{version}"' not in source('ExpeditionUI.inl') or 'actVersion()' not in source('RoomMenus.inl'):
    raise ValueError('Wrong lobby version')
launcher = (root / 'Tools/PortableLauncher.rc').read_text(encoding='utf-8-sig')
if (f'init.ProductVersion="{version}"' not in source('Company.cpp')
        or f'"ProductVersion", "{version}"' not in launcher
        or any(not re.search(r'(?m)^'+field+r'\s+'+resource_version.replace('.',',')+r'[ \t]*$',launcher)
               for field in ('FILEVERSION','PRODUCTVERSION'))):
    raise ValueError('Check the Epic and Windows version numbers')
print(f'Matching lobby, Epic and launcher versions {version}')

game, ui, mode = map(source, ('Flight.cpp','FlightUI.cpp','SkyMode.cpp'))
for file in ('Chronicle.inl','Callings.inl','Lineages.inl'):
    game=game.replace(f'#include "{file}"',source(file))
ui=ui.replace('#include "Atlas.inl"',source('Atlas.inl'))
catalog = game[game.index('const Text Pilots'):game.index('constexpr int WindCount')]
# Support files with classification logic contain no translated catalogue.
catalog = re.sub(r'(?m)^\s*#include\s+"[^"]+"', '', catalog)
keys = set(re.findall(r'"([^"\n]+)"', catalog))
keys.update(re.findall(r'SKY_TEXT\("([^"]+)"\)',ui))
menus=('BannerUI.inl','PreferencesUI.inl','ChosenMenus.inl','RoomMenus.inl')
for menu in menus:
    keys.update(re.findall(r'SKY_TEXT\("([^"]+)"\)',source(menu)))
for line in mode.splitlines():
    if ('Notice(' in line or 'ui.call=' in line) and 'd.Options.french?' not in line:
        keys.update(re.findall(r'TEXT\("([^"]+)"\)',line))
ui=ui.split('bool translationReady()')[0]
# Validate bilingual literals in the main UI before checking remaining raw strings.
pair_pattern=r'lang\(TEXT\("([^"]+)"\),\s*TEXT\("([^"]+)"\)\)'
inline=re.findall(pair_pattern,ui)
for en,fr in inline:
    assert en.strip() and fr.strip() and sorted(re.findall(r'\{\w+\}',en))==sorted(re.findall(r'\{\w+\}',fr))
ui=re.sub(pair_pattern,'',ui)
for raw in re.findall(r'(?<!SKY_)TEXT\("([^"]+)"\)',ui):
    if re.search('[a-zA-ZÀ-ÿ]{3}',raw) and raw not in ('en.tsv','Locale','English','Français','{power}','{technique}') and 'Unreal®' not in raw:
        raise ValueError(f'Check unlocalized UI text {raw!r}')
data={}
for row in (root / 'Content/Locale/en.tsv').read_text(encoding='utf-8-sig').splitlines():
    key, translated = row.split('\t')
    translated=translated.replace(r'\s',' ')
    if key in data or not translated.strip():
        raise ValueError(f'Duplicate key or empty translation {key!r}')
    if re.match('^ *',key)[0]!=re.match('^ *',translated)[0] or re.search(' *$',key)[0]!=re.search(' *$',translated)[0]:
        raise ValueError(f'Whitespace mismatch {key!r}')
    data[key]=translated
if set(data)!=keys:
    raise ValueError(f'Missing {keys-set(data)}. Obsolete {set(data)-keys}')
lessons=re.findall(r'\{"([^"]+)","([^"]+)"\}',source("SchoolDeck.inl"))
assert len(lessons)==42
for (name_a, a),(name_b, b) in zip(lessons[:21],lessons[21:]):
    assert name_a and name_b and a.count("{n}")==b.count("{n}")>0
    assert sorted(re.findall(r'{\w+}',a))==sorted(re.findall(r'{\w+}',b)) and ' × ' not in a+b
# Exact retired labels from the previous build. Trident is still the
# Oracle's weapon, and Chill is a status. Neither is a shared card name.
retired = re.compile(
    r"(?<![\w’'])(" + '|'.join(map(re.escape, (
        'Burning Riposte', 'Thaw', 'Molten Crest', 'Red Hammer', 'Welding Arc',
        'Frost Snare', 'Sun Quiver', 'Storm Hunt', 'Flash Fire', 'Polar Arc',
        'Searing Ether', 'Cold Rift', 'Burning Taper', 'Polar Dawn', 'Voracity',
        'Wolf Bite', 'Northern Rush', 'Warbrand', 'Flash Thaw', 'Summer Hail',
        'Ash Shroud', 'Shadow Recall', 'Cold Ashes', 'Funeral Torches',
        'Wounds', 'Plaies', 'Mes sorts', 'Choisissez un sort', 'My Upgrades', 'Choose an Upgrade', 'Life Steal', 'Overhealing', 'Cool Down',
    ))) + r")(?!\w)", re.IGNORECASE)
def vocabulary(text, origin):
    match = retired.search(text)
    if match:
        raise ValueError(f"Retired term {match[0]!r} in {origin}: {text!r}")
for key, value in data.items():
    vocabulary(key, 'fr')
    vocabulary(value, 'en')
for en, fr in inline:
    vocabulary(en, 'FlightUI.cpp')
    vocabulary(fr, 'FlightUI.cpp')
pairs = len(inline)+21
for name in menus+('ChapterUI.inl','ChapterNames.inl','HaltUI.inl','BuildJournal.inl','AtelierUI.inl','Words.inl','NativeRules.inl','ItemRules.inl','RunSheet.inl','SurveyUI.inl','CombatFiguresUI.inl','FirstRunUI.inl','HistoryUI.inl','FamiliarUI.inl','FieldUI.inl','ReadabilityUI.inl','EncounterUI.inl','Lexicon.inl','ChallengeUI.inl','PickUI.inl','CollectionUI.inl','HeldRules.inl','GlossaryUI.inl','CampUI.inl','ArsenalUI.inl','VaultUI.inl','CompanyUI.inl','ExpeditionUI.inl','DestinyUI.inl','MemorySky.inl','ResultsUI.inl','PowerGuideUI.inl','CombatGuideUI.inl'):
    extra = source(name)
    entries = re.findall(r'lang\(TEXT\("([^"]+)"\),\s*TEXT\("([^"]+)"\)\)',extra)
    calls = extra.count('lang(') - extra.count('const TCHAR* lang(')
    if calls != len(entries) or any(not en.strip() or not fr.strip() for en,fr in entries):
        raise ValueError(f'Check bilingual labels in {name}')
    for en,fr in entries:
        vocabulary(en, name)
        vocabulary(fr, name)
        if sorted(re.findall(r'\{\w+\}',en)) != sorted(re.findall(r'\{\w+\}',fr)):
            raise ValueError(f'Inconsistent numeric placeholders in {name}: {en!r}')
    pairs += len(entries)
# The satchel and the results page used to promise automatic conversion
# when the Vault was full. The five shards for achievements are unrelated.
for name in ('CombatGuideUI.inl','ResultsUI.inl'):
    labels = re.findall(pair_pattern,source(name))
    if not any('reserve' in en.lower() and 'réserve' in fr.lower() for en,fr in labels):
        raise ValueError(f'Missing bilingual reserve guidance in {name}')
    if any(re.search(r'\b5 (?:shards|éclats)\b',s,re.I) and
           re.search(r'\b(?:overflow|vault|items?|objets?|coffre)\b',s,re.I)
           for pair in labels for s in pair):
        raise ValueError(f'Obsolete overflow conversion in {name}')
# Halts also emit short notices from the controller. Check both literal
# branches, including the integer in the reserve notification.
control = source("HaltControl.inl")
for notice in re.findall(r'Notice\((.+?)\);',control):
    literals=re.findall(r'TEXT\("([^"]+)"\)',notice)
    if 'd.Options.french?' not in notice or len(literals)!=2:
        raise ValueError(f'Check translated halt notice {notice!r}')
    fr,en=literals
    if re.findall(r'%[0-9.]*\w',fr)!=re.findall(r'%[0-9.]*\w',en):
        raise ValueError(f'Check arguments in {notice!r}')
    for message in literals:vocabulary(message,'HaltControl.inl')
    pairs+=1
# Detect edits to a generated runtime table even if its translation
# happens to remain valid. Use a separate interpreter for the generator.
subprocess.run([sys.executable,'-X','utf8','-B',str(root/'Tools'/'Rulebook.py'),'--check'],check=True)
sys.path.insert(0, str(root/'QA'))
from CardText import check_rule_pairs
check_rule_pairs()
print(f'English coverage {len(keys)}/{len(keys)}, no duplicates, dynamic spacing verified, {pairs} inline language pairs')
