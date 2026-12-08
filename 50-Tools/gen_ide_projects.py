r"""Generate OpenVSRO.sln and the ide\*.vcxproj / *.vcxproj.filters files.

    py 50-Tools\gen_ide_projects.py

The build itself is always the repository's nmake build: the projects are Makefile ("NMake")
projects, so the IDE runs build.cmd and uses the rest only for navigation and IntelliSense.

The solution is laid out like the original SRO_Server solution: one project per library, per
server and per part of a server, in the original's numbered solution folders.

    10-Library           BSLib, StringChecker, BSNet, EngineCommon, NavMesh_New,
                         GFXFileManager, gfxmainframe, ThirdParty
    20-Framework         ClientNet, ServerFramework
    30-CommonServers     AgentServer, Certification, DownloadServer, FarmManager, GatewayServer,
                         GlobalManager, MachineManager
    40-ContentsServers   SR_GameServer, SR_Quest, SR_ShardManager, ServerCommon
    50-Tools             CertificationServer (Rust, cargo) and the scripts of 50-Tools\
    60-Client            Client, Landscape, Launcher (the original kept the client in a solution
                         of its own)
    99-Test              the toolchain smoke test

Not generated, because nothing of them is in the repository: the original's ServerFrameworkRes,
the DataLoader, MD5Maker and ServiceMgr tools and the "Job Defines" headers.

The solution is the disk: every solution folder is a folder at the top of the repository, every
project the folder of its name below it (10-Library\BSLib, 40-ContentsServers\SR_Quest,
60-Client\Client), and a project's Solution Explorer folders are that folder's subdirectories -
the .vcxproj.filters files only mirror the disk, they do not group anything. The original's
folder names have a space ("30-Common Servers"); ours do not, so no path needs quotes.

Why the file lists are written out instead of using <ClCompile Include="...\**\*.cpp" />:
Visual Studio cannot put wildcard items into folders (Solution Explorer shows one flat list per
project) and warns about them on every load - "Wildcards and/or some other MSBuild constructs
used in project item definitions are not supported by the project editor". With the files listed
and a matching .vcxproj.filters, Visual Studio and Rider show the same folders and neither warns.
Run this script again after adding, removing or moving source files.

What builds with the solution: the exe and dll projects (each runs its own nmake target) and
BSLib, which runs "nmake all" - every server library, and build\bin. The others ("parts": their
sources are compiled into another project's target) run that target only when built on their own.
ThirdParty (zlib, Lua, libjpeg, Ogg Vorbis, the DirectX 9.0 headers) is compiled into several
targets and builds nothing on its own. Every exe and dll project depends on BSLib, so Build
Solution builds the shared libraries and output folder once, before the targets that use them
run side by side; two nmake runs that both build a library would write the same objects at the
same time.

Two configurations, both the same nmake build:

    Release   build.cmd <target>           /O2 /GL + /LTCG, output in build\bin  (what ships)
    Debug     build.cmd FAST=1 <target>    no /GL, no /LTCG, output in build\fast\bin

FAST=1 is the Makefile's own switch (see the FAST block at the top of the Makefile): the code
generation runs in the parallel compile instead of the single threaded LTCG link, which turns
SR_GameServer's 13 minute link into a short one. Both configurations are /Z7 /DEBUG builds with
a PDB next to the exe, so both can be debugged; Debug is the one to use while working, Release
the one to compare against the originals.
"""
import os
import subprocess
import sys
import uuid

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IDE = os.path.join(ROOT, 'ide')

# A namespace of our own, so every GUID is stable: the same name always gives the same GUID and
# regenerating never changes the solution.
NS = uuid.UUID('6f5f4a1e-4a2d-5b7c-9e1f-0c3a8d2b6e74')

# GUIDs from before the split into one project per library and server, kept for the projects
# that took over their role, so .suo, .user and Rider settings stay with them.
PINNED = {
    'BSLib':          '{EA230E5C-656C-5FC7-9C3D-9FCEA4A6C523}',   # was Libraries
    'SR_GameServer':  '{F468163B-C98B-5772-B728-9AA68ECCB7C7}',   # was GameServer
    'GFXFileManager': '{E2D92AE6-5DFE-54A5-9D79-2E140408FB77}',
    'Launcher':       '{DE6BC5CD-C354-5329-BA0A-C0FCB2313983}',
    'Client':         '{47E0E1B5-565B-5F8F-BF29-A433397D83B9}',
    'Solution Items': '{C370682F-627D-5FCC-885A-B82FAC3C2176}',
    'OpenVSRO.sln':   '{14208B11-C63C-5FF7-B490-81930E3DA367}',
}

