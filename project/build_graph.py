"""Generate one architecture-specific graph from the upstream source lists."""
import argparse
import importlib.util
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'project'))
from layout import redirect_binary
spec = importlib.util.spec_from_file_location('upstream_ninja', ROOT / 'tools/gen_ninja.py')
backend = importlib.util.module_from_spec(spec)
spec.loader.exec_module(backend)
BaseBuilder = backend.Builder


class NativeBuilder(BaseBuilder):
    architecture = 'x64'
    layout_report = None

    def compiler(self, flags, obj, folders=None):
        flags = list(flags)
        if self.layout_report:
            flags.append('/d1reportSingleClassLayout' + self.layout_report)
        if self.architecture == 'x64':
            flags = [f for f in flags if f not in ('/D_WIN32_WINNT=0x0500', '/wd4244', '/wd4267', '/IThirdParty\\DirectX\\DX90\\Include')]
            flags.insert(0, '/Itoolchain\\d3dx\\build\\native\\include')
            if '/DBS_LINKS_MFC' in flags:
                flags.insert(0, '/Itoolchain\\atlmfc\\14.44.35207\\include')
            flags += ['/D_WIN32_WINNT=0x0601', '/D_ITERATOR_DEBUG_LEVEL=0',
                      '/D_SILENCE_STDEXT_HASH_DEPRECATION_WARNINGS', '/we4302', '/we4311', '/we4312']
        return super().compiler(flags, obj, folders)

    def link(self, path, flags, inputs, **kwargs):
        path = redirect_binary(self.out, path)
        if self.architecture == 'x64':
            if path.lower().endswith('silkroad.exe'):
                flags = list(flags) + ['/LIBPATH:toolchain\\atlmfc\\14.44.35207\\lib\\x64']
            flags = [f for f in flags if not f.upper().startswith('/BASE:')]
            flags = [f.replace('@@QAE@', '@@QEAA@') if f.startswith('/INCLUDE:') else f for f in flags]
            flags = [f.replace('CommonGuiControl.def', 'CommonGuiControl.x64.def')
                     if f.upper().startswith('/DEF:') else f for f in flags]
        flags = list(flags) + ['/MACHINE:' + ('X64' if self.architecture == 'x64' else 'X86')]
        if any(flag.upper().startswith('/DEBUG') for flag in flags):
            flags.append('/PDB:' + self.out + '\\symbols\\' + Path(path).stem + '.pdb')
        if '/DLL' in flags:
            flags.append('/IMPLIB:' + self.out + '\\imports\\' + Path(path).stem + '.lib')
        return super().link(path, flags, inputs, **kwargs)

    def alias(self, name, targets):
        targets = [targets] if isinstance(targets, str) else list(targets)
        return super().alias(name, [redirect_binary(self.out, target) for target in targets])


original_load_targets = backend.load_targets


