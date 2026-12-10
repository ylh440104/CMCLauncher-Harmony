import { common } from '@kit.AbilityKit';
import { promptAction } from '@kit.ArkUI';
import { BusinessError } from '@kit.BasicServicesKit';
import {
  Account,
  GameVersion,
  Instance,
  Settings,
  createInstance,
  defaultSettings,
  initStore,
  loadAccount,
  loadInstances,
  loadSelected,
  loadSettings,
  saveAccount,
  saveInstances,
  saveSelected,
  saveSettings
} from '../model/LauncherModel';
import { fetchVersions } from '../service/VersionService';
import { installVersion } from '../service/InstallService';
import { buildLaunchPlan } from '../service/LaunchPlan';
import { runtimeVersion } from '../service/RuntimeBridge';
import { GameLaunchParams } from '../service/GameParams';
import { Want } from '@kit.AbilityKit';
import { AccountDialog } from './AccountDialog';
import { ModsTab } from './ModsTab';

const RENDERER_OPTIONS: string[] = ['自动', 'MobileGlues', 'GL4ES', 'LTW'];
const RENDERER_VALUES: string[] = ['auto', 'mobileglues', 'gl4es', 'ltw'];
const MAX_VERSIONS = 400;
interface VersionType {
  label: string;
  value: string;
}
const VERSION_TYPES: VersionType[] = [
  { label: '正式版', value: 'release' },
  { label: '快照', value: 'snapshot' },
  { label: '远古 Beta', value: 'old_beta' },
  { label: '远古 Alpha', value: 'old_alpha' },
  { label: '全部', value: 'all' }
];

@Entry
@Component
struct Index {
  @State activeTab: number = 0;
  @State instances: Instance[] = [];
  @State selectedId: string = '';
  @State settings: Settings = defaultSettings();
  @State versions: GameVersion[] = [];
  @State allVersions: GameVersion[] = [];
  @State versionType: string = 'release';
  @State loading: boolean = false;
  @State launching: boolean = false;
  @State status: string = '';
  @State runtime: string = '';
  @State account: Account = { name: 'Player', uuid: '' };
  @State installStatus: string = '';
  @State showAccount: boolean = false;

  private context: common.UIAbilityContext | null = null;

  aboutToAppear(): void {
    this.bootstrap();
  }

  private async bootstrap(): Promise<void> {
    try {
      this.context = getContext(this) as common.UIAbilityContext;
      await initStore(this.context);
      this.instances = await loadInstances();
      this.selectedId = await loadSelected();
      this.settings = await loadSettings();
      this.account = await loadAccount();
      this.runtime = runtimeVersion();
      if (this.selectedId.length === 0 && this.instances.length > 0) {
        this.selectedId = this.instances[0].id;
      }
    } catch (error) {
      const err = error as BusinessError;
      this.status = '初始化失败 ' + err.message;
    }
  }

  private selectedInstance(): Instance | null {
    for (let index = 0; index < this.instances.length; index++) {
      if (this.instances[index].id === this.selectedId) {
        return this.instances[index];
      }
    }
    return null;
  }

  private async addVersion(version: GameVersion): Promise<void> {
    if (this.context === null) {
      return;
    }
    this.installStatus = '准备安装 ' + version.id;
    try {
      const result = await installVersion(this.context, version.id, version.url, (progress) => {
        this.installStatus = progress.stage + ' ' + progress.current + '/' + progress.total + ' ' + progress.message;
      });
      const instance = createInstance(version, this.settings.memoryMb);
      const next: Instance[] = this.instances.slice();
      next.push(instance);
      this.instances = next;
      this.selectedId = instance.id;
      await saveInstances(next);
      await saveSelected(instance.id);
      this.installStatus = '已安装 ' + version.id + ' ' + result.assetIndex;
      promptAction.showToast({ message: '已安装 ' + version.id });
    } catch (error) {
      const err = error as BusinessError;
      this.installStatus = '安装失败 ' + err.message;
    }
  }

  private async removeInstance(id: string): Promise<void> {
    const next: Instance[] = [];
    for (let index = 0; index < this.instances.length; index++) {
      if (this.instances[index].id !== id) {
        next.push(this.instances[index]);
      }
    }
    this.instances = next;
    if (this.selectedId === id) {
      this.selectedId = next.length > 0 ? next[0].id : '';
      await saveSelected(this.selectedId);
    }
    await saveInstances(next);
  }