SOURCES = 'cpp', 'c'
HEADERS = 'h', 'hpp', 'inl'
OTHERS = 'rc', 'def'

# Everything the Makefile's CFLAGS define, without the code generation switches.
DEFINES = ('WIN32;NDEBUG;_WINDOWS;_WIN32_WINNT=0x0500;WIN32_LEAN_AND_MEAN;'
           '_SECURE_SCL_THROWS=1;_CRT_SECURE_NO_DEPRECATE')
INCLUDES = [
    '$(RepoRoot)', '$(RepoRoot)10-Library', '$(RepoRoot)20-Framework',
    '$(RepoRoot)30-CommonServers',
    '$(RepoRoot)toolchain\\msvc8sp1\\VC\\include',
    '$(RepoRoot)toolchain\\msvc8sp1\\VC\\atlmfc\\include',
    '$(RepoRoot)toolchain\\msvc8sp1\\VC\\PlatformSDK\\Include',
]

SERVER_INCLUDES = ['$(RepoRoot)40-ContentsServers']             # GS_APP_INC, SHARD_APP_INC
CLIENT_INCLUDES = [
    '$(RepoRoot)10-Library\\BSLib\\ClientStl',
    '$(RepoRoot)10-Library\\ThirdParty\\DirectX\\DX90\\Include',
    '$(RepoRoot)60-Client', '$(RepoRoot)10-Library\\ThirdParty\\zlib-1.1.4',
]
LAUNCHER_INCLUDES = ['$(RepoRoot)60-Client', '$(RepoRoot)10-Library\\ThirdParty\\zlib-1.1.4']
GS_DEFINES = ['JMX_FRAMEWORK_2011', 'JMX_FRAMEWORK_2011_01', 'JMX_FRAMEWORK_2011_08',
              'SR_GAMESERVER']
CLIENT_DEFINES = ['SRO_CLIENT']
LAUNCHER_DEFINES = ['AUTOFILEMANAGER_LAUNCHER', 'BS_LINKS_MFC']

# What each nmake target produces, under the bin or lib folder of the build.
TARGETS = {
    'all':            'lib/BSLib.lib',
    'agent':          'bin/AgentServer.exe',
    'download':       'bin/DownloadServer.exe',
    'farm':           'bin/FarmManager.exe',
    'gateway':        'bin/GatewayServer.exe',
    'global':         'bin/GlobalManager.exe',
    'machine':        'bin/MachineManager.exe',
    'shard':          'bin/SR_ShardManager.exe',
    'gameserver':     'bin/SR_GameServer.exe',
    'gfxfilemanager': 'bin/GFXFileManager.dll',
    'launcher':       'bin/Silkroad.exe',
    'client':         'bin/sro_client.exe',
}

FOLDERS = ['10-Library', '20-Framework', '30-CommonServers', '40-ContentsServers', '50-Tools',
           '60-Client', '99-Test']