def load_targets():
    module = original_load_targets()
    original_describe = module.describe

    def describe(builder, options):
        original_describe(builder, options)
        resource_dir = r'JMX_ServerFramework\ServerFramework\res'
        resource = builder.out + r'\obj\framework_resources\ServerFrameworkRes.res'
        dependencies = [str(path.relative_to(ROOT)) for path in (ROOT/resource_dir).glob('*')]
        builder.command(resource, dependencies,
                        f'rc /nologo /i{resource_dir} /fo{resource} {resource_dir}\\ServerFrameworkRes.rc', 'RC')
        builder.link(builder.out + r'\bin\ServerFrameworkRes.dll',
                     ['/nologo','/DLL','/NOENTRY'], [resource])
        builder.alias('framework_resources', builder.out + r'\bin\ServerFrameworkRes.dll')
        builder.alias('server_manager', [])
        builder.alias('server_suite', ['servers', 'gameserver', 'smc_all', 'gfxfilemanager', 'framework_resources', 'server_manager'])
        builder.alias('client_suite', ['client', 'launcher', 'gfxfilemanager'])
        builder.alias('certification', [])
        builder.alias('certification_tests', [])
        builder.alias('complete', ['server_suite', 'client_suite', 'certification'])
        reviewed_sources = {'CICharactor.cpp','ResourceMgr.cpp','CIFPML.cpp','CIFApprenticeShip.cpp'}
        builder.alias('reviewed_client_objects', [obj for source,obj,_ in builder.compiles
                                                if Path(source).name in reviewed_sources])
        builder.alias('debug_object', [obj for source,obj,_ in builder.compiles
                                      if obj == builder.out + r'\obj\BSLib\BSDebug.obj'])
        builder.alias('database_objects', [obj for source,obj,_ in builder.compiles
                                          if obj == builder.out + r'\obj\BSLib\Database.obj'
                                          or obj == builder.out + r'\obj\BSLib\DBQuery.obj'])
        builder.alias('foundation_libraries', [builder.out + '\\lib\\' + prefix + library + '.lib'
                                              for prefix in ('', 'farm\\', 'agent\\', 'global\\', 'shard\\')
                                              for library in ('BSLib', 'BSNet')])
        compile_test = builder.compiler(
            ['/nologo','/c','/O2','/MT','/EHsc','/Z7','/DNDEBUG','/DWIN32_LEAN_AND_MEAN','/I.','/IJMX_Library','/IJMX_ServerFramework','/ISilkroadOnline\\Server'],
            builder.out + r'\obj\native_tests')
        objects = compile_test([
            r'project\tests\native_threads.cpp', r'JMX_Library\BSLib\thread\SynchObject.cpp',
            r'JMX_Library\BSLib\thread\SimpleThread.cpp', r'JMX_Library\BSLib\thread\ServiceObject.cpp',
            r'JMX_Library\BSLib\file\IFile.cpp', r'JMX_Library\BSLib\file\FileMem.cpp',
            r'JMX_Library\BSLib\file\FileLegacy.cpp', r'JMX_Library\BSLib\file\FileMM.cpp',
            r'JMX_Library\BSNet\security\MD5.cpp', r'JMX_Library\BSNet\security\BlowFish.cpp',
            r'JMX_Library\BSNet\Msg.cpp', r'SilkroadOnline\Server\ServerCommon\PartyInfo.cpp',
            r'SilkroadOnline\Server\ServerCommon\GameWorldCommon.cpp',
            r'project\captcha\Render.cpp', r'JMX_Library\BSLib\thread\ScriptState.cpp'] + module.ZLIB + module.GS_LUA)
        executable = builder.out + r'\tests\native_threads.exe'
        builder.link(executable, ['/nologo','/SUBSYSTEM:CONSOLE'], objects + ['kernel32.lib', 'gdi32.lib', 'user32.lib'])
        builder.alias('native_tests', executable)
        spot_compile = builder.compiler(
            ['/nologo','/c','/O2','/MT','/EHsc','/Z7','/DNDEBUG','/DWIN32_LEAN_AND_MEAN',
             '/DJMX_FRAMEWORK_2011','/DJMX_FRAMEWORK_2011_01','/DJMX_FRAMEWORK_2011_08',
             '/DSR_GAMESERVER','/I.','/IJMX_Library',
             '/IJMX_ServerFramework','/ISilkroadOnline\\Server'],
            builder.out + r'\obj\spot_tests')
        spot_test = builder.out + r'\tests\spot_tests.exe'
        builder.link(spot_test, ['/nologo','/SUBSYSTEM:CONSOLE'], spot_compile([
            r'project\tests\native_spot.cpp', r'project\tests\native_gameplay.cpp',
            r'SilkroadOnline\Server\SR_GameServer\EDA_ShowMsg.cpp',
            r'SilkroadOnline\Server\SR_GameServer\sSpot.cpp',
            r'SilkroadOnline\Server\SR_GameServer\StorageUpdate.cpp',
            r'SilkroadOnline\Server\SR_GameServer\CharacterParam.cpp',
            r'JMX_Library\BSNet\Msg.cpp', r'JMX_Library\BSLib\thread\SynchObject.cpp']) + ['kernel32.lib'])
        builder.alias('spot_tests', [spot_test] + spot_compile([r'project\tests\server_port_layouts.cpp']))
        gfx_compile = builder.compiler(
            ['/nologo','/c','/O2','/MT','/EHsc','/Z7','/DNDEBUG','/DWIN32_LEAN_AND_MEAN',
             '/DAUTOFILEMANAGER_LAUNCHER',
             r'/DBS_CONTAINER_ALLOCATOR_HEADER=\"BSLib/PoolAllocator.h\"','/IJMX_Library'],
            builder.out + r'\obj\gfx_tests')
        gfx_objects = gfx_compile([r'project\tests\native_gfx.cpp',
                                   r'JMX_Library\GFXFileManager\AutoFileManager.cpp',
                                   r'JMX_Library\BSLib\PoolSpinLock.cpp'])
        gfx_test = builder.out + r'\tests\native_gfx.exe'
        builder.link(gfx_test, ['/nologo','/SUBSYSTEM:CONSOLE'], gfx_objects + ['kernel32.lib','user32.lib'])
        builder.alias('gfx_tests', [gfx_test, 'gfxfilemanager'])
        smc_compile = builder.compiler(
            ['/nologo','/c','/O2','/MT','/EHsc','/Z7','/DNDEBUG','/DWIN32_LEAN_AND_MEAN',
             '/I.','/IJMX_Library','/IJMX_ServerFramework','/IJMX_CommonServers'],
            builder.out + r'\obj\smc_tests')
        smc_test = builder.out + r'\tests\native_smc.exe'
        builder.link(smc_test, ['/nologo','/SUBSYSTEM:CONSOLE'],
                     smc_compile([r'project\tests\native_smc.cpp',
                                  r'JMX_CommonServers\Tools\ServiceManager\Plugins\ModulePatch\VersionCheck.cpp']) + ['kernel32.lib','user32.lib','comctl32.lib'])
        builder.alias('smc_tests', [smc_test, 'smc_all'])
        client_test_compile = builder.compiler(
            ['/nologo','/c','/O2','/MT','/EHsc','/Z7','/DNDEBUG','/DWIN32_LEAN_AND_MEAN',
             '/DSRO_CLIENT','/IJMX_Library\\BSLib\\ClientStl','/IJMX_Library'],
            builder.out + r'\obj\client_allocator_tests')
        client_test = builder.out + r'\tests\native_client_alloc.exe'
        builder.link(client_test, ['/nologo','/SUBSYSTEM:CONSOLE'],
                     client_test_compile([r'project\tests\native_client_alloc.cpp',
                                          r'JMX_Library\BSLib\PoolSpinLock.cpp']) + ['kernel32.lib'])
        builder.alias('client_allocator_tests', client_test)
        record_compile = builder.compiler(
            ['/nologo','/c','/O2','/MT','/EHsc','/Z7','/DNDEBUG','/DWIN32_LEAN_AND_MEAN',
             '/DSRO_CLIENT','/IJMX_Library\\BSLib\\ClientStl','/I.','/IJMX_Library',
             '/ISilkroadOnline\\Client', '/IThirdParty\\libogg-1.1.3\\include',
             '/IThirdParty\\libvorbis-1.2.0\\include',
             '/IThirdParty\\DirectX\\DX90\\Include'],
            builder.out + r'\obj\client_record_tests')
        record_test = builder.out + r'\tests\client_record_tests.exe'
        builder.link(record_test, ['/nologo','/SUBSYSTEM:CONSOLE'], record_compile([
            r'project\tests\client_record_tests.cpp',
            r'project\tests\vorbis_rounding.c',
            r'SilkroadOnline\Client\client\ObjGeneralInfo.cpp',
            r'SilkroadOnline\Client\client\IModData.cpp',
            r'SilkroadOnline\Client\client\CEERefObject.cpp',
            r'SilkroadOnline\Client\client\CObj.cpp',
            r'SilkroadOnline\Client\client\SGWndRuntimeClass.cpp',
            r'SilkroadOnline\Client\client\CRuntimeClassRegistry.cpp',
            r'SilkroadOnline\Client\client\MsgStreamBuffer.cpp',
            r'SilkroadOnline\Client\client\SItemOperation.cpp',
            r'SilkroadOnline\Client\client\Data\SPackagePaymentData.cpp',
            r'JMX_Library\EngineCommon\AllocPool.cpp',
            r'JMX_Library\EngineCommon\MemPoolManager.cpp',
            r'JMX_Library\GFXFileManager\JArchiveFm.cpp',
            r'JMX_Library\BSLib\PoolSpinLock.cpp']) + ['kernel32.lib'])
        builder.alias('client_record_tests', [record_test] + record_compile([
            r'project\tests\client_render_layouts.cpp']))
        for test_name, client_pool in [('engine_pool_tests', False), ('client_engine_pool_tests', True)]:
            flags = ['/nologo','/c','/O2','/MT','/EHsc','/Z7','/DNDEBUG','/DWIN32_LEAN_AND_MEAN']
            if client_pool:
                flags += ['/DSRO_CLIENT','/IJMX_Library\\BSLib\\ClientStl']
            flags += ['/IJMX_Library']
            pool_compile = builder.compiler(flags, builder.out + '\\obj\\' + test_name)
            sources = [r'project\tests\native_engine_pool.cpp', r'JMX_Library\EngineCommon\AllocPool.cpp']
            if client_pool:
                sources += [r'JMX_Library\EngineCommon\MemPoolManager.cpp', r'JMX_Library\BSLib\PoolSpinLock.cpp']
            pool_test = builder.out + '\\tests\\' + test_name + '.exe'
            builder.link(pool_test, ['/nologo','/SUBSYSTEM:CONSOLE'], pool_compile(sources) + ['kernel32.lib'])
            builder.alias(test_name, pool_test)

    module.describe = describe
    return module


