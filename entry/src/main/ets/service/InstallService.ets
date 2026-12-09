import { common } from '@kit.AbilityKit';
import { http } from '@kit.NetworkKit';
import { fileIo as fs } from '@kit.CoreFileKit';

export interface InstallProgress {
  stage: string;
  current: number;
  total: number;
  message: string;
}

export interface InstallResult {
  versionDir: string;
  mainClass: string;
  assetIndex: string;
  clientJar: string;
  versionJson: string;
  libraries: string[];
}

interface VersionDownloads {
  client?: DownloadInfo;
  server?: DownloadInfo;
}

interface DownloadInfo {
  url: string;
  sha1: string;
  size: number;
  path?: string;
}

interface LibraryEntry {
  name: string;
  downloads?: LibraryDownloads;
  rules?: LibraryRule[];
}

interface LibraryDownloads {
  artifact?: DownloadInfo;
}

interface LibraryRule {
  action: string;
  os?: LibraryOs;
}

interface LibraryOs {
  name?: string;
}

interface AssetIndexInfo {
  id: string;
  url: string;
  sha1: string;
  size: number;
}

interface VersionJson {
  id: string;
  mainClass: string;
  assets: string;
  assetIndex: AssetIndexInfo;
  downloads: VersionDownloads;
  libraries: LibraryEntry[];
}

const OS_NAME = 'linux';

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

async function downloadTo(url: string, target: string): Promise<void> {
  const client = http.createHttp();
  try {
    const response = await client.request(url, {
      method: http.RequestMethod.GET,
      expectDataType: http.HttpDataType.ARRAY_BUFFER,
      connectTimeout: 20000,
      readTimeout: 60000
    });
    if (response.responseCode !== 200) {
      throw new Error('download ' + response.responseCode + ' ' + url);
    }
    const buffer = response.result as ArrayBuffer;
    const file = fs.openSync(target, fs.OpenMode.CREATE | fs.OpenMode.READ_WRITE | fs.OpenMode.TRUNC);
    try {
      fs.writeSync(file.fd, buffer);
    } finally {
      fs.closeSync(file);
    }
  } finally {
    client.destroy();
  }
}

async function ensureDir(path: string): Promise<void> {
  if (!fs.accessSync(path)) {
    fs.mkdirSync(path, true);
  }
}

function join(base: string, child: string): string {
  if (base.endsWith('/')) {
    return base + child;
  }
  return base + '/' + child;
}

export async function installVersion(
  context: common.UIAbilityContext,
  versionId: string,
  versionUrl: string,
  onProgress: (progress: InstallProgress) => void
): Promise<InstallResult> {
  const root = join(context.filesDir, 'minecraft');
  const versionDir = join(join(root, 'versions'), versionId);
  const librariesDir = join(root, 'libraries');
  const assetsDir = join(root, 'assets');
  const indexesDir = join(assetsDir, 'indexes');

  onProgress({ stage: 'manifest', current: 0, total: 1, message: '读取版本信息' });
  const manifestClient = http.createHttp();
  let versionJson: VersionJson;
  let versionText = '';
  try {
    const response = await manifestClient.request(versionUrl, {
      method: http.RequestMethod.GET,
      expectDataType: http.HttpDataType.STRING,
      connectTimeout: 20000,
      readTimeout: 30000
    });
    if (response.responseCode !== 200) {
      throw new Error('version json ' + response.responseCode);
    }
    versionText = response.result as string;
    versionJson = JSON.parse(versionText) as VersionJson;
  } finally {
    manifestClient.destroy();
  }

  await ensureDir(versionDir);
  await ensureDir(librariesDir);
  await ensureDir(indexesDir);

  const versionJsonTarget = join(versionDir, versionId + '.json');
  const jsonFile = fs.openSync(versionJsonTarget, fs.OpenMode.CREATE | fs.OpenMode.READ_WRITE | fs.OpenMode.TRUNC);
  fs.writeSync(jsonFile.fd, versionText);
  fs.closeSync(jsonFile);

  const clientTarget = join(versionDir, versionId + '.jar');
  const clientInfo = versionJson.downloads.client;
  if (clientInfo === undefined) {
    throw new Error('client jar missing');
  }

  const libraries: string[] = [];
  const pending: DownloadInfo[] = [];
  for (let index = 0; index < versionJson.libraries.length; index++) {
    const library = versionJson.libraries[index];
    if (!ruleAllows(library.rules)) {
      continue;
    }
    const artifact = library.downloads?.artifact;
    if (artifact === undefined || artifact.path === undefined) {
      continue;
    }
    libraries.push(artifact.path);
    pending.push(artifact);
  }

  const total = pending.length + 2;
  let current = 0;

  onProgress({ stage: 'client', current: current, total: total, message: '下载客户端' });
  await downloadTo(clientInfo.url, clientTarget);
  current++;

  for (let index = 0; index < pending.length; index++) {
    const artifact = pending[index];
    const target = join(librariesDir, artifact.path as string);
    const parent = target.substring(0, target.lastIndexOf('/'));
    await ensureDir(parent);
    onProgress({
      stage: 'library',
      current: current,
      total: total,
      message: artifact.path as string
    });
    await downloadTo(artifact.url, target);
    current++;
  }

  const indexTarget = join(indexesDir, versionJson.assetIndex.id + '.json');
  onProgress({ stage: 'assets', current: current, total: total, message: '下载资源索引' });
  await downloadTo(versionJson.assetIndex.url, indexTarget);
  current++;

  onProgress({ stage: 'done', current: total, total: total, message: '安装完成' });

  return {
    versionDir: versionDir,
    mainClass: versionJson.mainClass,
    assetIndex: versionJson.assetIndex.id,
    clientJar: clientTarget,
    versionJson: versionJsonTarget,
    libraries: libraries
  };
}