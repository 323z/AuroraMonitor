#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Aurora Monitor 自检构建器（Linux/g++ 宿主）
1) 由 selftest/win32_stub.h 的 extern "C" 原型自动生成 no-op 实现；
2) 用 -DAURORA_SELFTEST 把全部 21 个翻译单元编译为 .o 并链接成可执行文件；
3) 运行纯逻辑单元测试（格式化/布局/环形缓冲/配置往返/CSV 导出/编码）。
注意：这不是 Windows 目标构建，仅用于编译期与纯逻辑层的自动化验证。
"""
import os, re, sys, subprocess, shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STUB = os.path.join(ROOT, 'selftest', 'win32_stub.h')
BUILD = os.path.join(ROOT, 'selftest', 'build')
SRC = os.path.join(ROOT, 'src')

def gen_impl():
    text = open(STUB, encoding='utf-8').read()
    m = re.search(r'extern "C" \{(.*?)\n\} // extern "C"', text, re.S)
    body = m.group(1)
    lines = [l.strip() for l in body.splitlines()]
    protos = []
    for l in lines:
        if not l or l.startswith('typedef') or l.startswith('//'):
            continue
        if not l.endswith(';'):
            continue
        protos.append(l[:-1])
    out = ['// 自动生成：Win32 同构桩的 no-op 实现（仅宿主自检用）',
           '#include "selftest/win32_stub.h"', 'extern "C" {']
    for p in protos:
        # 去掉参数名，只保留类型
        mm = re.match(r'^(.*?)\s+([A-Za-z_]\w*)\s*\((.*)\)$', p, re.S)
        if not mm:
            print('UNPARSED:', p); sys.exit(2)
        ret, name, args = mm.group(1), mm.group(2), mm.group(3)
        decl = '%s %s(%s)' % (ret, name, args)
        if ret.strip() == 'void':
            out.append('%s { }' % decl)
        else:
            out.append('%s { return {}; }' % decl)
    out.append('}')
    out.append('// 其余 Win32 宏/类型由头文件提供，无需实现')
    path = os.path.join(BUILD, 'stub_impl.cpp')
    open(path, 'w', encoding='utf-8').write('\n'.join(out) + '\n')
    print('[gen] %d stub symbols -> %s' % (len(protos), path))
    return path

def compile_all():
    objs = []
    srcs = []
    for base in [SRC, os.path.join(SRC,'core'), os.path.join(SRC,'platform'), os.path.join(SRC,'ui')]:
        for f in sorted(os.listdir(base)):
            if f.endswith('.cpp'):
                srcs.append(os.path.join(base, f))
    for s in srcs:
        obj = os.path.join(BUILD, s[len(ROOT)+1:].replace('/', '_') + '.o')
        cmd = ['g++','-std=c++11','-Wall','-Wextra','-DAURORA_SELFTEST','-I'+SRC,'-I'+ROOT,'-c',s,'-o',obj]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode != 0:
            print('[FAIL]', ' '.join(cmd)); print(r.stdout, r.stderr); sys.exit(1)
        if r.stderr.strip():
            print('[warn]', s[len(ROOT)+1:], r.stderr.strip()[:400])
        objs.append(obj)
    print('[compile] %d translation units OK' % len(objs))
    return objs

def check_resources():
    """校验两版图标、资源脚本 ID、编译指令三者一致。"""
    rc = open(os.path.join(ROOT,'res','aurora.rc'), encoding='utf-8').read()
    tray_h = open(os.path.join(ROOT,'src','platform','tray.h'), encoding='utf-8').read()
    bat = open(os.path.join(ROOT,'build.bat'), encoding='ascii').read()
    cmd = open(os.path.join(ROOT,'compile_commands.txt'), encoding='utf-8').read()
    import re
    entries = re.findall(r'^#define\s+(IDI_AURORA_\w+)\s+(\d+)|^(\w+)\s+ICON\s+"([^"]+)"', rc, re.M)
    ids = {m[0]: int(m[1]) for m in entries if m[0]}
    icons = [(m[2], m[3]) for m in entries if m[2]]
    assert ids == {'IDI_AURORA_DARK':101, 'IDI_AURORA_LIGHT':102}, 'rc icon ids mismatch'
    assert len(icons) == 2, 'two ICON resources required'
    for rid, path in icons:
        assert os.path.isfile(os.path.join(ROOT, path)), 'missing icon '+path
        assert ids[rid] in (101,102)
    assert 'kIconIdDark  = 101' in tray_h and 'kIconIdLight = 102' in tray_h, 'tray.h ids mismatch'
    assert 'windres -i res/aurora.rc -o obj/aurora_res.o -O coff' in bat, 'build.bat missing windres'
    assert 'windres -i res/aurora.rc -o obj/aurora_res.o -O coff' in cmd, 'compile_commands missing windres'
    assert 'obj/aurora_res.o' in bat and 'obj/aurora_res.o' in cmd, 'resource object not linked'
    assert bat.count('g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c') == 18, 'build.bat compile count'
    assert cmd.count('g++ -std=c++11 -O2 -Wall -Wextra -Isrc -c') == 18, 'command list compile count'
    assert 'src/core/i18n.cpp' in bat and 'src/core/i18n.cpp' in cmd, 'i18n.cpp not in build'
    # 版权信息：LICENSE 原文、rc 版本资源、关于框版权行、入口版权头
    lic = open(os.path.join(ROOT,'LICENSE'), encoding='utf-8').read()
    for token in ['MIT License', 'Copyright (c) 2026 323z', '元宝辅助生成', '版权所有']:
        assert token in lic, 'LICENSE missing '+token
    assert 'VS_VERSION_INFO VERSIONINFO' in rc and 'VALUE "LegalCopyright"' in rc, 'rc version info missing'
    assert all(ord(ch) < 128 for ch in rc), 'rc must stay ASCII for codepage safety'
    assert rc.count('BEGIN') == rc.count('END') and rc.count('VALUE "') >= 10, 'rc block pairing/values'
    assert '323z' in rc and 'Yuanbao-assisted generation' in rc, 'rc copyright missing'
    app = open(os.path.join(ROOT,'src/core/application.cpp'), encoding='utf-8').read()
    assert 'TR(SK::CopyrightNotice)' in app, 'about box copyright missing'
    main_cpp = open(os.path.join(ROOT,'src/main.cpp'), encoding='utf-8').read()
    assert '323z' in main_cpp and 'SPDX-License-Identifier: MIT' in main_cpp, 'entry copyright header missing'
    # 四语文案表完整性
    i18n_h = open(os.path.join(ROOT,'src/core/i18n.h'), encoding='utf-8').read()
    i18n_c = open(os.path.join(ROOT,'src/core/i18n.cpp'), encoding='utf-8').read()
    assert 'Auto = 4' in i18n_h and 'kLocaleCount = 4' in i18n_h, 'locale enum incomplete'
    for arr in ['kZhCN','kZhTW','kEnGB','kEnUS']:
        assert i18n_c.count(arr+'[SK::Count]') == 1, 'missing '+arr
    print('[resources] 2 icons, rc ids/version+copyright, LICENSE, 18 compile commands, 4 locale tables, link: OK')

def main():
    check_resources()
    if os.path.isdir(BUILD): shutil.rmtree(BUILD)
    os.makedirs(BUILD)
    os.makedirs(os.path.join(BUILD, 'exports'))
    impl = gen_impl()
    objs = compile_all()
    test_main = os.path.join(ROOT, 'selftest', 'test_main.cpp')
    cmd = ['g++','-std=c++11','-DAURORA_SELFTEST','-I'+SRC,'-I'+ROOT,
           '-c',impl,'-o',os.path.join(BUILD,'stub_impl.o')]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode: print(r.stdout, r.stderr); sys.exit(1)
    exe = os.path.join(BUILD, 'aurora_selftest')
    cmd = ['g++','-std=c++11','-DAURORA_SELFTEST','-I'+SRC,'-I'+ROOT,'-o',exe] + objs + [os.path.join(BUILD,'stub_impl.o'), test_main]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        print('[LINK FAIL]'); print(r.stdout, r.stderr); sys.exit(1)
    print('[link] OK ->', exe)
    r = subprocess.run([exe], capture_output=True, text=True)
    print(r.stdout, end='')
    if r.stderr: print('[stderr]', r.stderr)
    print('[selftest exit] %d' % r.returncode)
    sys.exit(r.returncode)

if __name__ == '__main__': main()