# kind: exe   builds with the solution, starts under the debugger
#       dll   builds with the solution
#       lib   builds with the solution: "nmake all", which every exe and dll project waits for
#       part  compiled into another project's target, which it runs when built on its own
#       src   compiled into several targets, builds nothing on its own (ThirdParty)
#       cargo the Rust certification server, built with cargo when built on its own
#
# name (= its folder below the solution folder), solution folder, kind, nmake target, defines,
# includes
PROJECTS = [
    ('BSLib',           '10-Library', 'lib', 'all', [], []),
    ('StringChecker',   '10-Library', 'part', 'all', [], []),
    ('BSNet',           '10-Library', 'part', 'all', [], []),
    ('EngineCommon',    '10-Library', 'part', 'gameserver', GS_DEFINES, SERVER_INCLUDES),
    ('NavMesh_New',     '10-Library', 'part', 'gameserver', GS_DEFINES, SERVER_INCLUDES),
    ('GFXFileManager',  '10-Library', 'dll', 'gfxfilemanager', [], []),
    ('gfxmainframe',    '10-Library', 'part', 'client', CLIENT_DEFINES, CLIENT_INCLUDES),
    ('ThirdParty',      '10-Library', 'src', None, [], []),
    ('ClientNet',       '20-Framework', 'part', 'all', [], []),
    ('ServerFramework', '20-Framework', 'part', 'all', [], []),
    ('AgentServer',     '30-CommonServers', 'exe', 'agent', [], []),
    ('Certification',   '30-CommonServers', 'part', 'gateway', [], []),
    ('DownloadServer',  '30-CommonServers', 'exe', 'download', [], []),
    ('FarmManager',     '30-CommonServers', 'exe', 'farm', [], []),
    ('GatewayServer',   '30-CommonServers', 'exe', 'gateway', [], []),
    ('GlobalManager',   '30-CommonServers', 'exe', 'global', [], []),
    ('MachineManager',  '30-CommonServers', 'exe', 'machine', [], []),
    ('SR_GameServer',   '40-ContentsServers', 'exe', 'gameserver', GS_DEFINES, SERVER_INCLUDES),
    ('SR_Quest',        '40-ContentsServers', 'part', 'gameserver', GS_DEFINES, SERVER_INCLUDES),
    ('SR_ShardManager', '40-ContentsServers', 'exe', 'shard', [], SERVER_INCLUDES),
    ('ServerCommon',    '40-ContentsServers', 'part', 'shard', [], SERVER_INCLUDES),
    ('CertificationServer', '50-Tools', 'cargo', None, [], []),
    ('Client',          '60-Client', 'exe', 'client', CLIENT_DEFINES, CLIENT_INCLUDES),
    ('Landscape',       '60-Client', 'part', 'client', CLIENT_DEFINES, CLIENT_INCLUDES),
    ('Launcher',        '60-Client', 'exe', 'launcher', LAUNCHER_DEFINES, LAUNCHER_INCLUDES),
]
BUILDS = 'exe', 'dll', 'lib'                    # the kinds Build Solution builds
CARGO_FILES = 'rs', 'toml', 'md', 'xml'         # what CertificationServer shows besides code

# Loose files of the solution: name of the solution folder, files.
SOLUTION_ITEMS = [
    ('Solution Items', ['Makefile', 'README.md', 'build.cmd', 'toolchain\\env.cmd',
                        'toolchain\\fetch_msvc8.ps1', '.github\\workflows\\build.yml']),
    ('50-Tools', None),                         # the scripts of 50-Tools\, see tool_items
    ('99-Test', ['99-Test\\hello.cpp']),
]

# The two configurations: name, the macro build.cmd gets before the target, the build folder.
CONFIGS = [('Release', '', 'build'), ('Debug', 'FAST=1 ', 'build\\fast')]


def guid(name):
    if name in PINNED:
        return PINNED[name]
    return '{%s}' % str(uuid.uuid5(NS, name)).upper()


def tracked(root):
    """Every file git knows about under root, so nothing generated or left over gets in."""
    out = subprocess.check_output(['git', 'ls-files', '-z', '--', root], cwd=ROOT)
    return [p for p in out.decode('utf-8').split('\0') if p]


def classify(path, kind):
    ext = path.rsplit('.', 1)[-1].lower() if '.' in path.rsplit('/', 1)[-1] else ''
    if ext in SOURCES:
        return 'ClCompile'
    if ext in HEADERS:
        return 'ClInclude'
    if ext in OTHERS or (kind == 'cargo' and ext in CARGO_FILES):
        return 'None'
    return None


def items(root, kind):
    """[(item kind, path relative to ide\\, folder in Solution Explorer)], sorted.

    The folder is the file's directory below the project's folder.
    """
    found = []
    for path in tracked(root):
        if not classify(path, kind):
            continue
        folder = os.path.dirname(path[len(root) + 1:]).replace('/', '\\')
        found.append((classify(path, kind), '..\\' + path.replace('/', '\\'), folder))
    return sorted(found, key=lambda i: (i[2].lower(), i[1].lower()))


def folders(found):
    """Every folder of the project and all of its parents, parents first."""
    all_of_them = set()
    for _, _, folder in found:
        if not folder:
            continue
        parts = folder.split('\\')
        for n in range(1, len(parts) + 1):
            all_of_them.add('\\'.join(parts[:n]))
    return sorted(all_of_them, key=lambda f: (f.count('\\'), f.lower()))


