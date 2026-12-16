// 核验 APK 中由 Qt qrc 嵌入的运行时资源，而不是错误地寻找 flutter_assets。
// Qt/Android.cmake 把 output/android-resources 编进 libRhineMusicDatabase_arm64-v8a.so；
// MusicBridge 同时由 Gradle 直接打入 APK assets，供 Lite 模式解包。
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { spawnSync } = require('node:child_process');

const root = path.resolve(__dirname, '..');
const apk = process.argv[2] ? path.resolve(process.argv[2]) : '';
const javaHome = process.argv[3] || process.env.JAVA_HOME || '';
if (!apk || !fs.existsSync(apk) || !javaHome) {
    console.error('用法：node scripts/verify-android-resources.cjs <apk> <JAVA_HOME>');
    process.exit(2);
}
const jar = path.join(javaHome, 'bin', process.platform === 'win32' ? 'jar.exe' : 'jar');
if (!fs.existsSync(jar)) {
    throw new Error(`找不到 JDK jar：${jar}`);
}
const nativeEntry = 'lib/arm64-v8a/libRhineMusicDatabase_arm64-v8a.so';
const directEntries = [nativeEntry, 'assets/MusicBridge/worker.cjs', 'assets/MusicBridge/ios-runtime.cjs'];
const listing = spawnSync(jar, ['tf', apk], { encoding: 'utf8', maxBuffer: 16 << 20 });
if (listing.status !== 0) {
    throw new Error(`无法读取 APK：${listing.stderr || listing.error || listing.status}`);
}
const entries = new Set(listing.stdout.split(/\r?\n/).map((entry) => entry.trim()));
const missing = directEntries.filter((entry) => !entries.has(entry));
if (missing.length > 0) {
    throw new Error(`APK 缺少直接资源/应用库：${missing.join(', ')}`);
}
for (const entry of directEntries.slice(1)) {
    console.log(`APK_ENTRY_OK ${entry}`);
}

const temporary = fs.mkdtempSync(path.join(os.tmpdir(), 'rhine-android-resources-'));
try {
    const extraction = spawnSync(jar, ['xf', apk, nativeEntry], {
        cwd: temporary,
        encoding: 'utf8',
        maxBuffer: 4 << 20,
    });
    if (extraction.status !== 0) {
        throw new Error(
            `无法解包 ${nativeEntry}：${extraction.stderr || extraction.error || extraction.status}`,
        );
    }
    const native = fs.readFileSync(path.join(temporary, ...nativeEntry.split('/')));
    const runtimeManifest = Buffer.from(`${JSON.stringify({ core: true }, null, 2)}\n`);
    const resources = [
        ['FFmpeg-LICENSE', fs.readFileSync(path.join(root, 'licenses/FFmpeg/COPYING.LGPLv2.1'))],
        ['NOTICE', fs.readFileSync(path.join(root, 'NOTICE'))],
        ['runtime-packages.json', runtimeManifest],
    ];
    for (const [name, expected] of resources) {
        const offset = native.indexOf(expected);
        if (offset < 0) {
            throw new Error(
                `${nativeEntry} 中找不到完整 ${name} 字节；请完整重建 Qt native，不要只复制资源或运行 --flutter-only。`,
            );
        }
        console.log(`QRC_CONTENT_OK ${name} bytes=${expected.length} offset=${offset}`);
    }
} finally {
    fs.rmSync(temporary, { recursive: true, force: true });
}
