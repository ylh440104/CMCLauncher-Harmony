import { http } from '@kit.NetworkKit';
import { fileIo as fs } from '@kit.CoreFileKit';
import { ModProject } from './ModrinthService';

const API = 'https://mod.mcimirror.top/curseforge/v1';
const GAME_ID = 432;
const CLASS_MOD = 6;

interface CurseForgeLogo {
  thumbnailUrl: string;
}

interface CurseForgeAuthor {
  name: string;
}

interface CurseForgeMod {
  id: number;
  name: string;
  summary: string;
  logo: CurseForgeLogo;
  downloadCount: number;
  authors: CurseForgeAuthor[];
}

interface CurseForgeSearchResponse {
  data: CurseForgeMod[];
}

interface CurseForgeFile {
  id: number;
  fileName: string;
  downloadUrl: string | null;
}

interface CurseForgeFilesResponse {
  data: CurseForgeFile[];
}

async function requestText(url: string, method: http.RequestMethod, body: string): Promise<string> {
  const client = http.createHttp();
  try {
    const header: Record<string, string> = { 'Accept': 'application/json', 'Content-Type': 'application/json' };
    const response = await client.request(url, {
      method: method,
      header: header,
      extraData: body,
      expectDataType: http.HttpDataType.STRING,
      connectTimeout: 20000,
      readTimeout: 30000
    });
    if (response.responseCode !== 200) {
      throw new Error('curseforge http ' + response.responseCode);
    }
    return response.result as string;
  } finally {
    client.destroy();
  }
}

function loaderType(loader: string): number {
  if (loader === 'forge') {
    return 1;
  }
  if (loader === 'fabric') {
    return 4;
  }
  if (loader === 'quilt') {
    return 5;
  }
  if (loader === 'neoforge') {
    return 6;
  }
  return 0;
}

export async function searchCurseForge(query: string, gameVersion: string, loader: string): Promise<ModProject[]> {
  const body = JSON.stringify({
    gameId: GAME_ID,
    classId: CLASS_MOD,
    searchFilter: query,
    gameVersion: gameVersion,
    modLoaderType: loaderType(loader),
    sortField: 2,
    sortOrder: 'desc',
    pageSize: 20,
    index: 0
  });
  const data = JSON.parse(await requestText(API + '/mods/search', http.RequestMethod.POST, body)) as CurseForgeSearchResponse;
  const list: ModProject[] = [];
  for (let index = 0; index < data.data.length; index++) {
    const item = data.data[index];
    const author = item.authors.length > 0 ? item.authors[0].name : '';
    list.push({
      id: item.id.toString(),
      title: item.name,
      description: item.summary,
      iconUrl: item.logo.thumbnailUrl,
      downloads: item.downloadCount,
      author: author,
      source: 'curseforge'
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
      throw new Error('curseforge download ' + response.responseCode);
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

export async function installCurseForgeMod(projectId: string, gameVersion: string, loader: string, modsDir: string): Promise<string> {
  const url = API + '/mods/' + projectId + '/files?gameVersion=' + encodeURIComponent(gameVersion) +
    '&modLoaderType=' + loaderType(loader).toString();
  const data = JSON.parse(await requestText(url, http.RequestMethod.GET, '')) as CurseForgeFilesResponse;
  if (data.data.length === 0) {
    throw new Error('no compatible file');
  }
  const file = data.data[0];
  let targetUrl = file.downloadUrl;
  if (targetUrl === null || targetUrl.length === 0) {
    targetUrl = API + '/mods/' + projectId + '/files/' + file.id.toString() + '/download';
  }
  if (!fs.accessSync(modsDir)) {
    fs.mkdirSync(modsDir, true);
  }
  const target = modsDir + '/' + file.fileName;
  await downloadTo(targetUrl, target);
  return target;
}