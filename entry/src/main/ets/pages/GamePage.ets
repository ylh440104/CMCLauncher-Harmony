import { common } from '@kit.AbilityKit';
import { BusinessError } from '@kit.BasicServicesKit';
import { getGameLaunchParams } from '../service/GameParams';
import { Instance, Settings } from '../model/LauncherModel';
import { buildLaunchPlan } from '../service/LaunchPlan';
import { launchWithRuntime } from '../service/RuntimeLauncher';

@Entry
@Component
struct GamePage {
  @State status: string = '准备渲染面';
  @State started: boolean = false;
  private controller: XComponentController = new XComponentController();

  private async start(): Promise<void> {
    if (this.started) {
      return;
    }
    this.started = true;
    const params = getGameLaunchParams();
    if (params === null) {
      this.status = '缺少启动参数';
      return;
    }
    const context = getContext(this) as common.UIAbilityContext;
    const instance: Instance = {
      id: params.instanceId,
      name: params.name,
      gameVersion: params.gameVersion,
      loader: params.loader,
      memoryMb: params.memoryMb,
      createdAt: Date.now()
    };
    const settings: Settings = {
      memoryMb: params.memoryMb,
      jvmArgs: params.jvmArgs,
      renderer: params.renderer
    };
    try {
      const plan = buildLaunchPlan(context, instance, settings, params.accountName, params.accountUuid);
      const result = await launchWithRuntime(context, instance, settings, plan, 21, (message: string) => {
        this.status = message;
      });
      this.status = result.status;
    } catch (error) {
      const err = error as BusinessError;
      this.status = '启动失败 ' + err.message;
    }
  }

  build() {
    Stack() {
      XComponent({
        id: 'mc_game_surface',
        type: XComponentType.SURFACE,
        libraryname: 'entry',
        controller: this.controller
      })
        .width('100%')
        .height('100%')
        .backgroundColor('#FF000000')
        .onLoad(() => {
          this.start();
        })
      Column() {
        Text(this.status)
          .fontSize(13)
          .fontColor('#FFFFFF')
          .padding({ left: 12, right: 12, top: 6, bottom: 6 })
          .backgroundColor('#99000000')
          .borderRadius(10)
      }
      .width('100%')
      .height('100%')
      .justifyContent(FlexAlign.End)
      .alignItems(HorizontalAlign.Center)
      .padding({ bottom: 24 })
      .hitTestBehavior(HitTestMode.None)
    }
    .width('100%')
    .height('100%')
    .backgroundColor('#000000')
  }
}