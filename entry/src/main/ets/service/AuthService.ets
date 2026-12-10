import { http } from '@kit.NetworkKit';
import { util } from '@kit.ArkTS';
import { Account } from '../model/LauncherModel';

const CLIENT_ID = '83f53fbe-e649-4cab-b616-d443d4b121a5';
const SCOPE = 'XboxLive.signin offline_access';
const DEVICE_CODE_URL = 'https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode';
const TOKEN_URL = 'https://login.microsoftonline.com/consumers/oauth2/v2.0/token';
const XBL_URL = 'https://user.auth.xboxlive.com/user/authenticate';
const XSTS_URL = 'https://xsts.auth.xboxlive.com/xsts/authorize';
const MC_LOGIN_URL = 'https://api.minecraftservices.com/authentication/login_with_xbox';
const MC_PROFILE_URL = 'https://api.minecraftservices.com/minecraft/profile';

export interface DeviceCodeInfo {
  deviceCode: string;
  userCode: string;
  verificationUri: string;
  interval: number;
  expiresIn: number;
}

export interface MicrosoftToken {
  accessToken: string;
  refreshToken: string;
}

interface DeviceCodeResponse {
  device_code: string;
  user_code: string;
  verification_uri: string;
  interval: number;
  expires_in: number;
}

interface TokenResponse {
  access_token?: string;
  refresh_token?: string;
  error?: string;
  error_description?: string;
}

interface XuiClaim {
  uhs: string;
}

interface DisplayClaims {
  xui: XuiClaim[];
}

interface XblResponse {
  Token: string;
  DisplayClaims: DisplayClaims;
}

interface McLoginResponse {
  access_token: string;
}

interface McProfileResponse {
  id: string;
  name: string;
}

interface YggdrasilProfile {
  id: string;
  name: string;
}

interface XblProperties {
  AuthMethod: string;
  SiteName: string;
  RpsTicket: string;
}
interface XblRequest {
  Properties: XblProperties;
  RelyingParty: string;
  TokenType: string;
}
interface XstsProperties {
  SandboxId: string;
  UserTokens: string[];
}
interface XstsRequest {
  Properties: XstsProperties;
  RelyingParty: string;
  TokenType: string;
}
interface McLoginRequest {
  identityToken: string;
}
interface YggdrasilAgent {
  name: string;
  version: number;
}
interface YggdrasilRequest {
  username: string;
  password: string;
  agent: YggdrasilAgent;
  requestUser: boolean;
}
interface YggdrasilResponse {
  accessToken: string;
  selectedProfile: YggdrasilProfile;
}

async function postForm(url: string, body: string): Promise<string> {
  const client = http.createHttp();
  try {
    const response = await client.request(url, {
      method: http.RequestMethod.POST,
      header: { 'Content-Type': 'application/x-www-form-urlencoded' },
      extraData: body,
      expectDataType: http.HttpDataType.STRING,
      connectTimeout: 20000,
      readTimeout: 30000
    });
    if (response.responseCode !== 200) {
      throw new Error('http ' + response.responseCode + ' ' + (response.result as string));
    }
    return response.result as string;
  } finally {
    client.destroy();
  }
}

async function postJson(url: string, body: string, bearer: string): Promise<string> {
  const client = http.createHttp();
  try {
    const header: Record<string, string> = { 'Content-Type': 'application/json', 'Accept': 'application/json' };
    if (bearer.length > 0) {
      header['Authorization'] = 'Bearer ' + bearer;
    }
    const response = await client.request(url, {
      method: http.RequestMethod.POST,
      header: header,
      extraData: body,
      expectDataType: http.HttpDataType.STRING,
      connectTimeout: 20000,
      readTimeout: 30000
    });
    if (response.responseCode !== 200) {
      throw new Error('http ' + response.responseCode + ' ' + (response.result as string));
    }
    return response.result as string;
  } finally {
    client.destroy();
  }
}

async function getJson(url: string, bearer: string): Promise<string> {
  const client = http.createHttp();
  try {
    const header: Record<string, string> = { 'Accept': 'application/json' };
    if (bearer.length > 0) {
      header['Authorization'] = 'Bearer ' + bearer;
    }
    const response = await client.request(url, {
      method: http.RequestMethod.GET,
      header: header,
      expectDataType: http.HttpDataType.STRING,
      connectTimeout: 20000,
      readTimeout: 30000
    });
    if (response.responseCode !== 200) {
      throw new Error('http ' + response.responseCode + ' ' + (response.result as string));
    }
    return response.result as string;
  } finally {
    client.destroy();
  }
}