backend.load_targets = load_targets
backend.Builder = NativeBuilder


def generate(architecture='x64', configuration='Fast', options=()):
    os.chdir(ROOT)
    NativeBuilder.architecture = architecture
    NativeBuilder.layout_report = next((value for name,value in options if name == 'LAYOUT_REPORT'), None)
    if NativeBuilder.layout_report and not re.fullmatch(r'[A-Za-z_][A-Za-z_0-9:]*', NativeBuilder.layout_report):
        raise ValueError('LAYOUT_REPORT must name one C++ class.')
    out = rf'build\{architecture}\_Build'
    macros = [(name,value) for name,value in options if name != 'LAYOUT_REPORT'] + [('FAST', '1' if configuration == 'Fast' else None), ('OUT', out)]
    graph = backend.generate(macros)
    manifest = ROOT / graph.out / 'build.ninja'
    text = manifest.read_text(encoding='latin-1')
    command = f'python -I -B project\\build_graph.py --architecture {architecture} --configuration {configuration}'
    for name, value in options:
        command += ' --option ' + subprocess.list2cmdline([f'{name}={value}'])
    text = re.sub(r'(?m)^  command = python -I tools\\gen_ninja.py.*$', lambda _: '  command = ' + command, text)
    text = text.replace('build.ninja: regen targets.py tools\\gen_ninja.py',
                        'build.ninja: regen targets.py tools\\gen_ninja.py project\\build_graph.py project\\layout.py')
    manifest.write_text(text, encoding='latin-1', newline='\n')
    return graph


def binary_outputs(graph, targets):
    found = set()
    def visit(name):
        if name in graph.aliases:
            for child in graph.aliases[name]:
                visit(child)
        elif Path(name).suffix.lower() in ('.exe', '.dll'):
            found.add(name)
    for target in targets:
        visit(target)
    return sorted(found)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--architecture', choices=['x64','x86'], default='x64')
    parser.add_argument('--configuration', choices=['Fast','Release'], default='Fast')
    parser.add_argument('--option', action='append', default=[])
    args = parser.parse_args()
    generate(args.architecture, args.configuration, [item.split('=',1) for item in args.option])