  private applyVersionFilter(): void {
    const filtered: GameVersion[] = [];
    for (let index = 0; index < this.allVersions.length; index++) {
      const item = this.allVersions[index];
      if (this.versionType === 'all' || item.type === this.versionType) {
        filtered.push(item);
      }
    }
    this.versions = filtered.slice(0, MAX_VERSIONS);
    this.status = '当前 ' + filtered.length + ' 个，共 ' + this.allVersions.length + ' 个';
  }
  private async refreshVersions(): Promise<void> {
    if (this.loading) {
      return;
    }
    this.loading = true;
    this.status = '正在获取版本列表';
    try {
      const list = await fetchVersions();
      this.allVersions = list;
      this.applyVersionFilter();
    } catch (error) {
      const err = error as BusinessError;
      this.status = '获取版本失败 ' + err.message;
    } finally {
      this.loading = false;
    }
  }

  private async launch(): Promise<void> {
    const instance = this.selectedInstance();
    if (instance === null || this.launching) {
      return;
    }
    if (this.context === null) {
      return;
    }
    this.launching = true;
    this.status = '正在启动 ' + instance.gameVersion;
    try {
      const payload: GameLaunchParams = {
        instanceId: instance.id,
        name: instance.name,
        gameVersion: instance.gameVersion,
        loader: instance.loader,
        memoryMb: this.settings.memoryMb,
        jvmArgs: this.settings.jvmArgs,
        renderer: this.settings.renderer,
        accountName: this.account.name,
        accountUuid: this.account.uuid
      };
      const want: Want = {
        bundleName: 'org.cmclauncher.harmony',
        abilityName: 'GameAbility',
        parameters: { payload: JSON.stringify(payload) }
      };
      await this.context.startAbility(want);
      this.status = '已进入游戏窗口';
    } catch (error) {
      const err = error as BusinessError;
      this.status = '启动失败 ' + err.message;
    } finally {
      this.launching = false;
    }
  }

  private currentGameVersion(): string {
    for (let index = 0; index < this.instances.length; index++) {
      if (this.instances[index].id === this.selectedId) {
        return this.instances[index].gameVersion;
      }
    }
    return '';
  }
  private currentLoader(): string {
    for (let index = 0; index < this.instances.length; index++) {
      if (this.instances[index].id === this.selectedId) {
        return this.instances[index].loader;
      }
    }
    return 'fabric';
  }
  private currentModsDir(): string {
    if (this.selectedId.length === 0 || this.context === null) {
      return '';
    }
    return this.context.filesDir + '/minecraft/versions/' + this.selectedId + '/mods';
  }
  private async openAccount(): Promise<void> {
    this.account = await loadAccount();
    this.showAccount = true;
  }
  private async persistSettings(): Promise<void> {
    await saveSettings(this.settings);
    promptAction.showToast({ message: '设置已保存' });
  }

  @Builder
  header() {
    Row() {
      Column({ space: 2 }) {
        Text('CMCLauncher')
          .fontSize(22)
          .fontWeight(FontWeight.Bold)
          .fontColor($r('app.color.text_primary'))
        Text('HarmonyOS NEXT')
          .fontSize(12)
          .fontColor($r('app.color.text_secondary'))
      }
      .alignItems(HorizontalAlign.Start)
      .layoutWeight(1)

      Text('运行时 ' + this.runtime)
        .fontSize(12)
        .fontColor($r('app.color.text_secondary'))
        .padding({ left: 12, right: 12, top: 6, bottom: 6 })
        .backgroundColor($r('app.color.surface_high'))
        .borderRadius(14)
    }
    .width('100%')
    .padding({ left: 20, right: 20, top: 16, bottom: 12 })
  }

