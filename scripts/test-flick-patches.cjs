// 回归：0002 补丁新增 spatial.rs，还原时不能把这个未跟踪文件交给 git checkout。
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { spawnSync } = require('node:child_process');
const test = require('node:test');
const { applyFlickPatches, restoreFlickPatches } = require('./flick-patches.cjs');

const git = (cwd, args) =>
    spawnSync('git', ['-C', cwd, ...args], {
        encoding: 'utf8',
        env: {
            ...process.env,
            GIT_AUTHOR_NAME: 'test',
            GIT_AUTHOR_EMAIL: 'test@example.invalid',
            GIT_COMMITTER_NAME: 'test',
            GIT_COMMITTER_EMAIL: 'test@example.invalid',
        },
    });

test('restoreFlickPatches restores tracked files and removes patch-added files', () => {
    const root = fs.mkdtempSync(path.join(os.tmpdir(), 'rhine-flick-patches-'));
    try {
        const submodule = path.join(root, 'third_party', 'Flick');
        const patchDir = path.join(root, 'patches', 'flick');
        fs.mkdirSync(path.join(submodule, 'rust', 'src', 'audio'), { recursive: true });
        fs.mkdirSync(patchDir, { recursive: true });
        fs.writeFileSync(path.join(submodule, 'rust', 'src', 'audio', 'engine.rs'), 'base\n');
        assert.equal((git(submodule, ['init', '-q']).status), 0);
        git(submodule, ['config', 'user.name', 'test']);
        git(submodule, ['config', 'user.email', 'test@example.invalid']);
        git(submodule, ['config', 'core.autocrlf', 'false']);
        assert.equal(git(submodule, ['add', '.']).status, 0);
        assert.equal(git(submodule, ['commit', '-qm', 'base']).status, 0);

        fs.appendFileSync(path.join(submodule, 'rust', 'src', 'audio', 'engine.rs'), 'patched\n');
        fs.writeFileSync(path.join(submodule, 'rust', 'src', 'audio', 'spatial.rs'), 'new file\n');
        assert.equal(git(submodule, ['add', '-A']).status, 0);
        const patch = git(submodule, ['diff', '--cached']);
        assert.equal(patch.status, 0);
        assert.match(patch.stdout, /new file mode/);
        fs.writeFileSync(path.join(patchDir, '0002-test.patch'), patch.stdout);
        assert.equal(git(submodule, ['reset', '--hard', 'HEAD']).status, 0);
        assert.equal(git(submodule, ['clean', '-fd']).status, 0);

        assert.deepEqual(applyFlickPatches(root), ['0002-test.patch']);
        assert.equal(fs.existsSync(path.join(submodule, 'rust', 'src', 'audio', 'spatial.rs')), true);

        restoreFlickPatches(root);
        assert.equal(fs.existsSync(path.join(submodule, 'rust', 'src', 'audio', 'spatial.rs')), false);
        assert.equal(
            fs.readFileSync(path.join(submodule, 'rust', 'src', 'audio', 'engine.rs'), 'utf8'),
            'base\n',
        );
        assert.equal(git(submodule, ['status', '--porcelain']).stdout.trim(), '');
    } finally {
        fs.rmSync(root, { recursive: true, force: true });
    }
});
