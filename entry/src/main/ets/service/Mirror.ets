export const BMCLAPI = 'https://bmclapi2.bangbang93.com';

export function manifestUrl(): string {
  return BMCLAPI + '/mc/game/version_manifest_v2.json';
}

export function versionJsonUrl(versionId: string): string {
  return BMCLAPI + '/version/' + versionId + '/json';
}

export function clientJarUrl(versionId: string): string {
  return BMCLAPI + '/version/' + versionId + '/client';
}

export function mirrorDownloadUrl(url: string): string {
  const libraryHost = 'https://libraries.minecraft.net/';
  const assetHost = 'https://resources.download.minecraft.net/';
  if (url.startsWith(libraryHost)) {
    return BMCLAPI + '/maven/' + url.substring(libraryHost.length);
  }
  if (url.startsWith(assetHost)) {
    return BMCLAPI + '/assets/' + url.substring(assetHost.length);
  }
  return url;
}

export function assetObjectUrl(hash: string): string {
  return BMCLAPI + '/assets/' + hash.substring(0, 2) + '/' + hash;
}