export async function startMicrosoftDeviceCode(): Promise<DeviceCodeInfo> {
  const body = 'client_id=' + encodeURIComponent(CLIENT_ID) + '&scope=' + encodeURIComponent(SCOPE);
  const text = await postForm(DEVICE_CODE_URL, body);
  const data = JSON.parse(text) as DeviceCodeResponse;
  return {
    deviceCode: data.device_code,
    userCode: data.user_code,
    verificationUri: data.verification_uri,
    interval: data.interval,
    expiresIn: data.expires_in
  };
}

export async function pollMicrosoftToken(deviceCode: string): Promise<MicrosoftToken | null> {
  const body = 'grant_type=' + encodeURIComponent('urn:ietf:params:oauth:grant-type:device_code') +
    '&client_id=' + encodeURIComponent(CLIENT_ID) +
    '&device_code=' + encodeURIComponent(deviceCode);
  const client = http.createHttp();
  try {
    const response = await client.request(TOKEN_URL, {
      method: http.RequestMethod.POST,
      header: { 'Content-Type': 'application/x-www-form-urlencoded' },
      extraData: body,
      expectDataType: http.HttpDataType.STRING,
      connectTimeout: 20000,
      readTimeout: 30000
    });
    const data = JSON.parse(response.result as string) as TokenResponse;
    if (response.responseCode === 200 && data.access_token !== undefined && data.refresh_token !== undefined) {
      return { accessToken: data.access_token, refreshToken: data.refresh_token };
    }
    if (data.error === 'authorization_pending' || data.error === 'slow_down') {
      return null;
    }
    throw new Error(data.error_description !== undefined ? data.error_description : 'token request failed');
  } finally {
    client.destroy();
  }
}

async function exchangeXboxLive(msToken: string): Promise<McProfileResponse> {
  const xblPayload: XblRequest = {
    Properties: { AuthMethod: 'RPS', SiteName: 'user.auth.xboxlive.com', RpsTicket: 'd=' + msToken },
    RelyingParty: 'http://auth.xboxlive.com',
    TokenType: 'JWT'
  };
  const xblBody = JSON.stringify(xblPayload);
  const xbl = JSON.parse(await postJson(XBL_URL, xblBody, '')) as XblResponse;
  const xstsPayload: XstsRequest = {
    Properties: { SandboxId: 'RETAIL', UserTokens: [xbl.Token] },
    RelyingParty: 'rp://api.minecraftservices.com/',
    TokenType: 'JWT'
  };
  const xstsBody = JSON.stringify(xstsPayload);
  const xsts = JSON.parse(await postJson(XSTS_URL, xstsBody, '')) as XblResponse;
  const identity = 'XBL3.0 x=' + xsts.DisplayClaims.xui[0].uhs + ';' + xsts.Token;
  const login = JSON.parse(await postJson(MC_LOGIN_URL, JSON.stringify({ identityToken: identity } as McLoginRequest), '')) as McLoginResponse;
  return JSON.parse(await getJson(MC_PROFILE_URL, login.access_token)) as McProfileResponse;
}

export async function completeMicrosoftLogin(token: MicrosoftToken): Promise<Account> {
  const profile = await exchangeXboxLive(token.accessToken);
  return {
    name: profile.name,
    uuid: profile.id,
    type: 'microsoft',
    accessToken: token.accessToken,
    refreshToken: token.refreshToken
  };
}

function normalizeServer(server: string): string {
  let value = server.trim();
  if (!value.startsWith('http://') && !value.startsWith('https://')) {
    value = 'https://' + value;
  }
  while (value.endsWith('/')) {
    value = value.substring(0, value.length - 1);
  }
  return value;
}

export async function loginThirdParty(server: string, username: string, password: string): Promise<Account> {
  const base = normalizeServer(server);
  const payload: YggdrasilRequest = {
    username: username,
    password: password,
    agent: { name: 'Minecraft', version: 1 },
    requestUser: false
  };
  const body = JSON.stringify(payload);
  const text = await postJson(base + '/authserver/authenticate', body, '');
  const data = JSON.parse(text) as YggdrasilResponse;
  return {
    name: data.selectedProfile.name,
    uuid: data.selectedProfile.id,
    type: 'thirdparty',
    accessToken: data.accessToken,
    server: base
  };
}

export function offlineAccount(name: string): Account {
  return {
    name: name,
    uuid: util.generateRandomUUID(true),
    type: 'offline'
  };
}
