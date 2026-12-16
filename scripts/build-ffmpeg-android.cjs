// 从固定发布包交叉编译 Qt Multimedia 需要的 FFmpeg arm64-v8a 共享库。
// 仅支持 Linux x86_64 构建机；Android NDK 的 prebuilt 目录也固定为 linux-x86_64。
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { spawnSync } = require('node:child_process');
const { createHash } = require('node:crypto');

const release = require('../vendor/ffmpeg/source.json');
const toolchain = require('./android-toolchain.cjs');

const prefix = path.resolve('output/dependencies/ffmpeg-android');
const source = path.resolve(`output/dependencies/ffmpeg-src/ffmpeg-${release.version}`);
const buildRoot = path.resolve('output/ffmpeg-android-build');
const archive = path.resolve(`output/dependencies/ffmpeg-${release.version}.tar.xz`);
const opensslPrefix = path.resolve('output/dependencies/openssl-android');
const libraries = ['avcodec', 'avformat', 'avutil', 'swresample', 'swscale'];
const disabledLibraries = ['avdevice', 'avfilter', 'postproc'];
const expectedNdkVersion = '30.0.16248370';
const androidApi = '28';
const hostTag = 'linux-x86_64';

function run(command, args, options = {}) {
    const result = spawnSync(command, args, { stdio: 'inherit', ...options });
    if (result.error) {
        throw result.error;
    }
    if (result.status !== 0) {
        throw new Error(`${command} exited with ${result.status}`);
    }
}

function installedLibraries(directory, library) {
    const libDirectory = path.join(directory, 'lib');
    if (!fs.existsSync(libDirectory)) {
        return [];
    }
    return fs
        .readdirSync(libDirectory)
        .filter((name) => name.startsWith(`lib${library}.so`))
        .map((name) => path.join(libDirectory, name));
}

function ffmpegPlugin(kit) {
    const directory = path.join(kit, 'plugins', 'multimedia');
    if (!fs.existsSync(directory)) {
        return '';
    }
    return (
        fs
            .readdirSync(directory)
            .filter((name) => name.includes('ffmpegmediaplugin') && name.endsWith('.so'))
            .map((name) => path.join(directory, name))[0] || ''
    );
}

function librariesInstalled(directory) {
    return libraries.every(
        (library) =>
            fs.existsSync(path.join(directory, 'lib', `lib${library}.so`)) &&
            fs.existsSync(path.join(directory, 'include', `lib${library}`, `${library}.h`)),
    );
}

function installStamp(directory) {
    return path.join(directory, '.rhine-ffmpeg-source.json');
}

function ready(directory) {
    if (!librariesInstalled(directory)) {
        return false;
    }
    try {
        const installed = JSON.parse(fs.readFileSync(installStamp(directory), 'utf8'));
        return installed.version === release.version && installed.sha256 === release.sha256;
    } catch {
        return false;
    }
}

function ndkVersion(ndk) {
    const properties = path.join(ndk || '', 'source.properties');
    if (!fs.existsSync(properties)) {
        return '';
    }
    const match = /^Pkg\.Revision\s*=\s*(.+)$/m.exec(fs.readFileSync(properties, 'utf8'));
    return match ? match[1].trim() : '';
}

function reportRows({ ndk = '', openssl = opensslPrefix } = {}) {
    const actualNdkVersion = ndkVersion(ndk);
    return [
        [
            `FFmpeg ${release.version} (${release.license})`,
            release.download,
            /^\d+\.\d+\.\d+$/.test(release.version) && /^[0-9a-f]{64}$/.test(release.sha256),
        ],
        ['source ffmpeg', source, fs.existsSync(path.join(source, '.extracted'))],
        ['FFmpeg NDK', `${ndk} (${actualNdkVersion || 'missing'})`, actualNdkVersion === expectedNdkVersion],
        [
            'FFmpeg OpenSSL pkg-config',
            path.join(openssl, 'lib', 'pkgconfig', 'openssl.pc'),
            fs.existsSync(path.join(openssl, 'lib', 'pkgconfig', 'openssl.pc')),
        ],
        [
            'FFmpeg prefix',
            `${prefix} (${libraries.map((name) => `lib${name}.so*`).join(', ')})`,
            ready(prefix),
        ],
    ];
}

function kitReportRows(kit) {
    const plugin = ffmpegPlugin(kit);
    return [
        [
            'kit FFmpeg plugin',
            plugin || path.join(kit, 'plugins', 'multimedia', '*ffmpegmediaplugin*.so'),
            plugin !== '',
        ],
        ...libraries.map((library) => {
            const installed = installedLibraries(kit, library);
            return [
                `kit FFmpeg ${library}`,
                installed.join(', ') || path.join(kit, 'lib', `lib${library}.so*`),
                installed.length > 0,
            ];
        }),
    ];
}