  @Builder
  homeTab() {
    Scroll() {
      Column({ space: 16 }) {
        if (this.instances.length === 0) {
          Column({ space: 12 }) {
            Text($r('app.string.no_instance'))
              .fontSize(16)
              .fontColor($r('app.color.text_secondary'))
            Button($r('app.string.add_version'))
              .onClick(() => {
                this.activeTab = 1;
              })
          }
          .width('100%')
          .padding(32)
          .backgroundColor($r('app.color.surface'))
          .borderRadius(18)
        } else {
          Column({ space: 10 }) {
            ForEach(this.instances, (item: Instance) => {
              Row() {
                Column({ space: 4 }) {
                  Text(item.name)
                    .fontSize(17)
                    .fontWeight(FontWeight.Medium)
                    .fontColor($r('app.color.text_primary'))
                  Text(item.loader + ' · ' + item.memoryMb + ' MB')
                    .fontSize(12)
                    .fontColor($r('app.color.text_secondary'))
                }
                .alignItems(HorizontalAlign.Start)
                .layoutWeight(1)

                if (item.id === this.selectedId) {
                  Text('当前')
                    .fontSize(12)
                    .fontColor($r('app.color.brand'))
                } else {
                  Button($r('app.string.delete'))
                    .fontSize(12)
                    .height(32)
                    .backgroundColor($r('app.color.surface_high'))
                    .fontColor($r('app.color.text_secondary'))
                    .onClick(() => {
                      this.removeInstance(item.id);
                    })
                }
              }
              .width('100%')
              .padding(16)
              .backgroundColor(item.id === this.selectedId ? $r('app.color.surface_high') : $r('app.color.surface'))
              .borderRadius(16)
              .onClick(() => {
                this.selectedId = item.id;
                saveSelected(item.id);
              })
            }, (item: Instance) => item.id)
          }
          .width('100%')
        }

        Row({ space: 10 }) {
          Column({ space: 2 }) {
            Text('账户')
              .fontSize(12)
              .fontColor($r('app.color.text_secondary'))
            Text(this.account.name)
              .fontSize(16)
              .fontWeight(FontWeight.Medium)
              .fontColor($r('app.color.text_primary'))
          }
          .alignItems(HorizontalAlign.Start)
          .layoutWeight(1)
          Button('切换')
            .fontSize(13)
            .height(34)
            .backgroundColor($r('app.color.surface_high'))
            .fontColor($r('app.color.brand'))
            .onClick(() => {
              this.openAccount();
            })
        }
        .width('100%')
        .padding(14)
        .backgroundColor($r('app.color.surface'))
        .borderRadius(14)
        Button(this.launching ? $r('app.string.launching') : $r('app.string.launch'))
          .width('100%')
          .height(52)
          .fontSize(17)
          .fontWeight(FontWeight.Medium)
          .backgroundColor($r('app.color.brand'))
          .fontColor('#10130F')
          .enabled(this.instances.length > 0 && !this.launching)
          .onClick(() => {
            this.launch();
          })

        if (this.status.length > 0) {
          Text(this.status)
            .width('100%')
            .fontSize(12)
            .fontColor($r('app.color.text_secondary'))
        }

        if (this.installStatus.length > 0) {
          Text(this.installStatus)
            .width('100%')
            .fontSize(12)
            .fontColor($r('app.color.text_secondary'))
        }
      }
      .width('100%')
      .padding({ left: 20, right: 20, bottom: 24 })
    }
    .width('100%')
    .height('100%')
    .align(Alignment.Top)
  }

  @Builder
  versionsTab() {
    Column({ space: 12 }) {
      Row() {
        Text('Java 版版本')
          .fontSize(18)
          .fontWeight(FontWeight.Medium)
          .fontColor($r('app.color.text_primary'))
          .layoutWeight(1)
        Button(this.loading ? $r('app.string.loading') : $r('app.string.refresh'))
          .fontSize(13)
          .height(34)
          .backgroundColor($r('app.color.surface_high'))
          .fontColor($r('app.color.text_primary'))
          .enabled(!this.loading)
          .onClick(() => {
            this.refreshVersions();
          })
      }
      .width('100%')
      .padding({ left: 20, right: 20 })

      Row({ space: 8 }) {
        ForEach(VERSION_TYPES, (item: VersionType) => {
          Button(item.label)
            .fontSize(12)
            .height(32)
            .backgroundColor(this.versionType === item.value ? $r('app.color.brand') : $r('app.color.surface_high'))
            .fontColor(this.versionType === item.value ? '#10130F' : $r('app.color.text_secondary'))
            .onClick(() => {
              this.versionType = item.value;
              this.applyVersionFilter();
            })
        }, (item: VersionType) => item.value)
      }
      .width('100%')
      .padding({ left: 20, right: 20 })
      List({ space: 8 }) {
        ForEach(this.versions, (version: GameVersion) => {
          ListItem() {
            Row() {
              Column({ space: 3 }) {
                Text(version.id)
                  .fontSize(16)
                  .fontColor($r('app.color.text_primary'))
                Text(version.type + ' · ' + version.releaseTime.substring(0, 10))
                  .fontSize(11)
                  .fontColor($r('app.color.text_secondary'))
              }
              .alignItems(HorizontalAlign.Start)
              .layoutWeight(1)

              Button('添加')
                .fontSize(13)
                .height(32)
                .backgroundColor($r('app.color.surface_high'))
                .fontColor($r('app.color.brand'))
                .onClick(() => {
                  this.addVersion(version);
                })
            }
            .width('100%')
            .padding(14)
            .backgroundColor($r('app.color.surface'))
            .borderRadius(14)
          }
        }, (version: GameVersion) => version.id)
      }
      .width('100%')
      .layoutWeight(1)
      .padding({ left: 20, right: 20 })
      .scrollBar(BarState.Off)
    }
    .width('100%')
    .height('100%')
    .padding({ top: 8 })
  }