def write(path, text):
    with open(path, 'w', encoding='utf-8-sig', newline='\r\n') as f:
        f.write(text.replace('\r\n', '\n'))
    print('    ' + os.path.relpath(path, ROOT))


def commands(kind, target, macro, folder):
    """build, rebuild, clean, output for one configuration."""
    if kind == 'cargo':
        manifest = '"$(RepoRoot)50-Tools\\CertificationServer\\Cargo.toml"'
        profile = 'release' if not macro else 'debug'
        flag = ' --release' if not macro else ''
        build = 'cargo build%s --manifest-path %s' % (flag, manifest)
        clean = 'cargo clean --manifest-path %s' % manifest
        out = '$(RepoRoot)50-Tools\\CertificationServer\\target\\%s\\CertificationServer.exe' % profile
        return build, clean + ' &amp;&amp; ' + build, clean, out
    if kind == 'src':
        say = 'echo ThirdParty is compiled by the targets that use it (gameserver, client, launcher)'
        return say, say, say, ''
    out = '$(RepoRoot)%s\\%s' % (folder, TARGETS[target].replace('/', '\\'))
    return ('$(OpenVsroBuild) %s%s' % (macro, target),
            '$(OpenVsroBuild) %sclean %s' % (macro, target),
            '$(OpenVsroBuild) %sclean' % macro, out)


