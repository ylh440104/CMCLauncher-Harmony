import { promptAction } from '@kit.ArkUI';
import { Account, saveAccount } from '../model/LauncherModel';
import {
  completeMicrosoftLogin,
  loginThirdParty,
  offlineAccount,
  pollMicrosoftToken,
  startMicrosoftDeviceCode
} from '../service/AuthService';

function delay(ms: number): Promise<void> {
  return new Promise<void>((resolve) => {
    setTimeout(() => {
      resolve();
    }, ms);
  });
}

@Component
export struct AccountDialog {
  @Link visible: boolean;
  @State mode: string = 'offline';
  @State offlineName: string = 'Player';
  @State server: string = '';
  @State username: string = '';
  @State password: string = '';
  @State userCode: string = '';
  @State verificationUri: string = '';
  @State status: string = '';
  @State busy: boolean = false;
  private deviceCode: string = '';

  private async finish(account: Account): Promise<void> {
    await saveAccount(account);
    promptAction.showToast({ message: '已登录 ' + account.name });
    this.visible = false;
  }

  private async loginOffline(): Promise<void> {
    const name = this.offlineName.trim();
    if (name.length === 0) {
      this.status = '请输入用户名';
      return;
    }
    this.busy = true;
    try {
      await this.finish(offlineAccount(name));
    } finally {
      this.busy = false;
    }
  }

  private async loginMicrosoft(): Promise<void> {
    this.busy = true;
    this.status = '正在获取设备代码';
    try {
      const info = await startMicrosoftDeviceCode();
      this.deviceCode = info.deviceCode;
      this.userCode = info.userCode;
      this.verificationUri = info.verificationUri;
      this.status = '在浏览器打开 ' + info.verificationUri + ' 输入 ' + info.userCode;
      const deadline = Date.now() + info.expiresIn * 1000;
      while (Date.now() < deadline) {
        await delay(Math.max(info.interval, 2) * 1000);
        const token = await pollMicrosoftToken(this.deviceCode);
        if (token !== null) {
          this.status = '正在验证 Xbox 账户';
          const account = await completeMicrosoftLogin(token);
          await this.finish(account);
          return;
        }
      }
      this.status = '设备代码已过期';
    } catch (error) {
      const err = error as Error;
      this.status = '微软登录失败 ' + err.message;
    } finally {
      this.busy = false;
    }
  }

  private async loginThird(): Promise<void> {
    if (this.server.trim().length === 0 || this.username.length === 0 || this.password.length === 0) {
      this.status = '请填写服务器、账号和密码';
      return;
    }
    this.busy = true;
    this.status = '正在登录第三方服务器';
    try {
      const account = await loginThirdParty(this.server, this.username, this.password);
      await this.finish(account);
    } catch (error) {
      const err = error as Error;
      this.status = '第三方登录失败 ' + err.message;
    } finally {
      this.busy = false;
    }
  }

  build() {
    Column({ space: 12 }) {
      Text('账户')
        .fontSize(18)
        .fontWeight(FontWeight.Medium)
        .fontColor($r('app.color.text_primary'))
      Row({ space: 8 }) {
        Button('离线')
          .fontSize(13)
          .height(34)
          .backgroundColor(this.mode === 'offline' ? $r('app.color.brand') : $r('app.color.surface_high'))
          .fontColor(this.mode === 'offline' ? '#10130F' : $r('app.color.text_secondary'))
          .onClick(() => {
            this.mode = 'offline';
          })
        Button('微软')
          .fontSize(13)
          .height(34)
          .backgroundColor(this.mode === 'microsoft' ? $r('app.color.brand') : $r('app.color.surface_high'))
          .fontColor(this.mode === 'microsoft' ? '#10130F' : $r('app.color.text_secondary'))
          .onClick(() => {
            this.mode = 'microsoft';
          })
        Button('第三方')
          .fontSize(13)
          .height(34)
          .backgroundColor(this.mode === 'thirdparty' ? $r('app.color.brand') : $r('app.color.surface_high'))
          .fontColor(this.mode === 'thirdparty' ? '#10130F' : $r('app.color.text_secondary'))
          .onClick(() => {
            this.mode = 'thirdparty';
          })
      }
      .width('100%')
      if (this.mode === 'offline') {
        TextInput({ placeholder: '离线用户名', text: this.offlineName })
          .height(44)
          .backgroundColor($r('app.color.surface_high'))
          .fontColor($r('app.color.text_primary'))
          .onChange((value: string) => {
            this.offlineName = value;
          })
        Button(this.busy ? '请稍候' : '离线登录')
          .width('100%')
          .height(44)
          .enabled(!this.busy)
          .backgroundColor($r('app.color.brand'))
          .fontColor('#10130F')
          .onClick(() => {
            this.loginOffline();
          })
      }
      if (this.mode === 'microsoft') {
        Text('使用 CMCLauncher 的 Microsoft 应用登录，浏览器输入下方代码')
          .fontSize(12)
          .fontColor($r('app.color.text_secondary'))
        if (this.userCode.length > 0) {
          Text(this.userCode)
            .fontSize(24)
            .fontWeight(FontWeight.Bold)
            .fontColor($r('app.color.brand'))
          Text(this.verificationUri)
            .fontSize(12)
            .fontColor($r('app.color.text_secondary'))
        }
        Button(this.busy ? '等待授权' : '微软登录')
          .width('100%')
          .height(44)
          .enabled(!this.busy)
          .backgroundColor($r('app.color.brand'))
          .fontColor('#10130F')
          .onClick(() => {
            this.loginMicrosoft();
          })
      }
      if (this.mode === 'thirdparty') {
        TextInput({ placeholder: '认证服务器地址', text: this.server })
          .height(44)
          .backgroundColor($r('app.color.surface_high'))
          .fontColor($r('app.color.text_primary'))
          .onChange((value: string) => {
            this.server = value;
          })
        TextInput({ placeholder: '账号', text: this.username })
          .height(44)
          .backgroundColor($r('app.color.surface_high'))
          .fontColor($r('app.color.text_primary'))
          .onChange((value: string) => {
            this.username = value;
          })
        TextInput({ placeholder: '密码', text: this.password })
          .height(44)
          .type(InputType.Password)
          .backgroundColor($r('app.color.surface_high'))
          .fontColor($r('app.color.text_primary'))
          .onChange((value: string) => {
            this.password = value;
          })
        Button(this.busy ? '请稍候' : '第三方登录')
          .width('100%')
          .height(44)
          .enabled(!this.busy)
          .backgroundColor($r('app.color.brand'))
          .fontColor('#10130F')
          .onClick(() => {
            this.loginThird();
          })
      }
      if (this.status.length > 0) {
        Text(this.status)
          .width('100%')
          .fontSize(12)
          .fontColor($r('app.color.text_secondary'))
      }
      Button('关闭')
        .width('100%')
        .height(40)
        .backgroundColor($r('app.color.surface_high'))
        .fontColor($r('app.color.text_secondary'))
        .onClick(() => {
          this.visible = false;
        })
    }
    .width('86%')
    .padding(20)
    .backgroundColor($r('app.color.surface'))
    .borderRadius(18)
  }
}