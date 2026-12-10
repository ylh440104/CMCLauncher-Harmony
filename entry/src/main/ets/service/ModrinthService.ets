import { http } from '@kit.NetworkKit';
import { fileIo as fs } from '@kit.CoreFileKit';

const API = 'https://api.modrinth.com/v2';

export interface ModProject {
  id: string;
  title: string;
  description: string;
  iconUrl: string;
  downloads: number;
  author: string;
  source: string;
}

interface ModrinthHit {
  project_id: string;
  title: string;
  description: string;
  icon_url: string;
  downloads: number;
  author: string;
}

interface ModrinthSearchResponse {
  hits: ModrinthHit[];
}

interface ModrinthFile {
  url: string;
  filename: string;
  primary: boolean;
}

interface ModrinthVersion {
  id: string;
  version_number: string;
  game_versions: string[];
  loaders: string[];
  files: ModrinthFile[];
}

async function getText(url: string): Promise<string> {
  const client = http.createHttp();
  try {
    const response = await client.request(url, {
      method: http.RequestMethod.GET,
      header: { 'Accept': 'application/json', 'User-Agent': 'CMCLauncher/1.0 (HarmonyOS)' },
      expectDataType: http.HttpDataType.STRING,
      connectTimeout: 20000,
      readTimeout: 30000
    });
    if (response.responseCode !== 200) {
      throw new Error('modrinth http ' + response.responseCode);
    }
    return response.result as string;
  } finally {
    client.destroy();
  }
}

export async function searchModrinth(query: string, gameVersion: string, loader: string): Promise<ModProject[]> {
  const facets = '[["project_type:mod"],["versions:' + gameVersion + '"],["categories:' + loader + '"]]';
  const url = API + '/search?query=' + encodeURIComponent(query) + '&limit=20&facets=' + encodeURIComponent(facets);
  const data = JSON.parse(await getText(url)) as ModrinthSearchResponse;
  const list: ModProject[] = [];
  for (let index = 0; index < data.hits.length; index++) {
    const hit = data.hits[index];
    list.push({
      id: hit.project_id,
      title: hit.title,
      description: hit.description,
      iconUrl: hit.icon_url,
      downloads: hit.downloads,
      author: hit.author,
      source: 'modrinth'
    });
  }
  return list;
}

async function downloadTo(url: string, target: string): Promise<void> {
  const client = http.createHttp();
  try {
    const response = await client.request(url, {
      method: http.RequestMethod.GET,
      expectDataType: http.HttpDataType.ARRAY_BUFFER,
      connectTimeout: 20000,
      readTimeout: 120000
    });
    if (response.responseCode !== 200) {
      throw new Error('modrinth download ' + response.responseCode);
    }
    const file = fs.openSync(target, fs.OpenMode.CREATE | fs.OpenMode.READ_WRITE | fs.OpenMode.TRUNC);
    try {
      fs.writeSync(file.fd, response.result as ArrayBuffer);
    } finally {
      fs.closeSync(file);
    }
  } finally {
    client.destroy();
  }
}

export async function installModrinthMod(projectId: string, gameVersion: string, loader: string, modsDir: string): Promise<string> {
  const url = API + '/project/' + projectId + '/version?game_versions=' + encodeURIComponent('["' + gameVersion + '"]') +
    '&loaders=' + encodeURIComponent('["' + loader + '"]');
  const versions = JSON.parse(await getText(url)) as ModrinthVersion[];
  if (versions.length === 0) {
    throw new Error('no compatible version');
  }
  const files = versions[0].files;
  let targetUrl = '';
  let filename = '';
  for (let index = 0; index < files.length; index++) {
    if (files[index].primary) {
      targetUrl = files[index].url;
      filename = files[index].filename;
    }
  }
  if (targetUrl.length === 0) {
    targetUrl = files[0].url;
    filename = files[0].filename;
  }
  if (!fs.accessSync(modsDir)) {
    fs.mkdirSync(modsDir, true);
  }
  const target = modsDir + '/' + filename;
  await downloadTo(targetUrl, target);
  return target;
}