"""Reproducible readability layer; called after the lossless whole-DLL generator.

Only source tokens and comments change. Never reads or writes a linked image.
The symbol manifest keeps recovered purposes separate from compiler machinery.
"""
import json, re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent / 'gen'))
from csplit import split, tokens
from cdecl import Decl

HERE = Path(__file__).resolve().parent
ALLOW = {'unknown_name', 'unknown_source', 'unknown_topic'}
PLACEHOLDER = re.compile(r'\b(?:sub_\w+|d\d+_\w+|s_\w+|g_\w+|loc_\w+|lab_\w+|arg\d+|var\d+|tmp\d+|pad\w*|unknown\w*)\b')


def replace_words(text, names):
    # Comments and preprocessor lines carry original names too. String/character
    # literals are deliberately opaque: changing a message changes the DLL.
    return ''.join(text[a:b] if k in ('str', 'chr') else
                   re.sub(r'\b[A-Za-z_]\w*\b', lambda m: names.get(m[0], m[0]), text[a:b])
                   for k, a, b in tokens(text))


def offsets(text):
    """Annotate packed Borland record members without changing declarations."""
    text = re.sub(r'/\* \+0x[0-9A-F]+ \*/\s*', '', text)
    records = {}
    pattern = re.compile(r'\bstruct\s+(\w+)\s*\{([^{}]*)\}', re.S)
    matches = list(pattern.finditer(text))
    pending = list(matches)
    layouts = {}
    while pending:
        progress = False
        for m in pending[:]:
            at = 0; annotations = []
            try:
                body = re.sub(r'/\*.*?\*/', '', m[2], flags=re.S)
                for field in body.split(';'):
                    if not field.strip(): continue
                    d = Decl(field + ';')
                    for dd in d.decls:
                        before = d.text[dd['a']:dd['na']]
                        after = d.text[dd['nb']:dd['b']]
                        if '*' in before or after.lstrip().startswith(')'):
                            size = 2 if 'near' in before and 'far' not in before else 4
                        elif 'struct' in d.spec:
                            size = records[re.search(r'struct\s+(\w+)',d.spec)[1]]
                        else:
                            size = 1 if re.search(r'\bchar\b',d.spec) else 4 if re.search(r'\blong\b|\bfloat\b',d.spec) else 8 if 'double' in d.spec else 2
                        for dim in re.findall(r'\[([^]]+)\]',after): size *= int(dim,0)
                        annotations.append((dd['name'],at)); at += size
                records[m[1]] = at; layouts[m.start()] = annotations
                pending.remove(m); progress = True
            except (KeyError, ValueError, AssertionError):
                continue
        if not progress: break
    def annotate(m):
        body = m[2]
        for name, at in layouts.get(m.start(),[]):
            body,n = re.subn(r'\b'+re.escape(name)+r'\b',lambda k: '/* +0x%02X */ '%at+k[0],body,count=1)
            assert n == 1
        return 'struct '+m[1]+' {'+body+'}'
    return pattern.sub(annotate,text)


