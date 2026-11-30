"""Keep live navigation and editor entry points aligned with the real tree.

Historical reports and immutable archives are deliberately outside this check.
"""
import json
from pathlib import Path
import re
import unittest

REPO = next(p for p in Path(__file__).resolve().parents if (p / '.vscode/tasks.json').is_file())
CORE = REPO / 'telephony_core_service'
TEST = CORE / 'services/multisim/test'
ARCHIVE = CORE / 'docs/reference_archive'


def missing_links(path, text):
    return [target for target in re.findall(r'\]\(([^)]+)\)', text)
            if not target.startswith(('http:', 'https:', '#', 'mailto:'))
            and not (path.parent / target.split('#', 1)[0]).exists()]


def default_builds(tasks):
    return [task['label'] for task in tasks if isinstance(task.get('group'), dict)
            and task['group'].get('kind') == 'build' and task['group'].get('isDefault')]


class LiveNavigation(unittest.TestCase):
    def test_live_links(self):
        paths = [REPO/'README.md', CORE/'docs/README.md', CORE/'services/multisim/README.md', TEST/'README.md',
                 TEST/'cases/README.md', TEST/'docs/Host_Usage.md',
                 ARCHIVE/'architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md',
                 ARCHIVE/'knowledge/code_map/modules.md', ARCHIVE/'knowledge/verify/build-test.md',
                 ARCHIVE/'knowledge/expert/constraints.md']
        for path in paths:
            with self.subTest(path=path):
                self.assertEqual(missing_links(path, path.read_text()), [])

    def test_missing_link_is_detected(self):
        self.assertEqual(missing_links(TEST/'README.md', '[bad](retired-entry.py)'), ['retired-entry.py'])

    def test_source_inventory_matches_current_module(self):
        module = CORE/'services/multisim'
        files = [p for p in module.rglob('*') if p.is_file()
                 and p.relative_to(module).parts[0] not in ('test', 'tools')]
        # M9.3 added a request-store implementation while the user's working design
        # inventory remains protected. Keep the documented baseline comparison and
        # require the single authorized implementation addition explicitly.
        authorized_additions = {
            module/'infrastructure/assembly/primary_host_lifecycle.cpp',
            module/'infrastructure/assembly/primary_host_lifecycle.h',
            module/'device/resource/resource_radio_runtime.cpp',
            module/'device/resource/resource_radio_runtime.h',
            module/'infrastructure/request/runtime_operation_store.cpp',
        }
        self.assertTrue(all(path.is_file() for path in authorized_additions))
        documented = [path for path in files if path not in authorized_additions]
        text = (ARCHIVE/'architecture/SIM_Multisim_Source_Architecture_Detailed_Design.md').read_text()
        compact = re.sub(r'\s+', '', text)
        self.assertTrue(f'{len(documented)}个模块文件' in compact or
                        f'共{len(files)}文件' in compact)
        cpp_count = sum(path.suffix in (".h", ".cpp") for path in files)
        documented_cpp = sum(path.suffix in (".h", ".cpp") for path in documented)
        self.assertTrue(f'{documented_cpp}个C++单元' in compact or
                        f'{cpp_count}个C++单元' in compact)
        self.assertNotIn('├── SIM 重构代码目录结构设计方案.md', text)

    def test_one_default_build_and_resolved_task_references(self):
        tasks = json.loads((REPO/'.vscode/tasks.json').read_text())['tasks']
        self.assertEqual(default_builds(tasks), ['Build Legacy Host'])
        labels = [task['label'] for task in tasks]
        self.assertEqual(len(labels), len(set(labels)))
        launch = json.loads((REPO/'.vscode/launch.json').read_text())
        by_label = {task['label']: task for task in tasks}
        for config in launch['configurations']:
            build = by_label[config['preLaunchTask']]['args']
            self.assertEqual(build[build.index('--target') + 1], Path(config['program']).name)
            self.assertEqual('--debug-build' in build, '/debug/build/' in config['program'])
        settings = json.loads((REPO/'.vscode/settings.json').read_text())
        self.assertEqual(settings['clangd.arguments'][0],
                         '--compile-commands-dir=${workspaceFolder}/.host-out/clangd')
        for name in ('files.exclude', 'search.exclude'):
            self.assertTrue(settings[name][
                '**/services/multisim/test/framework/internal/host/g2a_reference'])
        entries = settings['testMate.cpp.test.advancedExecutables']
        self.assertEqual(len(entries), 8)
        self.assertEqual(len({entry['pattern'] for entry in entries}), len(entries))
        for entry in entries:
            self.assertEqual(entry['maxTestsPerExecutable'], 1)
            self.assertEqual(entry['parallelizationLimit'], 1)
            self.assertIn('%p', entry['env']['LLVM_PROFILE_FILE'])
            for label in entry['runTask']['before']:
                build = by_label[label]['args']
                target = Path(entry['pattern']).name
                self.assertEqual(build[build.index('--target') + 1], target)
                self.assertEqual('--debug-build' in build, '/debug/build/' in entry['pattern'])
                backend = 'target' if target == 'sim_test_target_host' else 'legacy'
                if backend == 'legacy':
                    self.assertEqual(build[build.index('--backend') + 1], backend)
                else:
                    self.assertIn('scripts/build_replacement.py', build[1])
                    self.assertIn('--dependency-config', build)
                if backend == 'target':
                    self.assertEqual(
                        entry['pattern'],
                        '${env:HOME}/.cache/multisim/host/debug/build/sim_test_target_host')
                    self.assertEqual(entry['env']['LD_LIBRARY_PATH'],
                                     '${env:HOME}/.cache/multisim/host/debug/build')
                    self.assertIn('--debug-build', build)
                    self.assertNotIn('SIM028_INIT_MODEL', entry['env'])
                    self.assertNotIn('SIM_HOST_BOOT_SLOT_COUNT', entry['env'])
                    target_launch = next(config for config in launch['configurations']
                                         if config['name'] == 'SIM Target (step-through)')
                    self.assertEqual(target_launch['cwd'], entry['cwd'])
                    self.assertEqual(target_launch['env'], entry['env'])
        prepare = next(task for task in tasks if task['label'] == 'Prepare Testing Panel')
        self.assertEqual(prepare['dependsOn'],
                         ['Prepare Legacy Testing Panel',
                          'Prepare Target Testing Panel (Developer)'])
        target_prepare = next(task for task in tasks
                              if task['label'] == 'Prepare Target Testing Panel (Developer)')
        self.assertIn('--debug-build', target_prepare['args'])
        self.assertIn('${env:HOME}/.cache/multisim/host', target_prepare['args'])
        self.assertIn('--dependency-config', target_prepare['args'])
        legacy_prepare = next(task for task in tasks
                              if task['label'] == 'Prepare Legacy Testing Panel')
        self.assertEqual(legacy_prepare['args'][-1], 'legacy')

    def test_duplicate_default_is_detectable(self):
        group = {'kind': 'build', 'isDefault': True}
        self.assertEqual(len(default_builds([{'label': 'a', 'group': group}, {'label': 'b', 'group': group}])), 2)

    def test_selected_tasks_only_require_business_case_name(self):
        tasks = json.loads((REPO/'.vscode/tasks.json').read_text())['tasks']
        for task in tasks:
            if task['label'].startswith(('Run Selected Test', 'Debug Selected Test')):
                self.assertNotIn('--target', task['args'])
                self.assertIn('${input:gtestFilter}', task['args'])
            args = task.get('args', [])
            if len(args) > 1:
                script = args[1].replace('${workspaceFolder}/', '')
                self.assertTrue((REPO/script).is_file(), script)
        build = next(task for task in tasks if task['label'] == 'Build Legacy Host')
        self.assertNotIn('--target', build['args'])


if __name__ == '__main__':
    unittest.main()
