'use strict';
// Per-folder IntelliSense for AVR firmware in VS Code (cpptools custom
// configuration provider).
//
// A file is firmware if a folder above it (inside the workspace) has a Makefile
// that sets CC to avr-gcc. Such files get avr-gcc with the MCU, F_CPU, -std and
// -I flags read from that Makefile, so new files and Makefile edits need no
// action. For every other file this provider declines and cpptools uses the
// regular settings in .vscode/c_cpp_properties.json (host compiler).

const vscode = require('vscode');
const fs = require('fs');
const os = require('os');
const path = require('path');

const EXTENSION_ID = 'rpm-local.avr-intellisense';
const CPPTOOLS_API_VERSION = 5;

/** Makefile path -> parsed settings (null if it is not an avr-gcc Makefile). */
const makefileCache = new Map();

function readVar(text, name) {
    const m = text.match(new RegExp('^\\s*' + name + '\\s*[:?+]?=\\s*(.*)$', 'm'));
    return m ? m[1].trim() : undefined;
}

function parseMakefile(makefile) {
    if (makefileCache.has(makefile)) {
        return makefileCache.get(makefile);
    }
    let parsed = null;
    try {
        const text = fs.readFileSync(makefile, 'utf8');
        const cc = readVar(text, 'CC');
        if (cc && /^avr-gcc\b/.test(cc)) {
            const dir = path.dirname(makefile);
            const mcu = readVar(text, 'MCU');
            const fcpu = readVar(text, 'F_CPU');
            const std = (text.match(/-std=(\S+)/) || [])[1];
            const includes = [...text.matchAll(/-I\s*(\S+)/g)]
                .map((m) => path.resolve(dir, m[1]))
                .filter((p) => !p.includes('$('));
            parsed = {
                includePath: [dir, path.join(dir, 'src'), ...includes],
                defines: fcpu ? ['F_CPU=' + fcpu] : [],
                compilerArgs: mcu ? ['-mmcu=' + mcu] : [],
                standard: std || 'c11',
            };
        }
    } catch (_) {
        parsed = null;
    }
    makefileCache.set(makefile, parsed);
    return parsed;
}

/** Nearest avr-gcc Makefile above the file, stopping at the workspace folder. */
function firmwareSettingsFor(uri) {
    if (uri.scheme !== 'file') {
        return null;
    }
    const folder = vscode.workspace.getWorkspaceFolder(uri);
    if (!folder) {
        return null;
    }
    const root = path.resolve(folder.uri.fsPath).toLowerCase();
    let dir = path.dirname(path.resolve(uri.fsPath));
    while (dir.toLowerCase().startsWith(root)) {
        const makefile = path.join(dir, 'Makefile');
        if (fs.existsSync(makefile)) {
            const parsed = parseMakefile(makefile);
            if (parsed) {
                return parsed;
            }
        }
        const parent = path.dirname(dir);
        if (parent === dir) {
            break;
        }
        dir = parent;
    }
    return null;
}

/** Setting, then the Arduino AVR core (newest), then PATH. */
function findAvrGcc() {
    const configured = vscode.workspace.getConfiguration('rpmAvr').get('compilerPath');
    if (configured) {
        return configured;
    }
    const exe = process.platform === 'win32' ? 'avr-gcc.exe' : 'avr-gcc';
    const arduinoRoots = process.platform === 'win32'
        ? [path.join(process.env.LOCALAPPDATA || '', 'Arduino15')]
        : [path.join(os.homedir(), '.arduino15'), path.join(os.homedir(), 'Library', 'Arduino15')];
    for (const root of arduinoRoots) {
        const tools = path.join(root, 'packages', 'arduino', 'tools', 'avr-gcc');
        try {
            const versions = fs.readdirSync(tools).sort().reverse();
            for (const v of versions) {
                const candidate = path.join(tools, v, 'bin', exe);
                if (fs.existsSync(candidate)) {
                    return candidate;
                }
            }
        } catch (_) {
            // not installed here
        }
    }
    for (const dir of (process.env.PATH || '').split(path.delimiter)) {
        const candidate = path.join(dir, exe);
        if (dir && fs.existsSync(candidate)) {
            return candidate;
        }
    }
    return undefined;
}

async function activate(context) {
    const cpptools = vscode.extensions.getExtension('ms-vscode.cpptools');
    if (!cpptools) {
        return;
    }
    const exportsApi = cpptools.isActive ? cpptools.exports : await cpptools.activate();
    const api = exportsApi && exportsApi.getApi ? exportsApi.getApi(CPPTOOLS_API_VERSION) : undefined;
    if (!api) {
        return;
    }

    let compilerPath = findAvrGcc();
    if (!compilerPath) {
        vscode.window.showWarningMessage(
            'RPM AVR IntelliSense: avr-gcc not found. Install it with ' +
            '"arduino-cli core install arduino:avr" or set rpmAvr.compilerPath.');
    }

    const provider = {
        name: 'RPM AVR firmware',
        extensionId: EXTENSION_ID,
        async canProvideConfiguration(uri) {
            return Boolean(compilerPath && firmwareSettingsFor(uri));
        },
        async provideConfigurations(uris) {
            const items = [];
            for (const uri of uris) {
                const s = compilerPath && firmwareSettingsFor(uri);
                if (s) {
                    items.push({
                        uri,
                        configuration: {
                            includePath: s.includePath,
                            defines: s.defines,
                            intelliSenseMode: 'gcc-x86',
                            standard: s.standard,
                            compilerPath,
                            compilerArgs: s.compilerArgs,
                        },
                    });
                }
            }
            return items;
        },
        async canProvideBrowseConfiguration() { return false; },
        async provideBrowseConfiguration() { return null; },
        async canProvideBrowseConfigurationsPerFolder() { return false; },
        async provideFolderBrowseConfiguration() { return null; },
        dispose() {},
    };

    api.registerCustomConfigurationProvider(provider);
    api.notifyReady(provider);

    const refresh = () => {
        makefileCache.clear();
        compilerPath = findAvrGcc();
        api.didChangeCustomConfiguration(provider);
    };
    const watcher = vscode.workspace.createFileSystemWatcher('**/Makefile');
    watcher.onDidChange(refresh);
    watcher.onDidCreate(refresh);
    watcher.onDidDelete(refresh);
    context.subscriptions.push(
        watcher,
        api,
        vscode.workspace.onDidChangeConfiguration((e) => {
            if (e.affectsConfiguration('rpmAvr')) {
                refresh();
            }
        }));
}

function deactivate() {}

module.exports = { activate, deactivate };
