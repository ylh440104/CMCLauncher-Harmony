import { common } from '@kit.AbilityKit';
import { http } from '@kit.NetworkKit';
import { fileIo as fs } from '@kit.CoreFileKit';
import { zlib } from '@kit.BasicServicesKit';

interface JdkSource {
  version: number;
  url: string;
  sha256: string;
}

const SOURCES: JdkSource[] = [
  {
    version: 17,
    url: 'https://github.com/ylh440104/CMCLauncher-Harmony/releases/download/jdk-runtimes/jdk17-ohos-full-v5.zip',
    sha256: '0e26b0dece38156838456cfb12058d863aa9856cdd8fd648f06f9bc5e91f8ecd'
  },
  {
    version: 21,
    url: 'https://github.com/ylh440104/CMCLauncher-Harmony/releases/download/jdk-runtimes/jdk21-ohos-full-v7.zip',
    sha256: '21556d0d4fc5eea09ba27068cf8a96803bb1667b35adbc8495fdc5f831316275'
  },
  {
    version: 25,
    url: 'https://github.com/ylh440104/CMCLauncher-Harmony/releases/download/jdk-runtimes/jdk25-ohos-full-v2.zip',
    sha256: 'd8e31df5d199a9b34d6d13c188b71af19c2fb1738da7bf3c6eeaed89a0a37538'
  }
];

export interface JdkProgress {
  stage: string;
  received: number;
  total: number;
}

function sourceFor(major: number): JdkSource {
  for (let index = 0; index < SOURCES.length; index++) {
    if (SOURCES[index].version === major) {
      return SOURCES[index];
    }
  }
  return SOURCES[1];
}

function removeTree(path: string): void {
  if (!fs.accessSync(path)) {
    return;
  }
  const names = fs.listFileSync(path);
  for (let index = 0; index < names.length; index++) {
    const child = path + '/' + names[index];
    const stat = fs.statSync(child);
    if (stat.isDirectory()) {
      removeTree(child);
    } else {
      fs.unlinkSync(child);
    }
  }
  fs.rmdirSync(path);
}

async function download(url: string, target: string, onProgress: (progress: JdkProgress) => void): Promise<void> {
  const client = http.createHttp();
  try {
    const file = fs.openSync(target, fs.OpenMode.CREATE | fs.OpenMode.READ_WRITE | fs.OpenMode.TRUNC);
    let received = 0;
    let total = 0;
    const writeChunk = (chunk: ArrayBuffer): void => {
      fs.writeSync(file.fd, chunk);
      received += chunk.byteLength;
      onProgress({ stage: 'download', received: received, total: total });
    };
    const response = await client.requestInStream(url, {
      method: http.RequestMethod.GET,
      connectTimeout: 30000,
      readTimeout: 600000
    }, (chunk: ArrayBuffer) => {
      writeChunk(chunk);
    });
    total = Number(response.header['content-length'] ?? '0');
    fs.closeSync(file);
    if (response.responseCode !== 200) {
      throw new Error('jdk download ' + response.responseCode);
    }
  } finally {
    client.destroy();
  }
}

export async function ensureJdk(context: common.UIAbilityContext, major: number, onProgress: (progress: JdkProgress) => void): Promise<string> {
  const root = context.filesDir + '/jdk';
  const target = root + '/' + major.toString();
  if (fs.accessSync(target + '/lib/server/libjvm.so')) {
    return target;
  }
  if (!fs.accessSync(root)) {
    fs.mkdirSync(root, true);
  }
  const source = sourceFor(major);
  const zip = context.cacheDir + '/jdk-' + major.toString() + '.zip';
  const stage = context.cacheDir + '/jdk-stage-' + major.toString();
  if (fs.accessSync(stage)) {
    removeTree(stage);
  }
  await download(source.url, zip, onProgress);
  onProgress({ stage: 'extract', received: 0, total: 0 });
  await zlib.decompressFile(zip, stage);
  if (fs.accessSync(target)) {
    removeTree(target);
  }
  fs.renameSync(stage, target);
  fs.unlinkSync(zip);
  return target;
}