  @Builder
  settingsTab() {
    Scroll() {
      Column({ space: 18 }) {
        Column({ space: 6 }) {
          Text($r('app.string.memory'))
            .fontSize(14)
            .fontColor($r('app.color.text_secondary'))
          TextInput({ text: this.settings.memoryMb.toString() })
            .type(InputType.Number)
            .height(46)
            .backgroundColor($r('app.color.surface'))
            .fontColor($r('app.color.text_primary'))
            .onChange((value: string) => {
              const parsed = Number.parseInt(value);
              if (!Number.isNaN(parsed) && parsed >= 512) {
                this.settings = {
                  memoryMb: parsed,
                  jvmArgs: this.settings.jvmArgs,
                  renderer: this.settings.renderer
                };
              }
            })
        }
        .alignItems(HorizontalAlign.Start)

        Column({ space: 6 }) {
          Text($r('app.string.jvm_args'))
            .fontSize(14)
            .fontColor($r('app.color.text_secondary'))
          TextInput({ text: this.settings.jvmArgs })
            .height(46)
            .backgroundColor($r('app.color.surface'))
            .fontColor($r('app.color.text_primary'))
            .onChange((value: string) => {
              this.settings = {
                memoryMb: this.settings.memoryMb,
                jvmArgs: value,
                renderer: this.settings.renderer
              };
            })
        }
        .alignItems(HorizontalAlign.Start)

        Column({ space: 6 }) {
          Text($r('app.string.renderer'))
            .fontSize(14)
            .fontColor($r('app.color.text_secondary'))
          Row({ space: 8 }) {
            ForEach(RENDERER_OPTIONS, (label: string, index: number) => {
              Text(label)
                .fontSize(13)
                .padding({ left: 14, right: 14, top: 8, bottom: 8 })
                .borderRadius(12)
                .backgroundColor(this.settings.renderer === RENDERER_VALUES[index] ?
                  $r('app.color.brand') : $r('app.color.surface'))
                .fontColor(this.settings.renderer === RENDERER_VALUES[index] ?
                  '#10130F' : $r('app.color.text_secondary'))
                .onClick(() => {
                  this.settings = {
                    memoryMb: this.settings.memoryMb,
                    jvmArgs: this.settings.jvmArgs,
                    renderer: RENDERER_VALUES[index]
                  };
                })
            }, (label: string) => label)
          }
          .width('100%')
        }
        .alignItems(HorizontalAlign.Start)

        Button('保存设置')
          .width('100%')
          .height(48)
          .backgroundColor($r('app.color.surface_high'))
          .fontColor($r('app.color.text_primary'))
          .onClick(() => {
            this.persistSettings();
          })

        Text('运行时版本 ' + this.runtime)
          .width('100%')
          .fontSize(12)
          .fontColor($r('app.color.text_secondary'))
      }
      .width('100%')
      .padding({ left: 20, right: 20, top: 12, bottom: 24 })
      .alignItems(HorizontalAlign.Start)
    }
    .width('100%')
    .height('100%')
  }

  build() {
    Stack() {
    Column() {
      this.header()
      Tabs({ barPosition: BarPosition.End, index: this.activeTab }) {
        TabContent() {
          this.homeTab()
        }
        .tabBar($r('app.string.tab_home'))

        TabContent() {
          this.versionsTab()
        }
        .tabBar($r('app.string.tab_versions'))

        TabContent() {
          this.settingsTab()
        }
        .tabBar($r('app.string.tab_settings'))
        TabContent() {
          ModsTab({ gameVersion: this.currentGameVersion(), loader: this.currentLoader(), modsDir: this.currentModsDir() })
        }
        .tabBar('资源')
      }
      .barHeight(56)
      .barMode(BarMode.Fixed)
      .onChange((index: number) => {
        this.activeTab = index;
      })
      .layoutWeight(1)
    }
    .width('100%')
    .height('100%')
    .backgroundColor('#0F1115')
    if (this.showAccount) {
      Column() {
        AccountDialog({ visible: $showAccount })
      }
      .width('100%')
      .height('100%')
      .backgroundColor('#CC000000')
      .justifyContent(FlexAlign.Center)
    }
    }
    .width('100%')
    .height('100%')
  }
}