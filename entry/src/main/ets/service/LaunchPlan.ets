import { common } from '@kit.AbilityKit';
import { fileIo as fs } from '@kit.CoreFileKit';
import { Instance, Settings } from '../model/LauncherModel';

export interface LaunchPlan {
  mainClass: string;
  classpath: string;
  nativesDir: string;
  versionDir: string;
  assetsDir: string;
  assetIndex: string;
  jvmArgs: string[];
  gameArgs: string[];
}

interface AssetIndexRef {
  id: string;
}

interface LibraryArtifact {
  path: string;
}

interface LibraryDownloads {
  artifact?: LibraryArtifact;
}

interface LibraryLite {
  name: string;
  downloads?: LibraryDownloads;
  rules?: LibraryRule[];
}

interface LibraryRule {
  action: string;
  os?: LibraryOs;
}

interface LibraryOs {
  name?: string;
}

interface VersionJsonLite {
  id: string;
  mainClass: string;
  assets: string;
  assetIndex: AssetIndexRef;
  libraries: LibraryLite[];
}

const OS_NAME = 'linux';
const SEPARATOR = ':';

function join(base: string, child: string): string {
  if (base.endsWith('/')) {
    return base + child;
  }
  return base + '/' + child;
}

function ruleAllows(rules: LibraryRule[] | undefined): boolean {
  if (rules === undefined || rules.length === 0) {
    return true;
  }
  let allowed = false;
  for (let index = 0; index < rules.length; index++) {
    const rule = rules[index];
    let matches = true;
    if (rule.os !== undefined && rule.os.name !== undefined && rule.os.name !== OS_NAME) {
      matches = false;
    }
    if (matches) {
      allowed = rule.action === 'allow';
    }
  }
  return allowed;
}

export function buildLaunchPlan(
  context: common.UIAbilityContext,
  instance: Instance,
  settings: Settings,
  username: string,
  uuid: string
): LaunchPlan {
  const root = join(context.filesDir, 'minecraft');
  const versionDir = join(join(root, 'versions'), instance.gameVersion);
  const librariesDir = join(root, 'libraries');
  const assetsDir = join(root, 'assets');
  const nativesDir = join(join(root, 'natives'), instance.gameVersion);

  if (!fs.accessSync(nativesDir)) {
    fs.mkdirSync(nativesDir, true);
  }

  const versionJsonPath = join(versionDir, instance.gameVersion + '.json');
  const versionText = fs.readTextSync(versionJsonPath);
  const versionJson = JSON.parse(versionText) as VersionJsonLite;

  const classpath: string[] = [];
  classpath.push(join(versionDir, instance.gameVersion + '.jar'));
  for (let index = 0; index < versionJson.libraries.length; index++) {
    const library = versionJson.libraries[index];
    if (!ruleAllows(library.rules)) {
      continue;
    }
    const artifact = library.downloads?.artifact;
    if (artifact === undefined) {
      continue;
    }
    classpath.push(join(librariesDir, artifact.path));
  }

  const jvmArgs: string[] = [];
  jvmArgs.push('-Xmx' + settings.memoryMb.toString() + 'M');
  jvmArgs.push('-Xms' + settings.memoryMb.toString() + 'M');
  jvmArgs.push('-Djava.library.path=' + nativesDir);
  jvmArgs.push('-Dminecraft.launcher.brand=CMCLauncher');
  jvmArgs.push('-Dminecraft.launcher.version=1.0.0');
  jvmArgs.push('-Dos.name=Linux');
  if (settings.jvmArgs.length > 0) {
    const extra = settings.jvmArgs.split(' ');
    for (let index = 0; index < extra.length; index++) {
      if (extra[index].length > 0) {
        jvmArgs.push(extra[index]);
      }
    }
  }
  jvmArgs.push('-cp');
  jvmArgs.push(classpath.join(SEPARATOR));
  jvmArgs.push(versionJson.mainClass);

  const gameArgs: string[] = [];
  gameArgs.push('--username');
  gameArgs.push(username);
  gameArgs.push('--version');
  gameArgs.push(instance.gameVersion);
  gameArgs.push('--gameDir');
  gameArgs.push(versionDir);
  gameArgs.push('--assetsDir');
  gameArgs.push(assetsDir);
  gameArgs.push('--assetIndex');
  gameArgs.push(versionJson.assetIndex.id);
  gameArgs.push('--uuid');
  gameArgs.push(uuid);
  gameArgs.push('--accessToken');
  gameArgs.push('0');
  gameArgs.push('--userType');
  gameArgs.push('legacy');
  gameArgs.push('--versionType');
  gameArgs.push('CMCLauncher');

  return {
    mainClass: versionJson.mainClass,
    classpath: classpath.join(SEPARATOR),
    nativesDir: nativesDir,
    versionDir: versionDir,
    assetsDir: assetsDir,
    assetIndex: versionJson.assetIndex.id,
    jvmArgs: jvmArgs,
    gameArgs: gameArgs
  };
}