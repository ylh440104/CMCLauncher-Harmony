import { http } from '@kit.NetworkKit';
import { GameVersion } from '../model/LauncherModel';

const MANIFEST_URL = 'https://piston-meta.mojang.com/mc/game/version_manifest_v2.json';

interface RawVersion {
  id: string;
  type: string;
  url: string;
  time: string;
  releaseTime: string;
}

interface RawManifest {
  latest: RawManifestLatest;
  versions: RawVersion[];
}

interface RawManifestLatest {
  release: string;
  snapshot: string;
}

export async function fetchVersions(): Promise<GameVersion[]> {
  const client = http.createHttp();
  try {
    const response = await client.request(MANIFEST_URL, {
      method: http.RequestMethod.GET,
      expectDataType: http.HttpDataType.STRING,
      connectTimeout: 15000,
      readTimeout: 20000
    });
    if (response.responseCode !== 200) {
      throw new Error('manifest http ' + response.responseCode);
    }
    const manifest = JSON.parse(response.result as string) as RawManifest;
    const list: GameVersion[] = [];
    for (let index = 0; index < manifest.versions.length; index++) {
      const item = manifest.versions[index];
      list.push({
        id: item.id,
        type: item.type,
        url: item.url,
        releaseTime: item.releaseTime
      });
    }
    return list;
  } finally {
    client.destroy();
  }
}

export async function fetchVersionJson(url: string): Promise<string> {
  const client = http.createHttp();
  try {
    const response = await client.request(url, {
      method: http.RequestMethod.GET,
      expectDataType: http.HttpDataType.STRING,
      connectTimeout: 15000,
      readTimeout: 20000
    });
    if (response.responseCode !== 200) {
      throw new Error('version json http ' + response.responseCode);
    }
    return response.result as string;
  } finally {
    client.destroy();
  }
}