function assertKit(kit) {
    const missing = kitReportRows(kit)
        .filter((row) => !row[2])
        .map((row) => row[1]);
    if (missing.length > 0) {
        throw new Error(
            `Qt kit 的 FFmpeg 后端不完整，缺少：\n  ${missing.join('\n  ')}\n` +
                '若 qtmultimedia 已在旧 kit 中安装，请用 npm run build:qt:android -- --force 重编。',
        );
    }
}

function ensureSource() {
    const sourceStamp = path.join(source, '.extracted');
    const expectedStamp = `${release.version}\n${release.sha256}\n`;
    if (fs.existsSync(sourceStamp) && fs.readFileSync(sourceStamp, 'utf8') === expectedStamp) {
        return;
    }
    fs.mkdirSync(path.dirname(archive), { recursive: true });
    if (!fs.existsSync(archive)) {
        run('curl', ['-L', '--fail', '--retry', '3', release.download, '-o', archive]);
    }
    const digest = createHash('sha256').update(fs.readFileSync(archive)).digest('hex');
    if (digest !== release.sha256) {
        throw new Error(`FFmpeg checksum mismatch: expected ${release.sha256}, got ${digest}`);
    }
    fs.rmSync(source, { recursive: true, force: true });
    fs.mkdirSync(path.dirname(source), { recursive: true });
    // -m 跳过 mtime 恢复，与 OpenSSL 解包一致，避免受限构建环境的 utime 权限问题。
    run('tar', ['xmf', archive, '-C', path.dirname(source)]);
    if (!fs.existsSync(path.join(source, 'configure'))) {
        throw new Error('FFmpeg source tree is incomplete after extraction');
    }
    fs.writeFileSync(sourceStamp, expectedStamp);
}

function assertBuildInputs(ndk, openssl) {
    if (process.platform !== 'linux' || process.arch !== 'x64') {
        throw new Error('FFmpeg Android cross-build requires a Linux x86_64 host (linux-x86_64 NDK tools).');
    }
    const actualNdkVersion = ndkVersion(ndk);
    if (actualNdkVersion !== expectedNdkVersion) {
        throw new Error(
            `FFmpeg Android requires NDK ${expectedNdkVersion}, got ${actualNdkVersion || 'unknown'} at ${ndk}`,
        );
    }
    const requiredOpenSslFiles = [
        'include/openssl/ssl.h',
        'lib/libssl.a',
        'lib/libcrypto.a',
        'lib/pkgconfig/openssl.pc',
    ];
    const missing = requiredOpenSslFiles.filter((file) => !fs.existsSync(path.join(openssl, file)));
    if (missing.length > 0) {
        throw new Error(
            `FFmpeg 需要项目现有的静态 OpenSSL，以下文件缺失：${missing.join(', ')}\n` +
                '先运行 npm run build:qt:android -- --openssl-only。',
        );
    }
}