def vcxproj(name, folder_, kind, target, defines, includes):
    found = items(folder_ + '/' + name, kind)
    inc = ';'.join(['$(OpenVsroIncludes)'] + includes)
    defs = ';'.join(['$(OpenVsroDefines)'] + defines + ['$(NMakePreprocessorDefinitions)'])
    what = {'cargo': 'cargo build of 50-Tools\\CertificationServer',
            'src': 'sources the nmake targets compile, nothing of its own to build'}.get(
                kind, '"nmake %s" of the repository Makefile' % target)

    out = []
    out.append('<?xml version="1.0" encoding="utf-8"?>')
    out.append('<!-- %s: %s, driven from the IDE.' % (name, what))
    out.append('     ConfigurationType "Makefile" means the IDE never compiles anything itself - it runs')
    out.append('     build.cmd, which puts the portable VC++ 2005 SP1 toolchain on PATH first.')
    out.append('     Written by 50-Tools\\gen_ide_projects.py; run it again after adding, removing or moving files. -->')
    out.append('<Project DefaultTargets="Build" ToolsVersion="15.0" '
               'xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
    out.append('  <ItemGroup Label="ProjectConfigurations">')
    for cfg, _, _ in CONFIGS:
        out.append('    <ProjectConfiguration Include="%s|Win32">' % cfg)
        out.append('      <Configuration>%s</Configuration>' % cfg)
        out.append('      <Platform>Win32</Platform>')
        out.append('    </ProjectConfiguration>')
    out.append('  </ItemGroup>')
    out.append('  <PropertyGroup Label="Globals">')
    out.append('    <ProjectGuid>%s</ProjectGuid>' % guid(name))
    out.append('    <ProjectName>%s</ProjectName>' % name)
    out.append('    <Keyword>MakeFileProj</Keyword>')
    out.append('  </PropertyGroup>')
    out.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />')
    out.append('  <PropertyGroup Label="Configuration">')
    out.append('    <ConfigurationType>Makefile</ConfigurationType>')
    out.append('    <PlatformToolset>$(DefaultPlatformToolset)</PlatformToolset>')
    out.append('  </PropertyGroup>')
    out.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />')
    out.append('  <ImportGroup Label="PropertySheets">')
    out.append('    <Import Project="OpenVSRO.props" />')
    out.append('  </ImportGroup>')

    for cfg, macro, folder in CONFIGS:
        cond = "'$(Configuration)|$(Platform)'=='%s|Win32'" % cfg
        build, rebuild, clean, exe = commands(kind, target, macro, folder)
        out.append('  <PropertyGroup Condition="%s">' % cond)
        out.append('    <OutDir>$(RepoRoot)%s\\bin\\</OutDir>' % folder)
        out.append('    <IntDir>$(RepoRoot)build\\obj\\ide\\$(ProjectName)\\$(Configuration)\\</IntDir>')
        out.append('    <NMakeBuildCommandLine>%s</NMakeBuildCommandLine>' % build)
        out.append('    <NMakeReBuildCommandLine>%s</NMakeReBuildCommandLine>' % rebuild)
        out.append('    <NMakeCleanCommandLine>%s</NMakeCleanCommandLine>' % clean)
        out.append('    <NMakeOutput>%s</NMakeOutput>' % exe)
        out.append('    <NMakePreprocessorDefinitions>%s</NMakePreprocessorDefinitions>' % defs)
        out.append('    <NMakeIncludeSearchPath>%s</NMakeIncludeSearchPath>' % inc)
        if kind == 'exe':
            out.append('    <LocalDebuggerCommand>%s</LocalDebuggerCommand>' % exe)
            out.append('    <LocalDebuggerWorkingDirectory>$(RepoRoot)%s\\bin</LocalDebuggerWorkingDirectory>'
                       % folder)
            out.append('    <DebuggerFlavor>WindowsLocalDebugger</DebuggerFlavor>')
        out.append('  </PropertyGroup>')

    for item in ('ClCompile', 'ClInclude', 'None'):
        group = [i for i in found if i[0] == item]
        if not group:
            continue
        out.append('  <ItemGroup>')
        out.extend('    <%s Include="%s" />' % (item, path) for _, path, _ in group)
        out.append('  </ItemGroup>')

    out.append('  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />')
    out.append('</Project>')
    write(os.path.join(IDE, name + '.vcxproj'), '\n'.join(out) + '\n')
    return found


def filters(name, found):
    out = []
    out.append('<?xml version="1.0" encoding="utf-8"?>')
    out.append('<!-- The Solution Explorer folders of %s.vcxproj: its folders on disk, one per' % name)
    out.append('     directory. Written by 50-Tools\\gen_ide_projects.py. -->')
    out.append('<Project ToolsVersion="4.0" '
               'xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
    out.append('  <ItemGroup>')
    for folder in folders(found):
        out.append('    <Filter Include="%s">' % folder)
        out.append('      <UniqueIdentifier>%s</UniqueIdentifier>' % guid(name + '/' + folder))
        out.append('    </Filter>')
    out.append('  </ItemGroup>')
    for item in ('ClCompile', 'ClInclude', 'None'):
        group = [i for i in found if i[0] == item]
        if not group:
            continue
        out.append('  <ItemGroup>')
        for _, path, folder in group:
            if folder:
                out.append('    <%s Include="%s"><Filter>%s</Filter></%s>' % (item, path, folder, item))
            else:
                out.append('    <%s Include="%s" />' % (item, path))
        out.append('  </ItemGroup>')
    out.append('</Project>')
    write(os.path.join(IDE, name + '.vcxproj.filters'), '\n'.join(out) + '\n')


def props():
    out = []
    out.append('<?xml version="1.0" encoding="utf-8"?>')
    out.append('<!-- Settings every ide\\*.vcxproj shares. The build itself is the repository\'s nmake build:')
    out.append('     these are Makefile ("NMake") projects, so the IDE only runs build.cmd and uses the values')
    out.append('     below for navigation and IntelliSense. Written by 50-Tools\\gen_ide_projects.py. -->')
    out.append('<Project ToolsVersion="4.0" '
               'xmlns="http://schemas.microsoft.com/developer/msbuild/2003">')
    out.append('  <PropertyGroup>')
    out.append("    <RepoRoot>$([System.IO.Path]::GetFullPath('$(MSBuildThisFileDirectory)..\\'))</RepoRoot>")
    out.append('    <OpenVsroBuild>"$(RepoRoot)build.cmd"</OpenVsroBuild>')
    out.append('    <!-- CFLAGS of the Makefile, without the code generation switches. -->')
    out.append('    <OpenVsroDefines>%s</OpenVsroDefines>' % DEFINES)
    out.append('    <OpenVsroIncludes>%s</OpenVsroIncludes>' % ';'.join(INCLUDES))
    out.append('  </PropertyGroup>')
    out.append('</Project>')
    write(os.path.join(ROOT, 'ide', 'OpenVSRO.props'), '\n'.join(out) + '\n')


def tool_items():
    """The scripts of 50-Tools\\ (CertificationServer is a project of its own)."""
    found = [p for p in tracked('50-Tools')
             if not p.startswith('50-Tools/CertificationServer/')
             and p.rsplit('.', 1)[-1].lower() in ('py', 'ps1', 'cmd')]
    return sorted(p.replace('/', '\\') for p in found)


def solution():
    vcxproj_type = '{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}'
    folder_type = '{2150E333-8FDC-42A3-9474-1A3956D46DE8}'
    # The first project of the file is Visual Studio's startup project until someone picks
    # another one, so SR_GameServer goes first. Solution Explorer sorts by name anyway.
    order = sorted(PROJECTS, key=lambda p: p[0] != 'SR_GameServer')
    items_of = dict(SOLUTION_ITEMS)
    items_of['50-Tools'] = tool_items()
    out = []
    out.append('')
    out.append('Microsoft Visual Studio Solution File, Format Version 12.00')
    out.append('# Visual Studio Version 17')
    out.append('VisualStudioVersion = 17.0.31903.59')
    out.append('MinimumVisualStudioVersion = 10.0.40219.1')
    for name, _, kind, _, _, _ in order:
        out.append('Project("%s") = "%s", "ide\\%s.vcxproj", "%s"'
                   % (vcxproj_type, name, name, guid(name)))
        if kind in ('exe', 'dll'):
            out.append('\tProjectSection(ProjectDependencies) = postProject')
            out.append('\t\t%s = %s' % (guid('BSLib'), guid('BSLib')))
            out.append('\tEndProjectSection')
        out.append('EndProject')
    for folder in ['Solution Items'] + FOLDERS:
        out.append('Project("%s") = "%s", "%s", "%s"' % (folder_type, folder, folder, guid(folder)))
        if items_of.get(folder):
            out.append('\tProjectSection(SolutionItems) = preProject')
            for f in items_of[folder]:
                out.append('\t\t%s = %s' % (f, f))
            out.append('\tEndProjectSection')
        out.append('EndProject')
    out.append('Global')
    out.append('\tGlobalSection(SolutionConfigurationPlatforms) = preSolution')
    for cfg, _, _ in CONFIGS:
        out.append('\t\t%s|Win32 = %s|Win32' % (cfg, cfg))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(ProjectConfigurationPlatforms) = postSolution')
    for name, _, kind, _, _, _ in order:
        for cfg, _, _ in CONFIGS:
            out.append('\t\t%s.%s|Win32.ActiveCfg = %s|Win32' % (guid(name), cfg, cfg))
            if kind in BUILDS:
                out.append('\t\t%s.%s|Win32.Build.0 = %s|Win32' % (guid(name), cfg, cfg))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(SolutionProperties) = preSolution')
    out.append('\t\tHideSolutionNode = FALSE')
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(NestedProjects) = preSolution')
    for name, folder, _, _, _, _ in order:
        out.append('\t\t%s = %s' % (guid(name), guid(folder)))
    out.append('\tEndGlobalSection')
    out.append('\tGlobalSection(ExtensibilityGlobals) = postSolution')
    out.append('\t\tSolutionGuid = %s' % guid('OpenVSRO.sln'))
    out.append('\tEndGlobalSection')
    out.append('EndGlobal')
    write(os.path.join(ROOT, 'OpenVSRO.sln'), '\n'.join(out) + '\n')


def remove_stale(written):
    """Project files of projects that no longer exist (the .user files stay)."""
    for f in sorted(os.listdir(IDE)):
        if f.endswith(('.vcxproj', '.vcxproj.filters')) and f not in written:
            os.remove(os.path.join(IDE, f))
            print('    removed ide\\' + f)


def main():
    if not os.path.exists(os.path.join(ROOT, '.git')):
        sys.exit('run this from a checkout: the file lists come from "git ls-files"')
    if not os.path.isdir(IDE):
        os.makedirs(IDE)
    print('writing:')
    props()
    total, written = 0, set()
    for project in PROJECTS:
        found = vcxproj(*project)
        filters(project[0], found)
        written.update((project[0] + '.vcxproj', project[0] + '.vcxproj.filters'))
        total += len(found)
    solution()
    remove_stale(written)
    print('%d projects in %d solution folders, %d files, %d configurations'
          % (len(PROJECTS), len(FOLDERS), total, len(CONFIGS)))


if __name__ == '__main__':
    main()