def apply():
    manifest = json.loads((HERE/'symbols.json').read_text())
    names = manifest['symbols']
    addresses = json.loads((HERE/'FUNCTIONS.JSON').read_text())
    docs = manifest['functions']
    originals = {v:k for k,v in names.items() if k in docs}
    count = 0
    for path in sorted(HERE.glob('*.C')):
        text = path.read_text('latin1')
        text = structure(text, path.stem)
        parts = []
        for item in split(text):
            if item[0] == 'func':
                name = item[2]; seg, off = addresses[name]
                doc = docs[originals.get(name,name)]
                comment = '/* '+doc+'\n * Original address: %02X:%04X.\n */\n'%(seg,off)
                parts.append(comment + item[1]); count += 1
            else: parts.append(item[1])
        text = offsets(''.join(parts))
        # Alias typedefs include canonical placeholder prefixes; substitute their
        # prefix too, preserving the generator's per-shard type isolation.
        expanded = dict(names)
        for word in set(re.findall(r'\b[A-Za-z_]\w*\b',text)):
            base, sep, tail = word.partition('__')
            if sep and base in names: expanded[word] = names[base]+'__'+tail
            elif word.endswith('_ARGS') and word[:-5] in names: expanded[word] = names[word[:-5]]+'_ARGS'
        path.write_text(replace_words(text,expanded),encoding='latin1')
    assert count == 199, count
    # The linker definitions and function map must agree with the renamed sources.
    for path in [HERE/'FW_FTRIV.DEF']:
        t = path.read_text('latin1')
        t = re.sub(r'\b[A-Z_]\w*\b', lambda m: ('_'+names[m[0][1:].lower()].upper()) if m[0].startswith('_') and m[0][1:].lower() in names else m[0], t)
        path.write_bytes(t.replace('\n','\r\n').encode('latin1'))
    (HERE/'FUNCTIONS.JSON').write_text(json.dumps({names.get(k,k):v for k,v in addresses.items()},indent=1)+'\n')


def structure(text, unit):
    """Individually verified BCC 3.1 control-flow substitutions."""
    parts = []
    for item in split(text):
        if item[0] != 'func':
            parts.append(item[1]); continue
        name, body = item[2], item[1]
        inverse = {v:k for k,v in json.loads((HERE/'symbols.json').read_text())['symbols'].items()}
        name = inverse.get(name,name)
        if name == 'sub_2_1947':
            body = body.replace('goto resumed;', 'break;').replace('resumed:\n', '')
        if name == 'sub_1_0eb1':
            body = body.replace(' if (dos_file_exists', ' do {\n if (dos_file_exists', 1)
            body = body.replace('goto return_result;', 'break;').replace('return_result:', '} while (0);')
        if name == 'sub_2_19d5':
            body, changed = re.subn(r'(?m)^([ \t]*)(\(\*\([^;\n]*\)parsin\)\(\);)', r'\1do {\n\1\2', body, count=1)
            assert changed == 1, name
            body = body.replace('goto command_done;', 'break;').replace('command_done:', '        } while (0);')
        if name == 'sub_4_2c5a':
            for label in ('other_deleted', 'aux_deleted'):
                marker = '            goto '+label+';'
                at = body.index(marker)
                start = body.rfind('        if (',0,at)
                body = body[:start]+'        do {\n'+body[start:]
                body = body.replace(marker,'            break;').replace(label+':','        } while (0);')
        reasons = {
            'waiting': 'BCC shares the earlier waiting-message calls; moving or duplicating them changes call sites and branch displacements.',
            'invalid_name': 'BCC keeps both the jump into the else arm and its exit jump; factoring the tail removes four bytes, a one-trip block removes two.',
            'unknown_name': 'BCC keeps both the jump into the else arm and its exit jump; factoring the tail removes four bytes, a one-trip block removes two.',
            'append_record': 'BCC branches backward into the existing-file arm after writing a new header; a common tail changes instruction and relocation order.',
            'failed': ('BCC shares the log call inside the second lookup arm; factoring it changes the first arm branch target.' if name == 'sub_4_0157' else
                       'BCC branches across the state switches into the final failure arm, sharing its flag clear, transfer reset and return epilogue.'),
        }
        def explain(m):
            return m[0] + ' /* (sic) ' + reasons[m[1]] + ' */'
        body = re.sub(r'\bgoto\s+(\w+);', explain, body)
        body = body.replace('{ }', '{ /* (sic) Empty original branch retains BCC tests and jump layout. */ }')
        body = body.replace('{}', '{ /* (sic) Empty original branch retains BCC tests and jump layout. */ }')
        if re.search(r'\b_(?:EAX|AX|AL|CX|DX)\b', body) and 'asm ' not in body:
            at = body.index('{') + 1
            body = body[:at] + '\n /* (sic) Borland pseudo-registers retain the original register lifetime and evaluation order. */' + body[at:]
        parts.append(body)
    return ''.join(parts)