function buildFfmpeg({ ndk, openssl = opensslPrefix, force = false, jobs } = {}) {
    const parallelJobs =
        jobs || process.env.RHINE_BUILD_JOBS || String(Math.max(4, Math.min(8, os.cpus().length)));
    assertBuildInputs(ndk, openssl);
    if (ready(prefix) && !force) {
        console.log(`FFmpeg: already built (${release.version}, ${libraries.join('/')})`);
        return;
    }
    ensureSource();

    const llvm = path.join(ndk, 'toolchains', 'llvm', 'prebuilt', hostTag);
    const bin = path.join(llvm, 'bin');
    const sysroot = path.join(llvm, 'sysroot');
    const target = `aarch64-linux-android${androidApi}`;
    const tools = {
        cc: path.join(bin, `${target}-clang`),
        cxx: path.join(bin, `${target}-clang++`),
        ar: path.join(bin, 'llvm-ar'),
        ranlib: path.join(bin, 'llvm-ranlib'),
        nm: path.join(bin, 'llvm-nm'),
        strip: path.join(bin, 'llvm-strip'),
    };
    const missingTools = Object.entries(tools).filter((entry) => !fs.existsSync(entry[1]));
    if (!fs.existsSync(sysroot) || missingTools.length > 0) {
        throw new Error(
            `NDK LLVM 工具链不完整：${missingTools.map(([name, file]) => `${name}=${file}`).join(', ')}; ` +
                `sysroot=${sysroot}`,
        );
    }

    // 不沿用旧 configure 缓存，也不污染源码树；强制重建时同时清掉旧安装，避免已禁用库残留。
    fs.rmSync(buildRoot, { recursive: true, force: true });
    fs.rmSync(prefix, { recursive: true, force: true });
    fs.mkdirSync(buildRoot, { recursive: true });
    const environment = {
        ...process.env,
        ANDROID_NDK_ROOT: ndk,
        PATH: `${bin}:${process.env.PATH}`,
        // 只准找到同一份 OpenSSL 3.5.9；宿主的 .pc 或其他架构库不能混入交叉链接。
        PKG_CONFIG_LIBDIR: path.join(openssl, 'lib', 'pkgconfig'),
        PKG_CONFIG_PATH: '',
    };
    const args = [
        `--prefix=${prefix}`,
        '--enable-cross-compile',
        '--target-os=android',
        '--arch=aarch64',
        '--cpu=armv8-a',
        `--cc=${tools.cc}`,
        `--cxx=${tools.cxx}`,
        `--ar=${tools.ar}`,
        `--ranlib=${tools.ranlib}`,
        `--nm=${tools.nm}`,
        `--strip=${tools.strip}`,
        `--sysroot=${sysroot}`,
        `--sysinclude=${path.join(sysroot, 'usr', 'include')}`,
        '--enable-shared',
        '--disable-static',
        '--disable-programs',
        '--disable-doc',
        '--disable-debug',
        '--enable-pic',
        '--enable-neon',
        '--enable-pthreads',
        '--enable-jni',
        '--enable-mediacodec',
        '--enable-network',
        '--enable-openssl',
        '--pkg-config=pkg-config',
        '--pkg-config-flags=--static',
        '--disable-autodetect',
        '--disable-avdevice',
        '--disable-avfilter',
        // FFmpeg 9.0.2 已移除 libpostproc，旧版 --disable-postproc 会直接报
        // Unknown option；disabledLibraries 仍保留安装残留检查。
        // n9.0.2 configure: OpenSSL>=3 只在 `gpl && !gplv3 && !nonfree` 时要求
        // version3；这里 GPL/nonfree 均关，故保持 LGPL-2.1-or-later，不擅自升到 v3。
        '--disable-gpl',
        '--disable-version3',
        '--disable-nonfree',
        `--extra-cflags=-I${path.join(openssl, 'include')} -fPIC`,
        `--extra-ldflags=-L${path.join(openssl, 'lib')} -Wl,-z,max-page-size=16384`,
    ];
    console.log(`FFmpeg: configure ${release.version} (aarch64, API ${androidApi}, shared, OpenSSL static)`);
    run(path.join(source, 'configure'), args, { cwd: buildRoot, env: environment });
    console.log(`FFmpeg: build (-j${parallelJobs})`);
    run('make', [`-j${parallelJobs}`], { cwd: buildRoot, env: environment });
    run('make', ['install'], { cwd: buildRoot, env: environment });
    if (!librariesInstalled(prefix)) {
        throw new Error(`FFmpeg install is incomplete: ${prefix}`);
    }
    const unwanted = disabledLibraries.filter((library) => installedLibraries(prefix, library).length > 0);
    if (unwanted.length > 0) {
        throw new Error(`FFmpeg install contains disabled libraries: ${unwanted.join(', ')}`);
    }
    // 只有完整安装且禁用库检查通过后才写指纹；同路径旧版本不能冒充当前锁定版本。
    fs.writeFileSync(
        installStamp(prefix),
        `${JSON.stringify({ version: release.version, sha256: release.sha256 }, null, 2)}\n`,
    );
    if (!ready(prefix)) {
        throw new Error(`FFmpeg install stamp does not match ${release.version} (${release.sha256})`);
    }
    console.log(`FFmpeg: installed ${libraries.map((name) => `lib${name}.so`).join(', ')} to ${prefix}`);
}

function main() {
    const sdk = toolchain.sdkRoot();
    const ndk = toolchain.ndkRoot(sdk);
    if (process.argv.includes('--check')) {
        console.log('FFmpeg for Android 构建前置条件：');
        for (const [label, value, ok] of reportRows({ ndk })) {
            console.log(`  ${ok ? ' ok ' : 'MISS'}  ${label}: ${value}`);
        }
        return;
    }
    buildFfmpeg({ ndk, force: process.argv.includes('--force') });
}

if (require.main === module) {
    main();
}

module.exports = {
    buildFfmpeg,
    assertKit,
    kitReportRows,
    prefix,
    release,
    reportRows,
    source,
};
